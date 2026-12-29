#include <CLI/CLI.hpp>
#include <cstdlib>
#include <exception>
#include <iostream>

#include "tools/natural_cuts/command_group.h"
#include "tools/natural_cuts/degree_two_paths.h"
#include "tools/natural_cuts/voronoi_regions.h"
#include "tools/natural_cuts/region_cuts.h"
#include "tools/natural_cuts/count_occurrences.h"
#include "tools/natural_cuts/edge_selection.h"

using namespace mt_kahypar::tools;

int main(int argc, char* argv[]) {
  CLI::App app{"Natural cut algorithms"};

  CommandGroup root(app);

  root.add<VoronoiRegionsCommand>("voronoi-regions");
  root.add<RegionCutsCommand>("region-cuts");
  root.add<DegreeTwoPathsCommand>("degree-two-paths");
  root.add<EdgeSelectionCommand>("edge-selection");

  auto occurrences = root.addGroup(
    "edge-occurrences",
    "Count natural edge detections across multiple input sets.");

  occurrences.add<DirectOccurrencesCommand>("direct");
  occurrences.add<PathAwareOccurrencesCommand>("path-aware");

  try {
    CLI11_PARSE(app, argc, argv);
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << '\n';
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}