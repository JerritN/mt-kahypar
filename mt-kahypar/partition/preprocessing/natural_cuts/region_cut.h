#pragma once

#include "mt-kahypar/datastructures/hypergraph_common.h"
#include "mt-kahypar/datastructures/static_graph.h"
#include "mt-kahypar/datastructures/metadata/edge_metadata.h"

namespace mt_kahypar::natural_cuts {

struct RegionCutParameters {
  double terminal_fraction = 0.3;
  size_t margin = 1;
};

ds::EdgeMetadataInput detectNaturalEdges(const ds::StaticGraph& graph,
                                const ds::Clustering& clustering,
                                const RegionCutParameters& params);

}