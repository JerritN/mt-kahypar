#pragma once

#include <algorithm>
#include <compare>
#include <cstddef>
#include <functional>

#include "mt-kahypar/datastructures/hypergraph_common.h"
#include "mt-kahypar/utils/hash.h"

namespace mt_kahypar::ds {

struct EdgeKey {
  HypernodeID u;
  HypernodeID v;

  constexpr EdgeKey(
      const HypernodeID a,
      const HypernodeID b) noexcept :
    u(std::min(a, b)),
    v(std::max(a, b)) { }

  auto operator<=>(const EdgeKey&) const = default;
};

struct EdgeKeyHash {
  size_t operator()(const EdgeKey& edge) const noexcept {
    return hashing::integer::combine(
        std::hash<HypernodeID>{}(edge.u),
        std::hash<HypernodeID>{}(edge.v));
  }
};

}