#pragma once

#include <CLI/CLI.hpp>

#include "tools/natural_cuts/common_options.h"
#include "mt-kahypar/partition/preprocessing/natural_cuts/voronoi.h"

namespace mt_kahypar::tools {

class VoronoiRegionsCommand {
 public:
  explicit VoronoiRegionsCommand(CLI::App& parent);

 private:
  void execute() const;

  GraphInput _graph_input;
  OutputFile _output_file;
  ThreadOptions _thread_options;

  natural_cuts::VoronoiParameters _params{};
};

}