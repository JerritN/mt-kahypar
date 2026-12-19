#pragma once

#include "mt-kahypar/datastructures/static_graph.h"
#include "mt-kahypar/datastructures/path.h"

namespace mt_kahypar {

ds::Paths detectDegreeTwoPaths(const ds::StaticGraph& graph);

}