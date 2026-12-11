#include "mt-kahypar/partition/preprocessing/natural_cuts/voronoi.h"

namespace mt_kahypar::natural_cuts {

ds::Clustering computeVoronoiRegions(
    const ds::StaticGraph& graph,
    const VoronoiParameters& params) {
  return ds::Clustering(graph.initialNumNodes(), 0);
}

} // namespace mt_kahypar::natural_cuts