
#include <algorithm>
#include <atomic>
#include <limits>
#include <utility>


#include "mt-kahypar/parallel/stl/thread_locals.h"
#include "mt-kahypar/partition/preprocessing/natural_cuts/region_cut.h"
#include "mt-kahypar/partition/preprocessing/natural_cuts/region_membership.h"
#include "mt-kahypar/partition/preprocessing/natural_cuts/local_min_cut.h"
#include "mt-kahypar/partition/context_enum_classes.h"
#include "mt-kahypar/datastructures/metadata/edge_metadata_traits.h"
#include "mt-kahypar/datastructures/static_graph.h"

namespace mt_kahypar::natural_cuts {

namespace {

static constexpr HypernodeID kSource = 0;
static constexpr HypernodeID kSink = 1;
static constexpr HypernodeID kVisited = kInvalidHypernode - 1;

using RegionPair = std::pair<PartitionID, PartitionID>;

struct RegionCutContext {
  const ds::StaticGraph& graph;
  const ds::Clustering& regions;
  const RegionMembership& membership;
  const vec<HypernodeWeight>& region_weights;
  const RegionCutParameters& params;
};

class RegionPairCutter {
 public:
  explicit RegionPairCutter(const RegionCutContext& context) :
    _context(context),
    _local_id(context.graph.initialNumNodes(), kInvalidHypernode) { }

  void compute(PartitionID a, PartitionID b);

  const vec<HyperedgeID>& cutEdges() const {
    return _cut_edges;
  }

 private:
  void reset();

  // Subgraph construction
  void findSharedBoundary();
  void traverseRegionPair();
  void selectTerminal(PartitionID region, HypernodeID terminal);
  void expandMargin();

  // Flow computation
  size_t assignLocalIDs();
  void buildFlowNetwork(size_t num_local_nodes);
  void extractCutEdges();

  // Traversal utilities
  void discoverVertex(const HypernodeID u);
  bool isDiscovered(const HypernodeID u) const;
  bool inRegionPair(const HypernodeID u) const;

  template<class Func>
  void forEachSubgraphEdge(Func&& func) const;

  template<class Accept>
  void bfsExpand(const size_t max_depth, Accept&& accept);

  const RegionCutContext& _context;

  // Current region pair
  PartitionID _a;
  PartitionID _b;

  // Subgraph representation
  vec<HypernodeID> _subgraph_vertices;
  vec<HypernodeID> _local_id;

  // Flow computation
  LocalMinCut _min_cut;

  // Result
  vec<HyperedgeID> _cut_edges;
};

void RegionPairCutter::compute(const PartitionID a, const PartitionID b) {
  reset();

  _a = a;
  _b = b;

  // Determine terminals
  findSharedBoundary();
  traverseRegionPair();
  selectTerminal(_a, kSource);
  selectTerminal(_b, kSink);

  // Construct flow problem
  expandMargin();
  const size_t num_nodes = assignLocalIDs();
  buildFlowNetwork(num_nodes);

  // Solve flow problem
  _min_cut.compute(kSource, kSink);

  // Collect natural edges
  extractCutEdges();
}

void RegionPairCutter::reset() {
  for (const HypernodeID u : _subgraph_vertices) {
    _local_id[u] = kInvalidHypernode;
  }

  _subgraph_vertices.clear();
  _cut_edges.clear();
}

void RegionPairCutter::findSharedBoundary() {
  auto collect = [&](PartitionID region, PartitionID other) {
    for (const HypernodeID u : _context.membership.vertices(region)) {
      for (const HyperedgeID e : _context.graph.incidentEdges(u)) {
        const HypernodeID v = _context.graph.edgeTarget(e);
        if (_context.regions[v] == other) {
          discoverVertex(u);
          break;
        }
      }
    }
  };

  collect(_a, _b);
  collect(_b, _a);
}

void RegionPairCutter::traverseRegionPair() {
  bfsExpand(std::numeric_limits<size_t>::max(), [&](HypernodeID u) {
      return inRegionPair(u);
    });

  if (_subgraph_vertices.size() !=
      _context.membership.regionSize(_a) +
      _context.membership.regionSize(_b)) {
    throw InvalidInputException("Region pair contains unreachable vertices.");
  }
}

void RegionPairCutter::selectTerminal(
    const PartitionID region,
    const HypernodeID terminal) {

  const HypernodeWeight target =
      static_cast<HypernodeWeight>(
          _context.params.terminal_fraction *
          _context.region_weights[region]);

  HypernodeWeight weight = 0;

  for (auto it = _subgraph_vertices.rbegin(); it != _subgraph_vertices.rend(); ++it) {
    const HypernodeID u = *it;

    if (_context.regions[u] != region) continue;

    _local_id[u] = terminal;
    weight += _context.graph.nodeWeight(u);

    if (weight >= target) break;
  }
}

void RegionPairCutter::expandMargin() {
  bfsExpand(_context.params.margin, [](HypernodeID) {
      return true;
    });
}

size_t RegionPairCutter::assignLocalIDs() {
  size_t num_local_nodes = 2; // Reserve 0 and 1 for source and sink
  for (const HypernodeID u : _subgraph_vertices) {
    if (_local_id[u] == kVisited) {
      _local_id[u] = num_local_nodes++;
    }
  }
  return num_local_nodes;
}

void RegionPairCutter::buildFlowNetwork(size_t num_nodes) {
  _min_cut.reset(num_nodes);

  forEachSubgraphEdge([&](HypernodeID u, HypernodeID v, HyperedgeID e) {
    if (_local_id[u] == _local_id[v]) return;

    _min_cut.addEdge(_local_id[u], _local_id[v], _context.graph.edgeWeight(e));
  });
}

void RegionPairCutter::extractCutEdges() {
  forEachSubgraphEdge([&](HypernodeID u, HypernodeID v, HyperedgeID e) {
    const bool source_u = _min_cut.isSourceSide(_local_id[u]);
    const bool source_v = _min_cut.isSourceSide(_local_id[v]);

    if (source_u != source_v) {
      _cut_edges.push_back(_context.graph.uniqueEdgeID(e));
    }
  });
}

void RegionPairCutter::discoverVertex(const HypernodeID u) {
  ASSERT(_local_id[u] == kInvalidHypernode);
  _subgraph_vertices.push_back(u);
  _local_id[u] = kVisited;
}

bool RegionPairCutter::isDiscovered(const HypernodeID u) const {
  return _local_id[u] != kInvalidHypernode;
}

bool RegionPairCutter::inRegionPair(const HypernodeID u) const {
  const PartitionID region = _context.regions[u];
  return region == _a || region == _b;
}

template<class Func>
void RegionPairCutter::forEachSubgraphEdge(Func&& func) const {
  for (const HypernodeID u : _subgraph_vertices) {
    for (const HyperedgeID e : _context.graph.incidentEdges(u)) {
      const HypernodeID v = _context.graph.edgeTarget(e);

      if (u >= v) continue;
      if (!isDiscovered(v)) continue;

      func(u, v, e);
    }
  }
}

template<class Accept>
void RegionPairCutter::bfsExpand(const size_t max_depth, Accept&& accept) {
  size_t head = 0;

  for (size_t depth = 0; depth < max_depth; ++depth) {
    const size_t layer_end = _subgraph_vertices.size();

    if (head == layer_end) break;

    for (; head < layer_end; ++head) {
      const HypernodeID u = _subgraph_vertices[head];

      for (const HyperedgeID e : _context.graph.incidentEdges(u)) {
        const HypernodeID v = _context.graph.edgeTarget(e);

        if (isDiscovered(v)) continue;
        if (!accept(v)) continue;

        discoverVertex(v);
      }
    }
  }
}

vec<HypernodeWeight> computeRegionWeights(
    const ds::StaticGraph& graph,
    const ds::Clustering& regions,
    size_t num_regions) {
  vec<HypernodeWeight> region_weights(num_regions, 0);

  for (const HypernodeID u : graph.nodes()) {
    const PartitionID region = regions[u];
    ASSERT(region >= 0);
    ASSERT(static_cast<size_t>(region) < region_weights.size());

    region_weights[region] += graph.nodeWeight(u);
  }
  return region_weights;
}

vec<RegionPair> findAdjacentRegions(
    const ds::StaticGraph& graph,
    const ds::Clustering& regions) {

  vec<RegionPair> pairs;
  for (const HyperedgeID e : graph.edges()) {
    const PartitionID a = regions[graph.edgeSource(e)];
    const PartitionID b = regions[graph.edgeTarget(e)];

    if (a < b) {
      pairs.emplace_back(a, b);
    }
  }

  std::sort(pairs.begin(), pairs.end());
  pairs.erase(std::unique(pairs.begin(), pairs.end()), pairs.end());

  return pairs;
}

} // namespace

ds::EdgeMetadataInput detectNaturalEdges(
    const ds::StaticGraph& graph,
    const ds::Clustering& regions,
    const RegionCutParameters& params) {
  using Traits = ds::EdgeMetadataTraits<EdgeMetadataType::natural_edge>;

  ds::EdgeMetadataInput result;
  result.type = EdgeMetadataType::natural_edge;
  result.values.assign(graph.maxUniqueID(), Traits::defaultValue());

  if (regions.empty()) return result;

  const size_t num_regions = *std::max_element(regions.begin(), regions.end()) + 1;

  RegionMembership membership;
  membership.build(regions, num_regions);

  const auto region_weights = computeRegionWeights(graph, regions, num_regions);
  const auto pairs = findAdjacentRegions(graph, regions);

  const RegionCutContext context{
    graph,
    regions,
    membership,
    region_weights,
    params
  };

  tls_enumerable_thread_specific<RegionPairCutter> cutters([&context] {
    return RegionPairCutter(context);
  });

  tbb::parallel_for(size_t{0}, pairs.size(), [&](size_t i) {
    auto& cutter = cutters.local();

    const auto [a, b] = pairs[i];
    cutter.compute(a, b);

    for (const HyperedgeID e : cutter.cutEdges()) {
      std::atomic_ref<bool> flag(result.values[e].is_natural_edge);
      flag.store(true, std::memory_order_relaxed);
    }
  });

  return result;
}

}
