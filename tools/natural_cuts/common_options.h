#pragma once

#include <string>
#include <CLI/CLI.hpp>

#include "mt-kahypar/datastructures/static_graph.h"
#include "mt-kahypar/io/hypergraph_factory.h"

namespace mt_kahypar::tools {

struct GraphInput {
  std::string filename;

  void registerOptions(CLI::App& cmd) {
    cmd.add_option(
        "-g,--graph",
        filename,
        "Input graph in METIS format"
    )->required()->check(CLI::ExistingFile);
  }

  ds::StaticGraph read() const {
    return io::readInputFile<ds::StaticGraph>(
        filename,
        FileFormat::Metis,
        true,   // stable_construction
        false,  // remove_single_pin_hes
        true    // print_warnings
    );
  }
};

struct ThreadOptions {
  size_t num_threads = 1;

  void registerOptions(CLI::App& cmd) {
    cmd.add_option(
        "-t,--threads",
        num_threads,
        "Number of worker threads"
    )->capture_default_str()->check(CLI::PositiveNumber);
  }
};

struct OutputFile {
  std::string filename;

  void registerOptions(
      CLI::App& cmd,
      const std::string& description) {
    cmd.add_option(
        "-o,--output",
        filename,
        description
    )->required();
  }
};

}