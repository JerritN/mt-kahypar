#pragma once

#include "mt-kahypar/datastructures/metadata/edge_metadata.h"

namespace mt_kahypar::ds {

template<EdgeMetadataType Type>
struct EdgeMetadataTraits;

template<>
struct EdgeMetadataTraits<EdgeMetadataType::natural_edge> {
  using Value = EdgeMetadataValue;

  static constexpr Value defaultValue() noexcept {
    return Value{.is_natural_edge = false};
  }

  static constexpr bool isDefault(const Value& value) noexcept {
    return value.is_natural_edge == defaultValue().is_natural_edge;
  }
};

} // namespace mt_kahypar::ds