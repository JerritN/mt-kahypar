#pragma once

#include <CLI/CLI.hpp>
#include <string>
#include <cstdint>
#include <limits>

#include "tools/natural_cuts/common_options.h"

namespace mt_kahypar::tools {

struct OccurrenceRange {
  uint32_t minimum = 1;
  uint32_t maximum = std::numeric_limits<uint32_t>::max();

  bool contains(const uint32_t count) const noexcept {
    return minimum <= count && count <= maximum;
  }
};

class EdgeSelectionCommand {
 public:
  static constexpr auto description =
      "Select natural edges based on their occurrence counts.";

  void registerOptions(CLI::App& cmd);

  void execute() const;

 private:
  std::string _occurrences_filename;
  OutputFile _output_file;

  OccurrenceRange _range;
};

}