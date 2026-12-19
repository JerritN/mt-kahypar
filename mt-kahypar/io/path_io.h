#pragma once

#include <string>

#include "mt-kahypar/datastructures/path.h"

namespace mt_kahypar::io {

ds::Paths readPaths(const std::string& filename);

void writePaths(
    const std::string& filename,
    const ds::Paths& paths);

}