#include "tools/natural_cuts/degree_two_paths.h"
#include "tools/natural_cuts/thread_guard.h"

#include "mt-kahypar/partition/preprocessing/sparsification/degree_two_paths.h"
#include "mt-kahypar/datastructures/static_graph.h"
#include "mt-kahypar/io/path_io.h"

namespace mt_kahypar::tools {

DegreeTwoPathsCommand::DegreeTwoPathsCommand(CLI::App& parent) {
  auto* cmd = parent.add_subcommand(
      "degree-two-paths",
      "Detect maximal degree-two paths and isolated cycles."
  );

  _graph_input.register_options(*cmd);
  _thread_options.registerOptions(*cmd);
  _output_file.registerOptions(*cmd, 
      "Output file containing one sequence of 1-based vertex IDs per path"
  );

  cmd->callback([this]() {
    execute();
  });
}

void DegreeTwoPathsCommand::execute() const {
  ThreadGuard guard(_thread_options.num_threads);

  const ds::StaticGraph graph = _graph_input.read();
  const ds::Paths paths = detectDegreeTwoPaths(graph);

  io::writePaths(_output_file.filename, paths);
}

}