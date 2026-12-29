#include "gmock/gmock.h"

#include "mt-kahypar/io/metadata_io.h"
#include "mt-kahypar/utils/exception.h"
#include "tests/io/temporary_file_fixture.h"

namespace mt_kahypar::io {
namespace {

using EdgeMetadataIO = TemporaryFileFixture;
using Type = EdgeMetadataType;

TEST_F(EdgeMetadataIO, PreservesHeaderlessNaturalEdgesAndOneBasedIds) {
  writeText("1 9\n");
  auto edges = readEdgeMetadata(filename, Type::natural_edge);
  ASSERT_EQ(Type::natural_edge, edges.type);
  ASSERT_EQ(1u, edges.entries.size());
  EXPECT_EQ(0u, edges.entries[0].u);
  EXPECT_EQ(8u, edges.entries[0].v);
  EXPECT_TRUE(edges.entries[0].value.is_natural_edge);
  edges.entries.push_back({2, 3, {.is_natural_edge = false}});
  writeEdgeMetadata(filename, edges);
  EXPECT_EQ("1 9\n", readText());
}

TEST_F(EdgeMetadataIO, PreservesCountsAndObservationsAndOmitsDefaults) {
  writeText("@5\n3 1 4\n5 2 6");
  auto counts = readEdgeMetadata(filename, Type::edge_occurrence);
  ASSERT_EQ(Type::edge_occurrence, counts.type);
  EXPECT_EQ(5u, counts.info.observations);
  ASSERT_EQ(2u, counts.entries.size());
  EXPECT_EQ(3u, counts.entries[0].value.occurrence_count);
  EXPECT_EQ(5u, counts.entries[1].value.occurrence_count);
  counts.entries.push_back({8, 9, {.occurrence_count = 0}});
  writeEdgeMetadata(filename, counts);
  EXPECT_EQ("@5\n3 1 4\n5 2 6\n", readText());
}

TEST_F(EdgeMetadataIO, PreservesUnknownObservations) {
  writeText("@\n2 1 3\n");
  const auto counts = readEdgeMetadata(filename, Type::edge_occurrence);
  EXPECT_FALSE(counts.info.observations.has_value());
  writeEdgeMetadata(filename, counts);
  EXPECT_EQ("@\n2 1 3\n", readText());
}

TEST_F(EdgeMetadataIO, PreservesAnEmptyCollectionWithKnownObservations) {
  writeText("@5\n");
  const auto counts = readEdgeMetadata(filename, Type::edge_occurrence);
  EXPECT_TRUE(counts.entries.empty());
  EXPECT_EQ(5u, counts.info.observations);
  writeEdgeMetadata(filename, counts);
  EXPECT_EQ("@5\n", readText());
}

TEST_F(EdgeMetadataIO, RejectsInvalidOrContradictoryOccurrences) {
  for (const char* text : {"", "2 1 3", "@-1", "@4294967296", "@3 4",
                           "@5\n6 1 2", "@\n-1 1 2", "@\n4294967296 1 2",
                           "@2\n1 0 1", "@2\n1 2", "@2\n1 2 3 extra"}) {
    SCOPED_TRACE(text);
    writeText(text);
    EXPECT_THROW(readEdgeMetadata(filename, Type::edge_occurrence), InvalidInputException);
  }
}

TEST_F(EdgeMetadataIO, RejectsHeadersAndInvalidNaturalEdgeIds) {
  for (const char* text : {"@3\n1 2", "0 2", "-1 2", "1 2x"}) {
    SCOPED_TRACE(text);
    writeText(text);
    EXPECT_THROW(readEdgeMetadata(filename, Type::natural_edge), InvalidInputException);
  }
}

}  // namespace
}  // namespace mt_kahypar::io
