#pragma once

#include <string>
#include <CLI/CLI.hpp>

#include "tools/natural_cuts/common_options.h"
#include "mt-kahypar/partition/preprocessing/natural_cuts/region_cut.h"

namespace mt_kahypar::tools {

class RegionCutsCommand {
 public:
  explicit RegionCutsCommand(CLI::App& parent);

 private:
  void execute() const;

  GraphInput _graph_input;
  OutputFile _output_file;
  ThreadOptions _thread_options;

  std::string _regions_filename;
  natural_cuts::RegionCutParameters _params{};
};

}