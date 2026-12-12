
#include <algorithm>
#include <functional>
#include <string>
#include <unordered_map>

#include "mt-kahypar/datastructures/metadata/edge_metadata_factory.h"
#include "mt-kahypar/datastructures/metadata/edge_metadata_traits.h"
#include "mt-kahypar/datastructures/static_graph.h"
#include "mt-kahypar/utils/exception.h"

namespace mt_kahypar::ds {

namespace{

struct EdgeKey {
  HypernodeID u;
  HypernodeID v;

  bool operator==(const EdgeKey& other) const noexcept {
    return u == other.u && v == other.v;
  }
};

inline EdgeKey makeEdgeKey(HypernodeID u, HypernodeID v) {
  return {std::min(u, v), std::max(u, v)};
}

struct EdgeKeyHash {
  size_t operator()(const EdgeKey& key) const noexcept {
    const size_t h1 = std::hash<HypernodeID>{}(key.u);
    const size_t h2 = std::hash<HypernodeID>{}(key.v);

    // Combine endpoint hashes using the classic Boost hash_combine formula.
    // https://www.boost.org/doc/libs/1_53_0/doc/html/hash/reference.html
    return h1 ^ (h2 + size_t{0x9e3779b9U} + (h1 << 6) + (h1 >> 2));
  }
};

using EdgeLookup = std::unordered_map<EdgeKey, HyperedgeID, EdgeKeyHash>;

template<class Graph>
EdgeLookup buildEdgeLookup(const Graph& graph) {
  EdgeLookup lookup;
  lookup.reserve(graph.maxUniqueID());

  for (const HyperedgeID& he : graph.edges()) {
    const HypernodeID u = graph.edgeSource(he);
    const HypernodeID v = graph.edgeTarget(he);
    const EdgeKey key = makeEdgeKey(u, v);
    const HyperedgeID unique_edge_id = graph.uniqueEdgeID(he);

    const auto [it, inserted] = lookup.emplace(key, unique_edge_id);

    if (!inserted && it->second != unique_edge_id) {
      throw InvalidInputException("Endpoint-based metadata cannot distinguish parallel edges.");
    }
  }
  return lookup;
}

template<class Graph, EdgeMetadataType Type>
EdgeMetadataInput constructImpl(
    const Graph& graph,
    const EdgeMetadataList& metadata) {
  using Traits = EdgeMetadataTraits<Type>;
    
  EdgeMetadataInput edge_metadata;
  edge_metadata.type = metadata.type;
  edge_metadata.values.resize(graph.maxUniqueID(), Traits::defaultValue());

  const EdgeLookup lookup = buildEdgeLookup(graph);

  for (const auto& entry : metadata.entries) {
    const EdgeKey key = makeEdgeKey(entry.u, entry.v);
    const auto it = lookup.find(key);
    if (it == lookup.end()) {
      throw InvalidInputException("Edge (" + std::to_string(entry.u + 1) + ", " + std::to_string(entry.v + 1) + ") not found in graph");
    }
    const HyperedgeID unique_edge_id = it->second;
    edge_metadata.values[unique_edge_id] = entry.value;
  }

  return edge_metadata;
}

template<class Graph, EdgeMetadataType Type>
EdgeMetadataList extractImpl(
    const Graph& graph,
    const EdgeMetadataInput& metadata) {
  using Traits = EdgeMetadataTraits<Type>;

  ALWAYS_ASSERT(metadata.values.size() == graph.maxUniqueID());

  EdgeMetadataList result;
  result.type = Type;

  for (const HyperedgeID e : graph.edges()) {
    const HypernodeID u = graph.edgeSource(e);
    const HypernodeID v = graph.edgeTarget(e);

    // Visit each undirected edge once.
    if (u >= v) continue;

    const auto& value = metadata.values[graph.uniqueEdgeID(e)];

    if (!Traits::isDefault(value)) {
      result.entries.push_back({u, v, value});
    }
  }

  return result;
}

}  // namespace

template<class Graph>
EdgeMetadataInput EdgeMetadataFactory::construct(
    const Graph& graph,
    const EdgeMetadataList& metadata) {
  switch (metadata.type) {
    case EdgeMetadataType::natural_edge:
      return constructImpl<Graph, EdgeMetadataType::natural_edge>(graph, metadata);
    default:
      throw InvalidInputException("Unsupported edge metadata type."); 
  }
}

template <class Graph>
EdgeMetadataList EdgeMetadataFactory::extract(
    const Graph& graph,
    const EdgeMetadataInput& metadata) {
  switch (metadata.type) {
    case EdgeMetadataType::natural_edge:
      return extractImpl<Graph, EdgeMetadataType::natural_edge>(graph, metadata);
    default:
      throw InvalidInputException("Unsupported edge metadata type.");
  }
}

template EdgeMetadataInput EdgeMetadataFactory::construct<StaticGraph>(
    const StaticGraph&, const EdgeMetadataList&);

template EdgeMetadataList EdgeMetadataFactory::extract<StaticGraph>(
    const StaticGraph&, const EdgeMetadataInput&);

}  // namespace mt_kahypar::ds