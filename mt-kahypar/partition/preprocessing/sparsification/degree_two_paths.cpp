#include "mt-kahypar/partition/preprocessing/sparsification/degree_two_paths.h"

#include <vector>

#include "mt-kahypar/datastructures/hypergraph_common.h"

namespace mt_kahypar {

namespace {

HyperedgeID nextEdge(
    const ds::StaticGraph& graph,
    const HypernodeID u,
    const HyperedgeID incoming) {
  ASSERT(graph.nodeDegree(u) == 2);

  auto it = graph.incidentEdges(u).begin();

  const HyperedgeID first = *it++;
  const HyperedgeID second = *it;

  return graph.uniqueEdgeID(first) == graph.uniqueEdgeID(incoming)
      ? second
      : first;
}

ds::Path tracePath(
    const ds::StaticGraph& graph,
    const HypernodeID start,
    HyperedgeID edge,
    std::vector<uint8_t>& visited) {
  ds::Path path;
  path.push_back(start);

  while (true) {
    const HypernodeID u = graph.edgeTarget(edge);
    path.push_back(u);

    if (graph.nodeDegree(u) != 2 || u == start) {
      break;
    }

    ASSERT(!visited[u]);
    visited[u] = true;

    edge = nextEdge(graph, u, edge);
  }

  if (graph.nodeDegree(start) == 2) {
    visited[start] = true;
  }

  return path;
}

}

ds::Paths detectDegreeTwoPaths(const ds::StaticGraph& graph) {
  ds::Paths paths;

  std::vector<uint8_t> visited(graph.initialNumNodes(), false);

  for (const HypernodeID u : graph.nodes()) {
    if (graph.nodeDegree(u) == 2) continue;

    for (const HyperedgeID e : graph.incidentEdges(u)) {
      const HypernodeID v = graph.edgeTarget(e);

      if (graph.nodeDegree(v) == 2 && !visited[v]) {
        paths.emplace_back(tracePath(graph, u, e, visited));
      }
    }
  }

  return paths;
}

}