#pragma once

#include "mt-kahypar/datastructures/hypergraph_common.h"
#include "mt-kahypar/utils/range.h"
#include "mt-kahypar/parallel/stl/scalable_vector.h"

namespace mt_kahypar::ds {

using Path = vec<HypernodeID>;

class Paths {
 public:
  using PathIterator = vec<HypernodeID>::const_iterator;
  using PathView = IteratorRange<PathIterator>;

  size_t size() const {
    return _offsets.size() - 1;
  }

  bool empty() const {
    return size() == 0;
  }

  PathView operator[](const size_t index) const {
    ASSERT(index < size());

    return PathView(
        _vertices.begin() + _offsets[index],
        _vertices.begin() + _offsets[index + 1]);
  }

 private:
  friend class PathsBuilder;

  Paths(vec<HypernodeID>&& vertices,
        vec<size_t>&& offsets) :
    _vertices(std::move(vertices)),
    _offsets(std::move(offsets)) { }

  vec<HypernodeID> _vertices;
  vec<size_t> _offsets;
};

class PathsBuilder {
 public:
  PathsBuilder() = default;

  size_t currentPathSize() const {
    return _vertices.size() - _offsets.back();
  }

  void appendVertex(const HypernodeID u) {
    _vertices.push_back(u);
  }

  void finishPath() {
    ASSERT(currentPathSize() >= 2);

    _offsets.push_back(_vertices.size());
  }

  void push_back(const Path& path) {
    ASSERT(!hasUnfinishedPath());

    _vertices.insert(_vertices.end(), path.begin(), path.end());
    finishPath();
  }

  Paths build() && {
    ASSERT(!hasUnfinishedPath());

    return Paths(std::move(_vertices), std::move(_offsets));
  }

 private:
  bool hasUnfinishedPath() const {
    return currentPathSize() != 0;
  }

  vec<HypernodeID> _vertices;
  vec<size_t> _offsets{0};
};

}
