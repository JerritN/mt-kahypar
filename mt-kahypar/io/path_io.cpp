#include "mt-kahypar/io/path_io.h"

#include <sstream>
#include <fstream>

#include "mt-kahypar/utils/exception.h"

namespace mt_kahypar::io {

ds::Paths readPaths(const std::string& filename) {
  std::ifstream file(filename);
  if (!file) {
    throw InvalidInputException("Could not open path file: " + filename);
  }

  ds::Paths paths;

  std::string line;
  size_t line_number = 0;

  while (std::getline(file, line)) {
    ++line_number;
    std::istringstream line_stream(line);

    if ((line_stream >> std::ws).eof()) {
      continue;
    }

    ds::Path& path = paths.emplace_back();

    while (!(line_stream >> std::ws).eof()) {
      HypernodeID node;

      if (line_stream.peek() == '-' ||
          !(line_stream >> node) ||
          node == 0) {
        throw InvalidInputException(
            "Invalid vertex ID at line " + std::to_string(line_number));
      }

      path.push_back(node - 1);
    }

    if (path.size() < 2) {
      throw InvalidInputException("Invalid path at line " + std::to_string(line_number));
    }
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
    for (size_t i = 0; i < path.size(); ++i) {
      if (i > 0) {
        file << ' ';
      }
      file << path[i] + 1;
    }
    file << '\n';
  }

  file.close();

  if (!file) {
    throw InvalidInputException("Error while writing path file: " + filename);
  }
}

}