#pragma once

#include <unordered_map>
#include <functional>

#include "mt-kahypar/datastructures/metadata/edge_metadata.h"
#include "mt-kahypar/datastructures/edge_key.h"
#include "mt-kahypar/utils/exception.h"

namespace mt_kahypar::natural_cuts {

class EdgeOccurrenceCounter {
 public:
  EdgeOccurrenceCounter() = default;

  void add(const ds::EdgeMetadataList& member) {
    add(member, std::identity{});
  }

  template<class Mapping>
  void add(const ds::EdgeMetadataList& member, const Mapping& mapping) {
    if (member.type != EdgeMetadataType::natural_edge) {
      throw InvalidInputException("Expected natural edge metadata");
    }

    ++_num_members;

    for (const auto& entry : member.entries) {
      if (!entry.value.is_natural_edge) continue;

      auto& occurrence = _occurrences[mapping(entry.key())];

      if (occurrence.last_member != _num_members) {
        ++occurrence.count;
        occurrence.last_member = _num_members;
      }
    }
  }

  ds::EdgeMetadataList build() &&;

 private:
  struct Occurrence {
    size_t count = 0;
    size_t last_member = 0;
  };

  using OccurrenceMap = std::unordered_map<
      ds::EdgeKey,
      Occurrence,
      ds::EdgeKeyHash>;

  OccurrenceMap _occurrences;
  size_t _num_members = 0;
};

}