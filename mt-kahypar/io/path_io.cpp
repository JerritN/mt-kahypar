#include "mt-kahypar/io/path_io.h"

#include <fstream>

namespace mt_kahypar::io {

ds::Paths readPaths(const std::string& filename) {
  std::ifstream file(filename);
  if (!file) {
    throw InvalidInputException("Could not open path file: " + filename);
  }

  ds::Paths paths;

  std::string line;
  while (std::getline(file, line)) {
    std::istringstream line_stream(line);

    ds::Path path;
    HypernodeID node;
    while (line_stream >> node) {
      path.push_back(node);
    }

    paths.push_back(path);
  }

  if (file.bad()) {
    throw InvalidInputException("Error while reading path file: " + filename);
  }

  return paths;
}

void writePaths(
    const std::string& filename,
    const ds::Paths& paths) {
  std::ofstream file(filename);
  if (!file) {
    throw InvalidInputException("Could not open path file: " + filename);
  }

  for (const ds::Path& path : paths) {
    for (const HypernodeID node : path) {
      file << node << " ";
    }
    file << std::endl;
  }

  file.close();

  if (!file) {
    throw InvalidInputException("Error while writing path file: " + filename);
  }
}

}