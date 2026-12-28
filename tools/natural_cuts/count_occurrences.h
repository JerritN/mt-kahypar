#pragma once

#include <CLI/CLI.hpp>
#include <vector>
#include <string>

#include "tools/natural_cuts/common_options.h"

namespace mt_kahypar::tools {

struct NaturalEdgeEnsembleInput {
  std::vector<std::string> filenames;

  void registerOptions(CLI::App& cmd);
};

class DirectOccurrencesCommand {
 public:
  static constexpr auto description =
      "Count detections of identical undirected edges.";

  void registerOptions(CLI::App& cmd);

  void execute() const;

 private:
  NaturalEdgeEnsembleInput _members;
  OutputFile _output_file;
};

class PathAwareOccurrencesCommand {
 public:
  static constexpr auto description =
      "Count natural edge detections using "
      "degree-two path representatives.";

  void registerOptions(CLI::App& cmd);

  void execute() const;

 private:
  NaturalEdgeEnsembleInput _members;
  OutputFile _output_file;

  std::string _paths_filename;
  std::string _representative = "middle";
};

}