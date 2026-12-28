#include "tools/natural_cuts/degree_two_paths.h"
#include "tools/natural_cuts/tbb_guard.h"

#include "mt-kahypar/partition/preprocessing/sparsification/degree_two_paths.h"
#include "mt-kahypar/datastructures/static_graph.h"
#include "mt-kahypar/io/path_io.h"

namespace mt_kahypar::tools {

void DegreeTwoPathsCommand::registerOptions(CLI::App& cmd) {
  _graph_input.registerOptions(cmd);
  _thread_options.registerOptions(cmd);
  _output_file.registerOptions(cmd, 
      "Output file containing one sequence of 1-based vertex IDs per path"
  );
}

void DegreeTwoPathsCommand::execute() const {
  TBBGuard guard(_thread_options.num_threads);

  const ds::StaticGraph graph = _graph_input.read();
  const ds::Paths paths = detectDegreeTwoPaths(graph);

  io::writePaths(_output_file.filename, paths);
}

}