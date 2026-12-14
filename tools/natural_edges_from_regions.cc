
#include <fstream>
#include <string>
#include <CLI/CLI.hpp>

#include "mt-kahypar/partition/context_enum_classes.h"
#include "mt-kahypar/partition/preprocessing/natural_cuts/region_cut.h"
#include "mt-kahypar/datastructures/static_graph.h"
#include "mt-kahypar/datastructures/metadata/edge_metadata_factory.h"
#include "mt-kahypar/io/hypergraph_factory.h"
#include "mt-kahypar/io/hypergraph_io.h"
#include "mt-kahypar/io/metadata_io.h"
#include "mt-kahypar/parallel/thread_management.h"

using namespace mt_kahypar;

int main(int argc, char* argv[]) {
  std::string graph_filename;
  std::string partition_filename;
  std::string natural_edges_filename;
  size_t num_threads = 1;
  natural_cuts::RegionCutParameters params{};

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
  )->required()->check(CLI::ExistingFile);
  app.add_option(
    "-n,--natural-edges",
    natural_edges_filename,
    "Natural edges filename"
  )->required();
  app.add_option(
    "-f,--terminal-fraction",
    params.terminal_fraction,
    "Fraction of terminal nodes"
  )->capture_default_str()->check(CLI::Range(0.0, 1.0));
  app.add_option(
    "-m,--margin",
    params.margin,
    "Margin for natural edges"
  )->capture_default_str()->check(CLI::NonNegativeNumber);
  app.add_option(
    "-t,--threads",
    num_threads,
    "Number of threads"
  )->capture_default_str()->check(CLI::PositiveNumber);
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

  // Read Regions
  ds::Clustering regions{};
  regions.resize(graph.initialNumNodes());
  io::readPartitionFile(
      partition_filename,
      graph.initialNumNodes(),
      regions.data()
  );

  for (const PartitionID region : regions) {
    if (region < 0 || static_cast<size_t>(region) >= graph.initialNumNodes()) {
      throw InvalidInputException("Invalid region ID");
    }
  }

  // Detect Natural Edges
  const auto metadata = natural_cuts::detectNaturalEdges(
      graph,
      regions,
      params
  );

  // Write Natural Edges
  const auto entries = ds::EdgeMetadataFactory::extract(graph, metadata);

  io::writeEdgeMetadata(
      natural_edges_filename,
      entries
  );

  parallel::terminate_tbb();

  return 0;
}