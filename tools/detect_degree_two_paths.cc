
#include <string>
#include <CLI/CLI.hpp>

#include "mt-kahypar/partition/preprocessing/sparsification/degree_two_paths.h"
#include "mt-kahypar/datastructures/static_graph.h"
#include "mt-kahypar/io/hypergraph_factory.h"
#include "mt-kahypar/io/path_io.h"
#include "mt-kahypar/parallel/thread_management.h"

using namespace mt_kahypar;

int main(int argc, char* argv[]) {
  std::string graph_filename;
  std::string paths_filename;
  size_t num_threads = 1;

  CLI::App app;
  app.set_help_flag("--help");
  app.add_option(
    "-h,--graph",
    graph_filename,
    "Graph filename"
  )->required()->check(CLI::ExistingFile);
  app.add_option(
      "-p,--paths-file",
      paths_filename,
      "Output filename for degree-two paths"
  )->required();
  app.add_option(
    "-t,--threads",
    num_threads,
    "Number of threads"
  )->capture_default_str()->check(CLI::PositiveNumber);
  CLI11_PARSE(app, argc, argv);

  parallel::initialize_tbb(num_threads);

  // Read Graph
  const ds::StaticGraph graph = io::readInputFile<ds::StaticGraph>(
      graph_filename,
      FileFormat::Metis,
      true,   // stable_construction
      false,  // remove_single_pin_hes (irrelevant for METIS)
      true    // print_warnings
  );

  // Detect Degree-Two Paths
  const ds::Paths paths = detectDegreeTwoPaths(graph);

  // Write Paths
  io::writePaths(paths_filename, paths);

  parallel::terminate_tbb();

  return 0;
}