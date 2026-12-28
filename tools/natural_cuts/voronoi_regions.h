#pragma once

#include <CLI/CLI.hpp>

#include "tools/natural_cuts/common_options.h"
#include "mt-kahypar/partition/preprocessing/natural_cuts/voronoi.h"

namespace mt_kahypar::tools {

class VoronoiRegionsCommand {
 public:
  static constexpr auto description =
      "Generate a region partition using graph Voronoi cells.";

  void registerOptions(CLI::App& cmd);

  void execute() const;

 private:
  GraphInput _graph_input;
  OutputFile _output_file;
  ThreadOptions _thread_options;

  natural_cuts::VoronoiParameters _params{};
};

}