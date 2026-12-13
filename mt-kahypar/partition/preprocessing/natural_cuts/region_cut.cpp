
#include "mt-kahypar/partition/preprocessing/natural_cuts/region_cut.h"
#include "mt-kahypar/partition/preprocessing/natural_cuts/region_membership.h"
#include "mt-kahypar/partition/preprocessing/natural_cuts/local_min_cut.h"
#include "mt-kahypar/partition/context_enum_classes.h"
#include "mt-kahypar/datastructures/metadata/edge_metadata_traits.h"
#include "mt-kahypar/datastructures/static_graph.h"
#include "mt-kahypar/utils/range.h"

namespace mt_kahypar::natural_cuts {

namespace {

static constexpr HypernodeID kSource = 0;
static constexpr HypernodeID kSink = 1;
static constexpr HypernodeID kVisited = kInvalidHypernode - 1;

struct RegionCutContext {
  const ds::StaticGraph& graph;
  const ds::Clustering& regions;
  const RegionMembership& membership;
  const vec<HypernodeWeight>& region_weights;
  const RegionCutParameters& params;
};

class RegionCutDetector {
 public:
  RegionCutDetector(
      const ds::StaticGraph& graph,
      const ds::Clustering& regions,
      const RegionCutParameters& params) :
    _graph(graph),
    _regions(regions),
    _params(params) { }

  ds::EdgeMetadataInput compute();

 private:
  using RegionPair = std::pair<PartitionID, PartitionID>;

  void computeRegionWeights();
  vec<RegionPair> findAdjacentRegions() const;

  const ds::StaticGraph& _graph;
  const ds::Clustering& _regions;
  const RegionCutParameters _params;

  size_t _num_regions;
  RegionMembership _membership;
  vec<HypernodeWeight> _region_weights;
};

class RegionPairCutter {
 public:
  RegionPairCutter(const RegionCutContext& context) :
    _context(context),
    _local_id(context.graph.initialNumNodes(), kInvalidHypernode) { }

  void compute(PartitionID a, PartitionID b);

  const vec<HyperedgeID>& cutEdges() const {
    return _cut_edges;
  }

 private:
  void reset();

  void findSharedBoundary();
  void traverseRegionPair();
  void selectTerminals();
  void assignLocalIDs();
  void expandMargin();
  void buildFlowNetwork();
  void extractCutEdges();

  const RegionCutContext& _context;

  // Current region pair
  PartitionID _a;
  PartitionID _b;

  // Subgraph representation
  vec<HypernodeID> _vertices;
  vec<HypernodeID> _local_id;
  size_t _num_local_nodes;

  // Flow computation
  LocalMinCut _min_cut;

  // Result
  vec<HyperedgeID> _cut_edges;
};

ds::EdgeMetadataInput RegionCutDetector::compute() {
  using Traits = ds::EdgeMetadataTraits<EdgeMetadataType::natural_edge>;

  // Initialize result
  ds::EdgeMetadataInput result;
  result.type = EdgeMetadataType::natural_edge;
  result.values.assign(_graph.maxUniqueID(), Traits::defaultValue());

  if (_regions.empty()) return result;

  // Prepare regions
  _num_regions = *std::max_element(_regions.begin(), _regions.end()) + 1;
  _membership.build(_regions, _num_regions);
  computeRegionWeights();

  const auto pairs = findAdjacentRegions();

  const RegionCutContext context{
    _graph,
    _regions,
    _membership,
    _region_weights,
    _params
  };

  // Compute individual cuts
  RegionPairCutter cutter(context);

  for (const auto& [a, b] : pairs) {
    cutter.compute(a, b);

    for (const HyperedgeID e : cutter.cutEdges()) {
      result.values[e].is_natural_edge = true;
    }
  }

  return result;
}

void RegionCutDetector::computeRegionWeights() {
  _region_weights.assign(_num_regions, 0);

  for (const HypernodeID u : _graph.nodes()) {
    const PartitionID region = _regions[u];
    ASSERT(region >= 0);
    ASSERT(static_cast<size_t>(region) < _region_weights.size());

    _region_weights[region] += _graph.nodeWeight(u);
  }
}

vec<RegionCutDetector::RegionPair> RegionCutDetector::findAdjacentRegions() const {
  vec<RegionPair> pairs;

  for (const HyperedgeID e : _graph.edges()) {
    HypernodeID u = _graph.edgeSource(e);
    HypernodeID v = _graph.edgeTarget(e);

    if (u >= v) continue;
    if (_regions[u] == _regions[v]) continue;

    PartitionID a = _regions[u];
    PartitionID b = _regions[v];
    pairs.emplace_back(std::min(a, b), std::max(a, b));
  }

  std::sort(pairs.begin(), pairs.end());
  pairs.erase(std::unique(pairs.begin(), pairs.end()), pairs.end());

  return pairs;
}

void RegionPairCutter::compute(const PartitionID a, const PartitionID b) {
  reset();

  _a = a;
  _b = b;

  // Determine terminals
  findSharedBoundary();
  traverseRegionPair();

  if (_vertices.size() !=
      _context.membership.regionSize(_a) +
      _context.membership.regionSize(_b)) {
    throw InvalidInputException("Region pair contains unreachable vertices.");
  }

  selectTerminals();

  // Construct flow problem
  assignLocalIDs();
  expandMargin();
  buildFlowNetwork();

  // Solve flow problem
  _min_cut.compute(kSource, kSink);

  // Collect natural edges
  extractCutEdges();
}

void RegionPairCutter::reset() {
  for (const HypernodeID u : _vertices) {
    _local_id[u] = kInvalidHypernode;
  }

  _vertices.clear();
  _num_local_nodes = 2;
  _cut_edges.clear();
}

void RegionPairCutter::findSharedBoundary() {
  auto collect = [&](PartitionID region, PartitionID other) {
    for (const HypernodeID u : _context.membership.vertices(region)) {
      for (const HyperedgeID e : _context.graph.incidentEdges(u)) {
        const HypernodeID v = _context.graph.edgeTarget(e);
        if (_context.regions[v] == other) {
          _vertices.push_back(u);
          _local_id[u] = kVisited;
          break;
        }
      }
    }
  };

  collect(_a, _b);
  collect(_b, _a);
}

void RegionPairCutter::traverseRegionPair() {
  for (size_t head = 0; head < _vertices.size(); ++head) {
    const HypernodeID u = _vertices[head];

    for (const HyperedgeID e : _context.graph.incidentEdges(u)) {
      const HypernodeID v = _context.graph.edgeTarget(e);

      if (_context.regions[v] != _a && _context.regions[v] != _b) continue;
      if (_local_id[v] != kInvalidHypernode) continue;

      _vertices.push_back(v);
      _local_id[v] = kVisited;
    }
  }
}

void RegionPairCutter::selectTerminals() {
  const HypernodeWeight target_a = static_cast<HypernodeWeight>(
    _context.params.terminal_fraction * _context.region_weights[_a]);
  const HypernodeWeight target_b = static_cast<HypernodeWeight>(
    _context.params.terminal_fraction * _context.region_weights[_b]);

  HypernodeWeight weight_a = 0;
  HypernodeWeight weight_b = 0;

  bool remaining_a = true;
  bool remaining_b = true;
  for (size_t i = _vertices.size(); i > 0 && (remaining_a || remaining_b); --i) {
    const HypernodeID u = _vertices[i - 1];
    const PartitionID region = _context.regions[u];

    if (region == _a && remaining_a) {
      _local_id[u] = kSource;
      weight_a += _context.graph.nodeWeight(u);
      remaining_a = weight_a < target_a;
    } else if (region == _b && remaining_b) {
      _local_id[u] = kSink;
      weight_b += _context.graph.nodeWeight(u);
      remaining_b = weight_b < target_b;
    }
  }
}

void RegionPairCutter::assignLocalIDs() {
  for (const HypernodeID u : _vertices) {
    if (_local_id[u] == kVisited) {
      _local_id[u] = _num_local_nodes++;
    }
  }
}

void RegionPairCutter::expandMargin() {
  size_t index = 0;
  size_t end = _vertices.size();

  for (size_t depth = 0; depth < _context.params.margin; depth++) {
    for (; index < end; ++index) {
      const HypernodeID u = _vertices[index];

      for (const HyperedgeID e : _context.graph.incidentEdges(u)) {
        const HypernodeID v = _context.graph.edgeTarget(e);

        if (_local_id[v] != kInvalidHypernode) continue;

        _vertices.push_back(v);
        _local_id[v] = _num_local_nodes++;
      }
    }

    end = _vertices.size();
    if (index == end) break; // No new vertices added
  }
}

void RegionPairCutter::buildFlowNetwork() {
  _min_cut.reset(_num_local_nodes);

  for (const HypernodeID u : _vertices) {
    for (const HyperedgeID e : _context.graph.incidentEdges(u)) {
      const HypernodeID v = _context.graph.edgeTarget(e);

      if (v <= u) continue;
      if (_local_id[v] == kInvalidHypernode) continue;
      if (_local_id[u] == _local_id[v]) continue;

      _min_cut.addEdge(_local_id[u], _local_id[v], _context.graph.edgeWeight(e));
    }
  }
}

void RegionPairCutter::extractCutEdges() {
  for (const HypernodeID u : _vertices) {
    if (!_min_cut.isSourceSide(_local_id[u])) continue;

    for (const HyperedgeID e : _context.graph.incidentEdges(u)) {
      const HypernodeID v = _context.graph.edgeTarget(e);

      if (_local_id[v] == kInvalidHypernode) continue;
      if (_min_cut.isSourceSide(_local_id[v])) continue;

      _cut_edges.push_back(_context.graph.uniqueEdgeID(e));
    }
  }
}

} // namespace

ds::EdgeMetadataInput detectNaturalEdges(
    const ds::StaticGraph& graph,
    const ds::Clustering& clustering,
    const RegionCutParameters& params) {
  RegionCutDetector detector(graph, clustering, params);
  return detector.compute();
}

}
