#pragma once

#include <CLI/CLI.hpp>

#include "tools/natural_cuts/common_options.h"

namespace mt_kahypar::tools {

class DegreeTwoPathsCommand {
 public:
  static constexpr auto description =
      "Detect maximal degree-two paths and isolated cycles.";

  void registerOptions(CLI::App& cmd);

  void execute() const;

 private:
  GraphInput _graph_input;
  OutputFile _output_file;
  ThreadOptions _thread_options;
};

}