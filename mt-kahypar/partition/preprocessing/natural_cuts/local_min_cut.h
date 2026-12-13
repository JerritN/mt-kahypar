#pragma once

#include <atomic>
#include <cstddef>
#include <stdexcept>

#include "WHFC/datastructure/flow_hypergraph_builder.h"
#include "WHFC/algorithm/sequential_push_relabel.h"

#include "mt-kahypar/datastructures/hypergraph_common.h"

namespace mt_kahypar::natural_cuts {

class LocalMinCut {
 public:
  LocalMinCut() :
    _network(),
    _solver(_network) { }

  LocalMinCut(const LocalMinCut&) = delete;
  LocalMinCut& operator=(const LocalMinCut&) = delete;
  LocalMinCut(LocalMinCut&&) = delete;
  LocalMinCut& operator=(LocalMinCut&&) = delete;

  void reset(const size_t num_nodes) {
    _network.clear();

    for (size_t i = 0; i < num_nodes; ++i) {
      _network.addNode(1);
    }
  }

  void addEdge(const HypernodeID u,
               const HypernodeID v,
               const HyperedgeWeight capacity) {
    _network.startHyperedge(capacity);
    _network.addPin(whfc::Node(u));
    _network.addPin(whfc::Node(v));
  }

  void compute(const HypernodeID source,
               const HypernodeID sink) {
    _network.finalize();

    _solver.reset();
    _solver.initialize(
        whfc::Node(source),
        whfc::Node(sink)
    );

    if (!_solver.findMinCuts()) {
      throw std::runtime_error("Minimum cut computation failed");
    }
  }

  bool isSourceSide(const HypernodeID u) const {
    return _solver.isSourceReachable(whfc::Node(u));
  }

  whfc::Flow value() const {
    return _solver.flow_value;
  }

 private:
  whfc::FlowHypergraphBuilder _network;
  whfc::SequentialPushRelabel _solver;
};

} // namespace mt_kahypar::natural_cuts