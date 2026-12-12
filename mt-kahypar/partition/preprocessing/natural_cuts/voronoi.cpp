#include "mt-kahypar/partition/preprocessing/natural_cuts/voronoi.h"

#include <algorithm>
#include <numeric>
#include <random>

#include "mt-kahypar/parallel/stl/thread_locals.h"
#include "mt-kahypar/partition/preprocessing/natural_cuts/region_membership.h"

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
  using Queue = vec<HypernodeID>;

  // Voronoi assignment
  void selectRandomCenters();
  void assignVoronoiRegions();
  void floodFillRegions();
  void coverUnassignedComponents();

  // Lloyd refinement
  bool moveCentersInward();
  HypernodeID findRegionCenter(PartitionID region);
  void findRegionBoundary(PartitionID region, Queue& queue);
  void computeBoundaryDistances(PartitionID region, Queue& queue);

  template<class Explore>
  void bfs(Queue& queue, Explore&& explore) const;

  const ds::StaticGraph& _graph;
  const VoronoiParameters _params;
  const size_t _n;

  // Algorithm state
  vec<HypernodeID> _centers;
  vec<HypernodeID> _next_centers;
  ds::Clustering _regions;

  // Reusable working memory
  Queue _global_queue;
  tls_enumerable_thread_specific<Queue> _local_queues;
  RegionMembership _membership;
  vec<int32_t> _distance;
};

ds::Clustering VoronoiRegionGenerator::compute() {
  selectRandomCenters();
  assignVoronoiRegions();
  coverUnassignedComponents();

  if (_params.lloyd_iterations == 0) {
    return std::move(_regions);
  }

  _distance.resize(_n);
  _next_centers.resize(_centers.size());

  for (size_t i = 0; i < _params.lloyd_iterations; ++i) {
    if (!moveCentersInward()) break;
    assignVoronoiRegions();
  }

  return std::move(_regions);
}

void VoronoiRegionGenerator::selectRandomCenters() {
  std::mt19937_64 rng(_params.seed);

  _global_queue.resize(_n);
  std::iota(_global_queue.begin(), _global_queue.end(), HypernodeID(0));
  std::shuffle(_global_queue.begin(), _global_queue.end(), rng);

  _centers.assign(_global_queue.begin(), _global_queue.begin() + _params.num_regions);
}

void VoronoiRegionGenerator::assignVoronoiRegions() {
  _global_queue.clear();
  std::fill(_regions.begin(), _regions.end(), kInvalidPartition);

  for (size_t i = 0; i < _centers.size(); ++i) {
    const HypernodeID center = _centers[i];

    _regions[center] = static_cast<PartitionID>(i);
    _global_queue.push_back(center);
  }

  floodFillRegions();
}

void VoronoiRegionGenerator::floodFillRegions() {
  ASSERT(!_global_queue.empty(), "Queue must not be empty when calling floodFillRegions()");

  bfs(_global_queue, [&](HypernodeID u, HypernodeID v) {
    if (_regions[v] != kInvalidPartition) return false;
    _regions[v] = _regions[u];
    return true;
  });
}

void VoronoiRegionGenerator::coverUnassignedComponents() {
  for (const HypernodeID u : _graph.nodes()) {
    if (_regions[u] != kInvalidPartition) continue;

    _regions[u] = static_cast<PartitionID>(_centers.size());
    _centers.push_back(u);

    _global_queue.clear();
    _global_queue.push_back(u);

    floodFillRegions();
  }
}

bool VoronoiRegionGenerator::moveCentersInward() {
  _membership.build(_regions, _centers.size());

  tbb::parallel_for(size_t{0}, _centers.size(), [&](size_t r) {
    _next_centers[r] = findRegionCenter(static_cast<PartitionID>(r));
  });

  _centers.swap(_next_centers);

  return _centers != _next_centers;
}

HypernodeID VoronoiRegionGenerator::findRegionCenter(PartitionID region) {
  auto& queue = _local_queues.local();
  queue.clear();

  findRegionBoundary(region, queue);
  computeBoundaryDistances(region, queue);

  HypernodeID center = _centers[region];
  int32_t best_distance = -1;

  for (const HypernodeID v : _membership.vertices(region)) {
    if (_distance[v] > best_distance) {
      best_distance = _distance[v];
      center = v;
    }
  }

  return center;
}

void VoronoiRegionGenerator::findRegionBoundary(PartitionID region, Queue& queue) {
  for (const HypernodeID u : _membership.vertices(region)) {
    _distance[u] = -1;


    for (const HyperedgeID e : _graph.incidentEdges(u)) {
      const HypernodeID v = _graph.edgeTarget(e);

      if (_regions[v] != region) {
        _distance[u] = 0;
        queue.push_back(u);
        break;
      }
    }
  }
}

void VoronoiRegionGenerator::computeBoundaryDistances(PartitionID region, Queue& queue) {
  bfs(queue, [&](HypernodeID u, HypernodeID v) {
    if (_regions[v] != region) return false;
    if (_distance[v] != -1) return false;

    _distance[v] = _distance[u] + 1;
    return true;
  });
}

template<class Explore>
void VoronoiRegionGenerator::bfs(Queue& queue, Explore&& explore) const {
  for (size_t head = 0; head < queue.size(); ++head) {
    const HypernodeID u = queue[head];

    for (const HyperedgeID e : _graph.incidentEdges(u)) {
      const HypernodeID v = _graph.edgeTarget(e);

      if (explore(u, v)) {
        queue.push_back(v);
      }
    }
  }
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