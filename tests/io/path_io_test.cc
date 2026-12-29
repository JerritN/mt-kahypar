#include "gmock/gmock.h"

#include "mt-kahypar/io/path_io.h"
#include "mt-kahypar/utils/exception.h"
#include "tests/io/temporary_file_fixture.h"

namespace mt_kahypar::io {
namespace {

using PathIO = TemporaryFileFixture;
using ::testing::ElementsAre;

TEST_F(PathIO, PreservesOpenAndClosedPathsAndOneBasedIds) {
  writeText("1 2 3\n\n 4 5 6 4 ");
  const auto paths = readPaths(filename);
  ASSERT_EQ(2u, paths.size());
  const auto open = paths[0];
  const auto closed = paths[1];
  EXPECT_THAT(ds::Path(open.begin(), open.end()), ElementsAre(0u, 1u, 2u));
  EXPECT_THAT(ds::Path(closed.begin(), closed.end()), ElementsAre(3u, 4u, 5u, 3u));
  writePaths(filename, paths);
  EXPECT_EQ("1 2 3\n4 5 6 4\n", readText());
}

TEST_F(PathIO, PreservesAnEmptyCollection) {
  writeText("");
  const auto paths = readPaths(filename);
  EXPECT_TRUE(paths.empty());
  writePaths(filename, paths);
  EXPECT_EQ("", readText());
}

TEST_F(PathIO, RejectsShortPathsAndInvalidIds) {
  for (const char* text : {"1", "1 0", "1 -1", "1 2x", "1 2 18446744073709551616"}) {
    SCOPED_TRACE(text);
    writeText(text);
    EXPECT_THROW(readPaths(filename), InvalidInputException);
  }
}

}  // namespace
}  // namespace mt_kahypar::io
