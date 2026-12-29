#include <initializer_list>
#include <utility>

#include "gmock/gmock.h"

#include "mt-kahypar/partition/preprocessing/natural_cuts/consensus/path_mapping.h"
#include "mt-kahypar/utils/exception.h"

namespace mt_kahypar::natural_cuts {
namespace {

using ds::EdgeKey;

ds::Paths makePaths(std::initializer_list<ds::Path> paths) {
  ds::PathsBuilder builder;
  for (const auto& path : paths) {
    builder.push_back(path);
  }
  return std::move(builder).build();
}

TEST(PathMapping, DistinguishesMiddleAndMinimumAndIsIdempotent) {
  const auto paths = makePaths({{1, 4, 6, 9}});
  const PathMapping middle(paths, middleEdge);
  const PathMapping minimum(paths, minimumEdge);
  for (const auto edge : {EdgeKey(1, 4), EdgeKey(4, 6), EdgeKey(6, 9)}) {
    EXPECT_EQ(EdgeKey(4, 6), middle(edge));
    EXPECT_EQ(EdgeKey(1, 4), minimum(edge));
    EXPECT_EQ(middle(edge), middle(middle(edge)));
    EXPECT_EQ(minimum(edge), minimum(minimum(edge)));
  }
}

TEST(PathMapping, BreaksMiddleTiesIndependentlyOfTraversalDirection) {
  for (const auto& path : {ds::Path{8, 7, 3, 4, 9}, ds::Path{9, 4, 3, 7, 8}}) {
    const PathMapping mapping(makePaths({path}), middleEdge);
    EXPECT_EQ(EdgeKey(3, 4), mapping({7, 8}));
    EXPECT_EQ(EdgeKey(3, 4), mapping({4, 9}));
  }
}

TEST(PathMapping, LeavesJunctionsAndClosedPathsUnmapped) {
  const auto paths = makePaths({{0, 1, 2, 6}, {0, 3, 4, 6}, {6, 7, 8, 6}});
  const PathMapping mapping(paths, middleEdge);
  EXPECT_EQ(EdgeKey(1, 2), mapping({0, 1}));
  EXPECT_EQ(EdgeKey(3, 4), mapping({4, 6}));
  for (const auto edge : {EdgeKey(0, 6), EdgeKey(6, 7), EdgeKey(7, 8),
                          EdgeKey(8, 6), EdgeKey(21, 22)}) {
    EXPECT_EQ(edge, mapping(edge));
  }
}

TEST(PathMapping, PreservesEdgesWithoutPaths) {
  const PathMapping mapping(makePaths({}), minimumEdge);
  EXPECT_EQ(EdgeKey(1, 2), mapping({1, 2}));
}

TEST(PathMapping, RejectsSharedInternalVertices) {
  const auto paths = makePaths({{0, 1, 2}, {3, 1, 4}});
  EXPECT_THROW(PathMapping(paths, middleEdge), InvalidInputException);
}

}  // namespace
}  // namespace mt_kahypar::natural_cuts
