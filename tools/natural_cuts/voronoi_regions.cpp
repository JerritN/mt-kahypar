#include "tools/natural_cuts/voronoi_regions.h"

#include <fstream>

#include "mt-kahypar/partition/preprocessing/natural_cuts/voronoi.h"
#include "mt-kahypar/datastructures/static_graph.h"
#include "mt-kahypar/io/hypergraph_factory.h"
#include "mt-kahypar/parallel/thread_management.h"

namespace mt_kahypar::tools {

VoronoiRegionsCommand::VoronoiRegionsCommand(CLI::App& parent) {
  auto* cmd = parent.add_subcommand(
    "voronoi-regions",
    "Generate a region partition using graph Voronoi cells."
  );

  cmd->add_option(
    "-g,--graph",
    _graph_filename,
    "Graph file in METIS format"
  )->required()->check(CLI::ExistingFile);
  cmd->add_option(
    "-o,--output",
    _output_filename,
    "Output file containing the computed Voronoi regions"
  )->required();
  cmd->add_option(
    "-n,--num-regions",
    _params.num_regions,
    "Number of Voronoi regions"
  )->required()->check(CLI::PositiveNumber);
  cmd->add_option(
    "-l,--lloyd-iterations",
    _params.lloyd_iterations,
    "Number of Lloyd iterations"
  )->capture_default_str()->check(CLI::NonNegativeNumber);
  cmd->add_option(
    "-s,--seed",
    _params.seed,
    "Random seed"
  )->capture_default_str();
  cmd->add_option(
    "-t,--threads",
    _num_threads,
    "Number of worker threads"
  )->capture_default_str()->check(CLI::PositiveNumber);

  cmd->callback([this]() {
    execute();
  });
}

void VoronoiRegionsCommand::execute() const {
  parallel::initialize_tbb(_num_threads);

  // Read Graph
  ds::StaticGraph graph = io::readInputFile<ds::StaticGraph>(
      _graph_filename,
      FileFormat::Metis,
      true,   // stable_construction
      false,  // remove_single_pin_hes (irrelevant for METIS)
      true    // print_warnings
  );

  if (static_cast<size_t>(_params.num_regions) > graph.initialNumNodes()) {
    throw InvalidInputException("Number of regions exceeds number of vertices");
  }

  // Compute Voronoi Regions
  ds::Clustering regions = natural_cuts::computeVoronoiRegions(graph, _params);
  ALWAYS_ASSERT(regions.size() == graph.initialNumNodes());

  // Write partition to file
  std::ofstream out_stream(_output_filename.c_str());
  if (!out_stream.is_open()) {
    throw InvalidInputException("Could not open file for writing: " + _output_filename);
  }

  for (const PartitionID& part : regions) {
    out_stream << part << '\n';
  }

  out_stream.close();
  if (out_stream.fail()) {
    throw InvalidInputException("Could not write partition to file: " + _output_filename);
  }

  parallel::terminate_tbb();
}

}