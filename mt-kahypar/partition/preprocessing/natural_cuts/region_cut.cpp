
#include "mt-kahypar/partition/preprocessing/natural_cuts/region_cut.h"
#include "mt-kahypar/datastructures/metadata/edge_metadata_traits.h"  

namespace mt_kahypar::natural_cuts {

ds::EdgeMetadataInput detectNaturalEdges(
    const ds::StaticGraph& graph,
    const ds::Clustering& clustering,
    const RegionCutParameters& params) {

  using Traits =
      ds::EdgeMetadataTraits<EdgeMetadataType::natural_edge>;

  ds::EdgeMetadataInput result;
  result.type = EdgeMetadataType::natural_edge;
  result.values.assign(
      graph.maxUniqueID(),
      Traits::defaultValue());

  return result;
}

}
