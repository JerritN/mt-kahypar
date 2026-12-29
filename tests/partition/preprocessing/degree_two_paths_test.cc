#include <algorithm>
#include <utility>
#include <vector>

#include "gmock/gmock.h"

#include "mt-kahypar/datastructures/edge_key.h"
#include "mt-kahypar/datastructures/static_graph_factory.h"
#include "mt-kahypar/partition/preprocessing/sparsification/degree_two_paths.h"

namespace mt_kahypar {
namespace {

using ::testing::UnorderedElementsAre;
using ds::EdgeKey;

ds::Paths detect(const HypernodeID n, const vec<std::pair<HypernodeID, HypernodeID>>& edges) {
  const auto graph = ds::StaticGraphFactory::construct_from_graph_edges(n, edges.size(), edges);
  return detectDegreeTwoPaths(graph);
}

// An open path may be discovered from either endpoint.
std::vector<ds::Path> openPaths(const ds::Paths& paths) {
  std::vector<ds::Path> result;
  for (size_t i = 0; i < paths.size(); ++i) {
    const auto path = paths[i];
    auto& vertices = result.emplace_back(path.begin(), path.end());
    if (vertices.front() > vertices.back()) {
      std::reverse(vertices.begin(), vertices.end());
    }
  }
  return result;
}

TEST(DegreeTwoPaths, FindsMaximalChainsInDisconnectedComponents) {
  const auto paths = detect(8, {{0, 1}, {1, 2}, {2, 3}, {4, 5}, {5, 6}});
  EXPECT_THAT(openPaths(paths), UnorderedElementsAre(ds::Path{0, 1, 2, 3}, ds::Path{4, 5, 6}));
}

TEST(DegreeTwoPaths, SkipsSingleEdgesAndIsolatedVertices) {
  EXPECT_TRUE(detect(5, {{0, 1}, {0, 2}, {0, 3}}).empty());
}

TEST(DegreeTwoPaths, KeepsTwoRoutesBetweenTheSameJunctionsSeparate) {
  const auto paths = detect(7, {{0, 1}, {1, 4}, {0, 2}, {2, 3}, {3, 4}, {0, 5}, {4, 6}});
  EXPECT_THAT(openPaths(paths), UnorderedElementsAre(ds::Path{0, 1, 4}, ds::Path{0, 2, 3, 4}));
}

TEST(DegreeTwoPaths, ReturnsAnIsolatedCycleOnceRegardlessOfStartAndDirection) {
  const auto paths = detect(4, {{0, 1}, {1, 2}, {2, 3}, {3, 0}});
  ASSERT_EQ(1u, paths.size());
  const auto path = paths[0];
  ASSERT_EQ(5u, path.size());
  EXPECT_EQ(path[0], path[4]);
  std::vector<EdgeKey> edges;
  for (size_t i = 1; i < path.size(); ++i) {
    edges.emplace_back(path[i - 1], path[i]);
  }
  EXPECT_THAT(edges, UnorderedElementsAre(EdgeKey(0, 1), EdgeKey(1, 2),
                                         EdgeKey(2, 3), EdgeKey(3, 0)));
}

TEST(DegreeTwoPaths, StartsAndEndsAnAttachedCycleAtItsJunction) {
  const auto paths = detect(4, {{0, 1}, {1, 2}, {2, 0}, {0, 3}});
  ASSERT_EQ(1u, paths.size());
  const auto path = paths[0];
  ASSERT_EQ(4u, path.size());
  EXPECT_EQ(0u, path[0]);
  EXPECT_EQ(0u, path[3]);
  EXPECT_THAT((ds::Path{path[1], path[2]}), UnorderedElementsAre(1u, 2u));
}

}  // namespace
}  // namespace mt_kahypar
