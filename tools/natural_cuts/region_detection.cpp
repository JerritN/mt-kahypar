#include "tools/natural_cuts/region_detection.h"

#include "mt-kahypar/partition/context_enum_classes.h"
#include "mt-kahypar/partition/preprocessing/natural_cuts/region_cut.h"
#include "mt-kahypar/datastructures/static_graph.h"
#include "mt-kahypar/datastructures/metadata/edge_metadata_factory.h"
#include "mt-kahypar/io/hypergraph_factory.h"
#include "mt-kahypar/io/hypergraph_io.h"
#include "mt-kahypar/io/metadata_io.h"
#include "mt-kahypar/parallel/thread_management.h"

namespace mt_kahypar::tools {

RegionDetectionCommand::RegionDetectionCommand(CLI::App& parent) {
  auto* cmd = parent.add_subcommand(
    "region-cuts",
    "Detect natural edges between adjacent regions."
  );

  cmd->add_option(
      "-g,--graph",
      _graph_filename,
      "Input graph in METIS format"
  )->required()->check(CLI::ExistingFile);

  cmd->add_option(
      "-r,--regions",
      _region_filename,
      "Input regions in partition file format"
  )->required()->check(CLI::ExistingFile);

  cmd->add_option(
      "-o,--output",
      _output_filename,
      "Output file containing edge metadata for natural cuts"
  )->required();

  cmd->add_option(
      "-f,--terminal-fraction",
      _params.terminal_fraction,
      "Fraction of terminal nodes"
  )->capture_default_str()->check(CLI::Range(0.0, 1.0));

  cmd->add_option(
      "-m,--margin",
      _params.margin,
      "Margin for natural cuts"
  )->capture_default_str()->check(CLI::NonNegativeNumber);

  cmd->add_option(
      "-t,--threads",
      _num_threads,
      "Number of worker threads"
  )->capture_default_str()->check(CLI::PositiveNumber);

  cmd->callback([this]() {
    execute();
  });
}

void RegionDetectionCommand::execute() const {
  parallel::initialize_tbb(_num_threads);

  // Read Graph
  ds::StaticGraph graph = io::readInputFile<ds::StaticGraph>(
      _graph_filename,
      FileFormat::Metis,
      true,   // stable_construction
      false,  // remove_single_pin_hes (irrelevant for METIS)
      true    // print_warnings
  );

  // Read Regions
  ds::Clustering regions{};
  regions.resize(graph.initialNumNodes());
  io::readPartitionFile(
      _region_filename,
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
      _output_filename,
      entries
  );

  parallel::terminate_tbb();
}

}