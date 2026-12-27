#include "tools/natural_cuts/voronoi_regions.h"

#include <fstream>

#include "tools/natural_cuts/thread_guard.h"

#include "mt-kahypar/partition/preprocessing/natural_cuts/voronoi.h"
#include "mt-kahypar/datastructures/static_graph.h"
#include "mt-kahypar/io/hypergraph_factory.h"

namespace mt_kahypar::tools {

VoronoiRegionsCommand::VoronoiRegionsCommand(CLI::App& parent) {
  auto* cmd = parent.add_subcommand(
      "voronoi-regions",
      "Generate a region partition using graph Voronoi cells."
  );

  _graph_input.register_options(*cmd);
  _thread_options.registerOptions(*cmd);
  _output_file.registerOptions(*cmd,
      "Output partition containing one 0-based region ID per vertex"
  );

  cmd->add_option(
      "-n,--num-regions",
      _params.num_regions,
      "Number of Voronoi regions to generate"
  )->required()->check(CLI::PositiveNumber);

  cmd->add_option(
      "-l,--lloyd-iterations",
      _params.lloyd_iterations,
      "Number of Lloyd iterations for refining region centers"
  )->capture_default_str()->check(CLI::NonNegativeNumber);

  cmd->add_option(
      "-s,--seed",
      _params.seed,
      "Seed for random number generation"
  )->capture_default_str();

  cmd->callback([this]() {
      execute();
  });
}

void VoronoiRegionsCommand::execute() const {
  ThreadGuard guard(_thread_options.num_threads);

  // Read Graph
  const ds::StaticGraph graph = _graph_input.read();

  if (static_cast<size_t>(_params.num_regions) > graph.initialNumNodes()) {
    throw InvalidInputException("Number of regions exceeds number of vertices");
  }

  // Compute Voronoi Regions
  const ds::Clustering regions = natural_cuts::computeVoronoiRegions(graph, _params);
  ALWAYS_ASSERT(regions.size() == graph.initialNumNodes());

  // Write partition to file
  std::ofstream out_stream(_output_file.filename);
  if (!out_stream.is_open()) {
    throw InvalidInputException("Could not open file for writing: " + _output_file.filename);
  }

  for (const PartitionID& part : regions) {
    out_stream << part << '\n';
  }

  out_stream.close();
  if (out_stream.fail()) {
    throw InvalidInputException("Could not write partition to file: " + _output_file.filename);
  }
}

}