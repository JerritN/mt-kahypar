
#include <fstream>
#include <string>
#include <CLI/CLI.hpp>

#include "mt-kahypar/partition/preprocessing/natural_cuts/voronoi.h"
#include "mt-kahypar/io/hypergraph_io.h"
#include "mt-kahypar/datastructures/static_graph.h"
#include "mt-kahypar/datastructures/static_graph_factory.h"
#include "mt-kahypar/io/hypergraph_factory.h"
#include "mt-kahypar/parallel/thread_management.h"

using namespace mt_kahypar;

int main(int argc, char* argv[]) {
  std::string graph_filename;
  std::string partition_filename;
  size_t num_threads = 1;
  natural_cuts::VoronoiParameters params{};

  CLI::App app;
  app.set_help_flag("--help");
  app.add_option(
    "-h,--graph",
    graph_filename,
    "Graph filename"
  )->required()->check(CLI::ExistingFile);
  app.add_option(
    "-p,--partition-file",
    partition_filename,
    "Partition Filename"
  )->required();
  app.add_option(
    "-k,--regions",
    params.num_regions,
    "Number of Voronoi regions"
  )->required();
  app.add_option(
    "-l,--lloyd-iterations",
    params.lloyd_iterations,
    "Number of Lloyd iterations"
  )->capture_default_str()->check(CLI::NonNegativeNumber);
  app.add_option(
    "-s,--seed",
    params.seed,
    "Random seed"
  )->capture_default_str();
  app.add_option(
    "-t,--threads",
    num_threads,
    "Number of threads"
  )->capture_default_str()->check(CLI::NonNegativeNumber);
  CLI11_PARSE(app, argc, argv);

  parallel::initialize_tbb(num_threads);

  // Read Graph
  ds::StaticGraph graph = io::readInputFile<ds::StaticGraph>(
      graph_filename,
      FileFormat::Metis,
      true,   // stable_construction
      false,  // remove_single_pin_hes (irrelevant for METIS)
      true    // print_warnings
  );

  if (static_cast<size_t>(params.num_regions) > graph.initialNumNodes()) {
    throw InvalidInputException("Number of regions exceeds number of vertices");
  }

  // Compute Voronoi Regions
  ds::Clustering regions = natural_cuts::computeVoronoiRegions(graph, params);
  ALWAYS_ASSERT(regions.size() == graph.initialNumNodes());

  // Write partition to file
  std::ofstream out_stream(partition_filename.c_str());
  if (!out_stream.is_open()) {
    throw InvalidInputException("Could not open file for writing: " + partition_filename);
  }

  for (const PartitionID& part : regions) {
    out_stream << part << '\n';
  }

  out_stream.close();
  if (out_stream.fail()) {
    throw InvalidInputException("Could not write partition to file: " + partition_filename);
  }

  parallel::terminate_tbb();

  return 0;
}