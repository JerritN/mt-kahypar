#pragma once

#include <CLI/CLI.hpp>

#include "tools/natural_cuts/common_options.h"

namespace mt_kahypar::tools {

class DegreeTwoPathsCommand {
 public:
  explicit DegreeTwoPathsCommand(CLI::App& parent);

 private:
  void execute() const;

  GraphInput _graph_input;
  OutputFile _output_file;
  ThreadOptions _thread_options;
};

}