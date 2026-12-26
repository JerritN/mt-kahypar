#pragma once

#include <string>
#include <CLI/CLI.hpp>

#include "mt-kahypar/partition/preprocessing/natural_cuts/region_cut.h"

namespace mt_kahypar::tools {

class RegionDetectionCommand {
 public:
  explicit RegionDetectionCommand(CLI::App& parent);

 private:
  void execute() const;

  std::string _graph_filename;
  std::string _region_filename;
  std::string _output_filename;
  size_t _num_threads = 1;
  natural_cuts::RegionCutParameters _params{};
};

}