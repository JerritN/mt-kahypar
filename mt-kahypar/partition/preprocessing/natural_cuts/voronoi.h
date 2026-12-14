#pragma once

#include "mt-kahypar/datastructures/hypergraph_common.h"
#include "mt-kahypar/datastructures/static_graph.h"

namespace mt_kahypar::natural_cuts {

struct VoronoiParameters {
  PartitionID num_regions;
  size_t lloyd_iterations = 3;
  uint64_t seed = 0;
};

ds::Clustering computeVoronoiRegions(const ds::StaticGraph& hypergraph,
                                     const VoronoiParameters& params);

} // namespace mt_kahypar::natural_cuts