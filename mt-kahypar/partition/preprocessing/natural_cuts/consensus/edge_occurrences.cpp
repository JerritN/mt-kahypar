#include "mt-kahypar/partition/preprocessing/natural_cuts/consensus/edge_occurrences.h"

#include <numeric>

#include "mt-kahypar/parallel/stl/scalable_vector.h"
#include "mt-kahypar/utils/exception.h"

namespace mt_kahypar::natural_cuts {

namespace {
  
uint32_t checkedCount(size_t count) {
  if (count > std::numeric_limits<uint32_t>::max()) {
    throw InvalidInputException("Count exceeds uint32_t limit");
  }
  return static_cast<uint32_t>(count);
}

}

ds::EdgeMetadataList EdgeOccurrenceCounter::build() && {
  const auto occurrences = std::move(_occurrences);

  ds::EdgeMetadataList result;
  result.type = EdgeMetadataType::edge_occurrence;
  result.info.observations = checkedCount(_num_members);
  result.entries.reserve(occurrences.size());

  for (const auto& [edge, occurrence] : occurrences) {
    result.entries.push_back({
        .u = edge.u,
        .v = edge.v,
        .value = {.occurrence_count = checkedCount(occurrence.count)}
    });
  }

  return result;
}

}