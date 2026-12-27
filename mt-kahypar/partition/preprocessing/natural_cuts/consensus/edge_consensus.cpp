#include "mt-kahypar/partition/preprocessing/natural_cuts/consensus/edge_consensus.h"

#include <numeric>

#include "mt-kahypar/parallel/stl/scalable_vector.h"

namespace mt_kahypar::natural_cuts {

EdgeConsensus EdgeConsensusBuilder::build() && {
  const auto occurrences = std::move(_occurrences);

  EdgeConsensus consensus;
  consensus._num_members = _num_members;
  consensus._occurrence_offsets.resize(_num_members + 2, 0);
  consensus._edges.resize(occurrences.size(), ds::EdgeKey{0, 0});

  // Count edges by occurrence frequency
  for (const auto& [edge, occurrence] : occurrences) {
    ++consensus._occurrence_offsets[occurrence.count];
  }

  // Compute exclusive bucket ends
  std::partial_sum(
      consensus._occurrence_offsets.begin(),
      consensus._occurrence_offsets.end(),
      consensus._occurrence_offsets.begin());

  // Fill buckets backwards, converting ends into starts
  for (const auto& [edge, occurrence] : occurrences) {
    const size_t index = --consensus._occurrence_offsets[occurrence.count];
    consensus._edges[index] = edge;
  }

  return consensus;
}

}