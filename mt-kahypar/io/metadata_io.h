#pragma once

#include <string>

#include "mt-kahypar/datastructures/metadata/edge_metadata.h"

namespace mt_kahypar::io {

ds::EdgeMetadataList readEdgeMetadata(
    const std::string& filename,
    EdgeMetadataType type);

void writeEdgeMetadata(
    const std::string& filename,
    const ds::EdgeMetadataList& metadata);

} // namespace mt_kahypar::io