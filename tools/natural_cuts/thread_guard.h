#pragma once

#include <cstddef>

#include "mt-kahypar/parallel/thread_management.h"

namespace mt_kahypar::tools {

class ThreadGuard {
 public:
  explicit ThreadGuard(const size_t num_threads) {
    parallel::initialize_tbb(num_threads);
  }

  ~ThreadGuard() {
    parallel::terminate_tbb();
  }

  ThreadGuard(const ThreadGuard&) = delete;
  ThreadGuard& operator=(const ThreadGuard&) = delete;

  ThreadGuard(ThreadGuard&&) = delete;
  ThreadGuard& operator=(ThreadGuard&&) = delete;
};

}