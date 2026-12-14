#pragma once

#include "mt-kahypar/datastructures/metadata/edge_metadata.h"

namespace mt_kahypar::ds {

class EdgeMetadataFactory {
 public:

  template <class Graph>
  static EdgeMetadataInput construct(
      const Graph& graph,
      const EdgeMetadataList& metadata);

  template <class Graph>
  static EdgeMetadataList extract(
      const Graph& graph,
      const EdgeMetadataInput& metadata);

 private:
  EdgeMetadataFactory() = delete;
};

}