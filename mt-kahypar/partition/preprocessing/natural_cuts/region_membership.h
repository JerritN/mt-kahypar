#pragma once

#include <span>

#include "mt-kahypar/parallel/stl/scalable_vector.h"
#include "mt-kahypar/parallel/stl/thread_locals.h"
#include "mt-kahypar/parallel/parallel_counting_sort.h"
#include "mt-kahypar/parallel/thread_management.h"
#include "mt-kahypar/datastructures/hypergraph_common.h"
#include "mt-kahypar/datastructures/static_graph.h"
#include "mt-kahypar/utils/range.h"

namespace mt_kahypar::natural_cuts {

class RegionMembership {
 public:
  using VertexIterator = vec<HypernodeID>::const_iterator;

  void build(const ds::Clustering& regions, size_t num_regions) {
    _vertices.resize(regions.size());

    auto get_region = [&](HypernodeID v) {
      return regions[v];
    };

    _offsets = parallel::counting_sort(
      integer_range<HypernodeID>(regions.size()),
      _vertices,
      num_regions,
      get_region,
      parallel::total_number_of_threads()
    );
  }

  IteratorRange<VertexIterator> vertices(const PartitionID region) const {
    return {
      _vertices.cbegin() + _offsets[region],
      _vertices.cbegin() + _offsets[region + 1]
    };
  }

 private:
  vec<HypernodeID> _vertices;
  vec<uint32_t> _offsets;
};

} // namespace mt_kahypar::natural_cuts