#pragma once

#include "mt-kahypar/datastructures/edge_key.h"
#include "mt-kahypar/datastructures/path.h"
#include "mt-kahypar/parallel/stl/scalable_vector.h"

namespace mt_kahypar::natural_cuts {

using PathID = HypernodeID;
constexpr PathID kInvalidPath = kInvalidHypernode;

/**
 * Maps edges of open degree-two paths to a common representative.
 * All other edges retain their original identity.
 *
 * Only internal vertices are indexed, since endpoints may belong
 * to multiple paths. Each internal vertex must belong to exactly
 * one path.
 *
 * Assumes that paths and queried edges originate from the same graph.
 */
class PathMapping {
 public:
  using Representative = ds::EdgeKey (*)(const ds::Paths::PathView&);

  PathMapping(
      const ds::Paths& paths,
      Representative representative);

  ds::EdgeKey operator()(const ds::EdgeKey& edge) const;

 private:
	PathID pathOf(const HypernodeID u) const {
		return u < _vertex_to_path.size()
			? _vertex_to_path[u]
			: kInvalidPath;
	}

  vec<PathID> _vertex_to_path;
  vec<ds::EdgeKey> _representatives;
};

ds::EdgeKey middleEdge(const ds::Paths::PathView& path);

ds::EdgeKey minimumEdge(const ds::Paths::PathView& path);

}