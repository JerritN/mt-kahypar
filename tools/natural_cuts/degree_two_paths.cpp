#include "tools/natural_cuts/degree_two_paths.h"

#include "mt-kahypar/partition/preprocessing/sparsification/degree_two_paths.h"
#include "mt-kahypar/datastructures/static_graph.h"
#include "mt-kahypar/io/hypergraph_factory.h"
#include "mt-kahypar/io/path_io.h"
#include "mt-kahypar/parallel/thread_management.h"

namespace mt_kahypar::tools {

DegreeTwoPathsCommand::DegreeTwoPathsCommand(CLI::App& parent) {
  auto* cmd = parent.add_subcommand(
    "degree-two-paths",
    "Detect maximal paths with degree-two internal vertices."
  );
  
  cmd->add_option(
      "-g,--graph",
      _graph_filename,
      "Input graph in METIS format"
  )->required()->check(CLI::ExistingFile);

  cmd->add_option(
      "-o,--output",
      _output_filename,
      "Output file containing one vertex sequence per path"
  )->required();

  cmd->add_option(
      "-t,--threads",
      _num_threads,
      "Number of worker threads"
  )->capture_default_str()->check(CLI::PositiveNumber);

  cmd->callback([this]() {
    execute();
  });
}

void DegreeTwoPathsCommand::execute() const {
  parallel::initialize_tbb(_num_threads);

  const ds::StaticGraph graph = io::readInputFile<ds::StaticGraph>(
      _graph_filename,
      FileFormat::Metis,
      true,
      false,
      true
  );

  const ds::Paths paths = detectDegreeTwoPaths(graph);

  io::writePaths(_output_filename, paths);

  parallel::terminate_tbb();
}

}