#pragma once

#include <cstddef>

#include "mt-kahypar/parallel/thread_management.h"

namespace mt_kahypar::tools {

class TBBGuard {
 public:
  explicit TBBGuard(const size_t num_threads) {
    parallel::initialize_tbb(num_threads);
  }

  ~TBBGuard() {
    parallel::terminate_tbb();
  }

  TBBGuard(const TBBGuard&) = delete;
  TBBGuard& operator=(const TBBGuard&) = delete;

  TBBGuard(TBBGuard&&) = delete;
  TBBGuard& operator=(TBBGuard&&) = delete;
};

}