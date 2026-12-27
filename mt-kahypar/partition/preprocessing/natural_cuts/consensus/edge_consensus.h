#pragma once

#include <unordered_map>
#include <functional>

#include "mt-kahypar/datastructures/metadata/edge_metadata.h"
#include "mt-kahypar/datastructures/edge_key.h"
#include "mt-kahypar/utils/range.h"

namespace mt_kahypar::natural_cuts {

class EdgeConsensus {
 public:
  using EdgeIterator = vec<ds::EdgeKey>::const_iterator;
  using EdgeView = IteratorRange<EdgeIterator>;

  EdgeView atLeast(const size_t minimum_occurrences) const {
    if (minimum_occurrences > _num_members) {
      return EdgeView(_edges.end(), _edges.end());
    }

    return EdgeView(
        _edges.begin() + _occurrence_offsets[minimum_occurrences],
        _edges.end());
  }

  EdgeView exactly(const size_t count) const {
    if (count > _num_members) {
      return EdgeView(_edges.end(), _edges.end());
    }

    return EdgeView(
        _edges.begin() + _occurrence_offsets[count],
        _edges.begin() + _occurrence_offsets[count + 1]);
  }

  size_t numMembers() const {
    return _num_members;
  }

  size_t numDistinctEdges() const {
    return _edges.size();
  }

 private:
  friend class EdgeConsensusBuilder;

  EdgeConsensus() = default;

  vec<size_t> _occurrence_offsets;
  vec<ds::EdgeKey> _edges;
  size_t _num_members;
};

class EdgeConsensusBuilder {
 public:
  EdgeConsensusBuilder() = default;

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

  EdgeConsensus build() &&;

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