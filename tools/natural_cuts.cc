#include <CLI/CLI.hpp>
#include <cstdlib>
#include <exception>
#include <iostream>

#include "tools/natural_cuts/degree_two_paths.h"
#include "tools/natural_cuts/voronoi_regions.h"
#include "tools/natural_cuts/region_cuts.h"

using namespace mt_kahypar::tools;

int main(int argc, char* argv[]) {
  CLI::App app{"Natural cut algorithms"};

  app.require_subcommand(1, 1);

  RegionCutsCommand region_cuts(app);
  VoronoiRegionsCommand voronoi_regions(app);
  DegreeTwoPathsCommand degree_two_paths(app);

  try {
    CLI11_PARSE(app, argc, argv);
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << '\n';
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}