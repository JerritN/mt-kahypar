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

  ds::PathsBuilder paths_builder;

  std::string line;
  size_t line_number = 0;

  while (std::getline(file, line)) {
    ++line_number;
    std::istringstream line_stream(line);

    if ((line_stream >> std::ws).eof()) {
      continue;
    }

    while (!(line_stream >> std::ws).eof()) {
      HypernodeID node;

      if (line_stream.peek() == '-' ||
          !(line_stream >> node) ||
          node == 0) {
        throw InvalidInputException(
            "Invalid vertex ID at line " + std::to_string(line_number));
      }

      paths_builder.appendVertex(node - 1);
    }

    paths_builder.finishPath();
  }

  if (file.bad()) {
    throw InvalidInputException("Error while reading path file: " + filename);
  }

  return std::move(paths_builder).build();
}

void writePaths(
    const std::string& filename,
    const ds::Paths& paths) {
  std::ofstream file(filename);
  if (!file) {
    throw InvalidInputException("Could not open path file: " + filename);
  }

  for (size_t i = 0; i < paths.size(); ++i) {
    const auto path = paths[i];
    auto it = path.begin();

    file << (*it + 1);

    while (++it != path.end()) {
      file << ' ' << (*it + 1);
    }

    file << '\n';
  }

  file.close();

  if (!file) {
    throw InvalidInputException("Error while writing path file: " + filename);
  }
}

}