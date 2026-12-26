#include <CLI/CLI.hpp>

#include "tools/natural_cuts/degree_two_paths.h"
#include "tools/natural_cuts/voronoi_regions.h"
#include "tools/natural_cuts/region_detection.h"

using namespace mt_kahypar::tools;

int main(int argc, char* argv[]) {
  CLI::App app{"Natural cut algorithms"};

  app.require_subcommand(1, 1);

  RegionDetectionCommand region_detection(app);
  VoronoiRegionsCommand voronoi_regions(app);
  DegreeTwoPathsCommand degree_two_paths(app);

  CLI11_PARSE(app, argc, argv);

  return 0;
}