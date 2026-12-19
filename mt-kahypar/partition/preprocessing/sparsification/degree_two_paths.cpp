#include "mt-kahypar/partition/preprocessing/sparsification/degree_two_paths.h"

#include <vector>

#include "mt-kahypar/datastructures/hypergraph_common.h"
#include "mt-kahypar/parallel/stl/scalable_vector.h"

namespace mt_kahypar {

namespace {

HyperedgeID nextEdge(
    const ds::StaticGraph& graph,
    const HypernodeID u,
    const HyperedgeID incoming) {
  ASSERT(graph.nodeDegree(u) == 2);

  const auto edges = graph.incidentEdges(u);

  return graph.uniqueEdgeID(edges[0]) == graph.uniqueEdgeID(incoming)
      ? edges[1]
      : edges[0];
}

void tracePath(
    const ds::StaticGraph& graph,
    ds::PathsBuilder& paths_builder,
    const HypernodeID start,
    HyperedgeID edge,
    vec<uint8_t>& visited) {
  paths_builder.appendVertex(start);

  while (true) {
    const HypernodeID u = graph.edgeTarget(edge);
    paths_builder.appendVertex(u);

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

  paths_builder.finishPath();
}

}

ds::Paths detectDegreeTwoPaths(const ds::StaticGraph& graph) {
  ds::PathsBuilder paths_builder;

  vec<uint8_t> visited(graph.initialNumNodes(), false);

  for (const HypernodeID u : graph.nodes()) {
    if (graph.nodeDegree(u) == 2) continue;

    for (const HyperedgeID e : graph.incidentEdges(u)) {
      const HypernodeID v = graph.edgeTarget(e);

      if (graph.nodeDegree(v) == 2 && !visited[v]) {
        tracePath(graph, paths_builder, u, e, visited);
      }
    }
  }

  for (const HypernodeID u : graph.nodes()) {
    if (graph.nodeDegree(u) == 2 && !visited[u]) {
      const HyperedgeID e = *graph.incidentEdges(u).begin();

      tracePath(graph, paths_builder, u, e, visited);
    }
  }

  return std::move(paths_builder).build();
}

}