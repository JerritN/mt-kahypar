#pragma once

#include <string>
#include <CLI/CLI.hpp>
#include "mt-kahypar/partition/preprocessing/natural_cuts/voronoi.h"

namespace mt_kahypar::tools {

class VoronoiRegionsCommand {
 public:
  explicit VoronoiRegionsCommand(CLI::App& parent);

 private:
  void execute() const;

  std::string _graph_filename;
  std::string _output_filename;
  size_t _num_threads = 1;
  natural_cuts::VoronoiParameters _params{};
};

}