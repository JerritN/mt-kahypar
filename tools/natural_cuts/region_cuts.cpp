#include "tools/natural_cuts/region_cuts.h"

#include "tools/natural_cuts/thread_guard.h"

#include "mt-kahypar/partition/context_enum_classes.h"
#include "mt-kahypar/partition/preprocessing/natural_cuts/region_cut.h"
#include "mt-kahypar/datastructures/static_graph.h"
#include "mt-kahypar/datastructures/metadata/edge_metadata_factory.h"
#include "mt-kahypar/io/hypergraph_factory.h"
#include "mt-kahypar/io/hypergraph_io.h"
#include "mt-kahypar/io/metadata_io.h"

namespace mt_kahypar::tools {

RegionCutsCommand::RegionCutsCommand(CLI::App& parent) {
  auto* cmd = parent.add_subcommand(
    "region-cuts",
    "Detect natural edges using minimum cuts between adjacent regions."
  );

  _graph_input.register_options(*cmd);
  _thread_options.registerOptions(*cmd);
  _output_file.registerOptions(*cmd, 
      "Output file containing one pair of 1-based vertex IDs per natural edge"
  );

  cmd->add_option(
      "-r,--regions",
      _regions_filename,
      "Input partition containing one region ID per vertex"
  )->required()->check(CLI::ExistingFile);

  cmd->add_option(
      "-f,--terminal-fraction",
      _params.terminal_fraction,
      "Target fraction of each region's vertex weight assigned to its terminal"
  )->capture_default_str()->check(CLI::Range(0.0, 1.0));

  cmd->add_option(
      "-m,--margin",
      _params.margin,
      "Number of additional BFS layers around each region pair"
  )->capture_default_str()->check(CLI::NonNegativeNumber);

  cmd->callback([this]() {
      execute();
  });
}

void RegionCutsCommand::execute() const {
  ThreadGuard guard(_thread_options.num_threads);

  // Read Graph
  const ds::StaticGraph graph = _graph_input.read();

  // Read Regions
  ds::Clustering regions{};
  regions.resize(graph.initialNumNodes());
  io::readPartitionFile(
      _regions_filename,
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
      _params
  );

  // Write Natural Edges
  const auto entries = ds::EdgeMetadataFactory::extract(graph, metadata);

  io::writeEdgeMetadata(
      _output_file.filename,
      entries
  );
}

}