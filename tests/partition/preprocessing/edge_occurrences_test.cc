#include <cstdint>
#include <initializer_list>
#include <map>
#include <utility>

#include "gmock/gmock.h"

#include "mt-kahypar/partition/preprocessing/natural_cuts/consensus/edge_occurrences.h"
#include "mt-kahypar/partition/preprocessing/natural_cuts/consensus/path_mapping.h"

namespace mt_kahypar::natural_cuts {
namespace {

using Counts = std::map<ds::EdgeKey, uint32_t>;
using Endpoints = std::pair<HypernodeID, HypernodeID>;

ds::EdgeMetadataList member(std::initializer_list<Endpoints> edges) {
  ds::EdgeMetadataList list;
  list.type = EdgeMetadataType::natural_edge;
  for (const auto& [u, v] : edges) {
    list.entries.push_back({u, v, {.is_natural_edge = true}});
  }
  return list;
}

class AnEdgeOccurrenceCounter : public ::testing::Test {
 protected:
  void expectResult(uint32_t observations, const Counts& expected) {
    const auto result = std::move(counter).build();
    ASSERT_EQ(EdgeMetadataType::edge_occurrence, result.type);
    EXPECT_EQ(observations, result.info.observations);
    Counts actual;
    for (const auto& entry : result.entries) {
      EXPECT_LE(entry.u, entry.v);
      EXPECT_TRUE(actual.emplace(entry.key(), entry.value.occurrence_count).second);
    }
    EXPECT_EQ(expected, actual);
  }

  EdgeOccurrenceCounter counter;
};

TEST_F(AnEdgeOccurrenceCounter, RecordsZeroObservationsForAnEmptyEnsemble) {
  expectResult(0, {});
}

TEST_F(AnEdgeOccurrenceCounter, CountsEmptyMembersAsObservations) {
  counter.add(member({}));
  counter.add(member({}));
  expectResult(2, {});
}

TEST_F(AnEdgeOccurrenceCounter, CountsRepeatedAndReversedEdgesOncePerMember) {
  counter.add(member({{3, 1}, {2, 4}, {1, 3}, {3, 1}}));
  counter.add(member({}));
  counter.add(member({{1, 3}, {5, 6}}));
  expectResult(3, {{{1, 3}, 2}, {{2, 4}, 1}, {{5, 6}, 1}});
}

TEST_F(AnEdgeOccurrenceCounter, IgnoresUnmarkedEdges) {
  auto input = member({{1, 2}});
  input.entries.push_back({2, 3, {.is_natural_edge = false}});
  counter.add(input);
  expectResult(1, {{{1, 2}, 1}});
}

TEST_F(AnEdgeOccurrenceCounter, DeduplicatesAfterPathProjection) {
  ds::PathsBuilder builder;
  builder.push_back({0, 1, 2, 3});
  const PathMapping mapping(std::move(builder).build(), middleEdge);
  counter.add(member({{0, 1}, {1, 2}, {4, 5}}), mapping);
  counter.add(member({{3, 2}}), mapping);
  counter.add(member({}), mapping);
  expectResult(3, {{{1, 2}, 2}, {{4, 5}, 1}});
}

TEST_F(AnEdgeOccurrenceCounter, RejectsInvalidMetadataWithoutCountingTheMember) {
  ds::EdgeMetadataList invalid;
  invalid.type = EdgeMetadataType::edge_occurrence;
  EXPECT_THROW(counter.add(invalid), InvalidInputException);
  counter.add(member({{1, 2}}));
  expectResult(1, {{{1, 2}, 1}});
}

}  // namespace
}  // namespace mt_kahypar::natural_cuts
