#include "mt-kahypar/partition/preprocessing/natural_cuts/voronoi.h"

#include <algorithm>
#include <numeric>
#include <random>

namespace mt_kahypar::natural_cuts {

namespace {

class VoronoiRegionGenerator {
 public:
  VoronoiRegionGenerator(
      const ds::StaticGraph& graph,
      const VoronoiParameters& params) :
    _graph(graph),
    _params(params),
    _n(graph.initialNumNodes()),
    _regions(_n, kInvalidPartition) {

    _centers.reserve(params.num_regions);
  }

  ds::Clustering compute();

 private:
  template<class Explore>
  void bfs(Explore&& explore);
  void selectRandomCenters();
  void floodFillRegions();
  void assignVoronoiRegions();
  void coverUnassignedComponents();
  void findRegionBoundaries();
  void computeBoundaryDistances();
  bool moveCentersInward();

  const ds::StaticGraph& _graph;
  const VoronoiParameters _params;
  const size_t _n;

  // Algorithm state
  vec<HypernodeID> _centers;
  vec<HypernodeID> _next_centers;
  ds::Clustering _regions;

  // Reusable working memory
  vec<HypernodeID> _queue;
  vec<int32_t> _distance;
  vec<int32_t> _best_distance;
};

ds::Clustering VoronoiRegionGenerator::compute() {
  selectRandomCenters();
  assignVoronoiRegions();
  coverUnassignedComponents();

  if (_params.lloyd_iterations == 0) {
    return std::move(_regions);
  }

  _distance.resize(_n);
  _best_distance.resize(_centers.size());

  for (size_t i = 0; i < _params.lloyd_iterations; ++i) {
    findRegionBoundaries();
    computeBoundaryDistances();
    if (!moveCentersInward()) break;
    assignVoronoiRegions();
  }

  return std::move(_regions);
}

template<class Explore>
void VoronoiRegionGenerator::bfs(Explore&& explore) {
  for (size_t head = 0; head < _queue.size(); ++head) {
    const HypernodeID u = _queue[head];

    for (const HyperedgeID e : _graph.incidentEdges(u)) {
      const HypernodeID v = _graph.edgeTarget(e);

      if (explore(u, v)) {
        _queue.push_back(v);
      }
    }
  }
}

void VoronoiRegionGenerator::selectRandomCenters() {
  std::mt19937_64 rng(_params.seed);

  _queue.resize(_n);
  std::iota(_queue.begin(), _queue.end(), HypernodeID(0));
  std::shuffle(_queue.begin(), _queue.end(), rng);

  _centers.assign(_queue.begin(), _queue.begin() + _params.num_regions);
}

void VoronoiRegionGenerator::floodFillRegions() {
  ASSERT(!_queue.empty(), "Queue must not be empty when calling floodFillRegions()");
  bfs([&](HypernodeID u, HypernodeID v) {
    if (_regions[v] != kInvalidPartition) return false;
    _regions[v] = _regions[u];
    return true;
  });
}

void VoronoiRegionGenerator::assignVoronoiRegions() {
  _queue.clear();
  std::fill(_regions.begin(), _regions.end(), kInvalidPartition);

  for (size_t i = 0; i < _centers.size(); ++i) {
    const HypernodeID center = _centers[i];

    _regions[center] = static_cast<PartitionID>(i);
    _queue.push_back(center);
  }

  floodFillRegions();
}

void VoronoiRegionGenerator::coverUnassignedComponents() {
  for (const HypernodeID u : _graph.nodes()) {
    if (_regions[u] != kInvalidPartition) continue;

    _regions[u] = static_cast<PartitionID>(_centers.size());
    _centers.push_back(u);

    _queue.clear();
    _queue.push_back(u);

    floodFillRegions();
  }
}

void VoronoiRegionGenerator::findRegionBoundaries() {
  _queue.clear();
  std::fill(_distance.begin(), _distance.end(), -1);

  for (const HypernodeID u : _graph.nodes()) {
    for (const HyperedgeID e : _graph.incidentEdges(u)) {
      const HypernodeID v = _graph.edgeTarget(e);

      if (_regions[u] != _regions[v]) {
        _distance[u] = 0;
        _queue.push_back(u);
        break;
      }
    }
  }
}

void VoronoiRegionGenerator::computeBoundaryDistances() {
  bfs([&](HypernodeID u, HypernodeID v) {
    if (_distance[v] != -1) return false;
    if (_regions[u] != _regions[v]) return false;

    _distance[v] = _distance[u] + 1;
    return true;
  });
}

bool VoronoiRegionGenerator::moveCentersInward() {
  std::fill(_best_distance.begin(), _best_distance.end(), -1);

  _next_centers = _centers;

  for (const HypernodeID v : _graph.nodes()) {
    const PartitionID region = _regions[v];

    if (_distance[v] > _best_distance[region]) {
      _best_distance[region] = _distance[v];
      _next_centers[region] = v;
    }
  }

  _centers.swap(_next_centers);
  return _centers != _next_centers;  
}

} // namespace

ds::Clustering computeVoronoiRegions(
    const ds::StaticGraph& graph,
    const VoronoiParameters& params) {
  
  ASSERT(params.num_regions > 0, "Number of regions must be greater than zero");
  ASSERT(static_cast<size_t>(params.num_regions) <= graph.initialNumNodes(),
         "Number of regions must not exceed number of nodes in the graph");

  VoronoiRegionGenerator generator(graph, params);
  return generator.compute();
}

} // namespace mt_kahypar::natural_cuts