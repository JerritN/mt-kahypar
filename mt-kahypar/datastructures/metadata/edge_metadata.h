#pragma once

#include <type_traits>
#include <cstdint>
#include <optional>

#include "mt-kahypar/parallel/stl/scalable_vector.h"
#include "mt-kahypar/partition/context_enum_classes.h"
#include "mt-kahypar/datastructures/hypergraph_common.h"
#include "mt-kahypar/datastructures/edge_key.h"

namespace mt_kahypar::ds {

union EdgeMetadataValue {
    bool is_natural_edge;
    uint32_t occurrence_count;
};

static_assert(std::is_trivially_copyable_v<EdgeMetadataValue>);

struct EdgeMetadataEntry {
  HypernodeID u;
  HypernodeID v;
  EdgeMetadataValue value;

  constexpr EdgeKey key() const noexcept {
    return EdgeKey(u, v);
  }
};

struct EdgeMetadataInfo {
  std::optional<uint32_t> observations;
};

struct EdgeMetadataList {
  EdgeMetadataType type = EdgeMetadataType::NONE;
  EdgeMetadataInfo info = {};
  vec<EdgeMetadataEntry> entries;
};

struct EdgeMetadataInput {
  EdgeMetadataType type = EdgeMetadataType::NONE;

  // Indexed by graph unique edge ID.
  vec<EdgeMetadataValue> values;
};

}  // namespace mt_kahypar::ds