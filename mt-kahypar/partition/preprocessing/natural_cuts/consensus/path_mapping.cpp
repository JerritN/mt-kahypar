#include "mt-kahypar/partition/preprocessing/natural_cuts/consensus/path_mapping.h"

#include <algorithm>

#include "mt-kahypar/datastructures/hypergraph_common.h"

namespace mt_kahypar::natural_cuts {

PathMapping::PathMapping(
    const ds::Paths& paths,
    Representative representative) {

  _representatives.reserve(paths.size());

  for (size_t p = 0; p < paths.size(); ++p) {
    const auto path = paths[p];

    if (path.size() < 3) continue;

    // A single edge removal cannot disconnect a cycle.
    // Preserve its individual edges for consensus.
    if (path[0] == path[path.size() - 1]) continue;

    const PathID path_id = _representatives.size();

    _representatives.push_back(representative(path));

    for (size_t i = 1; i + 1 < path.size(); ++i) {
      const size_t u = path[i];

      if (u >= _vertex_to_path.size()) {
        _vertex_to_path.resize(u + 1, kInvalidPath);
      }

      if (_vertex_to_path[u] != kInvalidPath) {
        throw InvalidInputException(
            "Vertex belongs to multiple degree-two paths");
      }

      _vertex_to_path[u] = path_id;
    }
  }
}

ds::EdgeKey PathMapping::operator()(const ds::EdgeKey& edge) const {
  const PathID path_u = pathOf(edge.u);
  const PathID path_v = pathOf(edge.v);

  ASSERT(path_u == kInvalidPath ||
      path_v == kInvalidPath ||
      path_u == path_v);

  if (path_u != kInvalidPath) return _representatives[path_u];
  if (path_v != kInvalidPath) return _representatives[path_v];
  return edge;
}

ds::EdgeKey middleEdge(const ds::Paths::PathView& path) {
  ASSERT(path.size() >= 2);

  const size_t num_edges = path.size() - 1;

  const size_t left = (num_edges - 1) / 2;
  const size_t right = num_edges / 2;

  // Break ties lexicographically to ensure independence
  // from the traversal direction of the path.
  return std::min(
      ds::EdgeKey(path[left], path[left + 1]),
      ds::EdgeKey(path[right], path[right + 1]));
}

ds::EdgeKey minimumEdge(const ds::Paths::PathView& path) {
  ASSERT(path.size() >= 2);

  ds::EdgeKey minimum(path[0], path[1]);

  for (size_t i = 2; i < path.size(); ++i) {
    minimum = std::min(
        minimum,
        ds::EdgeKey(path[i - 1], path[i]));
  }

  return minimum;
}

}