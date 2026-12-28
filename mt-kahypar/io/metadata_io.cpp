#include "mt-kahypar/io/metadata_io.h"

#include <cstddef>
#include <fstream>
#include <istream>
#include <sstream>
#include <string>
#include <string_view>

#include "mt-kahypar/datastructures/metadata/edge_metadata.h"
#include "mt-kahypar/datastructures/metadata/edge_metadata_traits.h"
#include "mt-kahypar/datastructures/hypergraph_common.h"
#include "mt-kahypar/partition/context_enum_classes.h"
#include "mt-kahypar/utils/exception.h"

namespace mt_kahypar::io {

namespace {

static constexpr char HEADER_PREFIX = '@';

struct NaturalEdgeIO {
  static constexpr EdgeMetadataType type = EdgeMetadataType::natural_edge;
  static constexpr bool has_header = false;

  ds::EdgeMetadataValue parseValue(std::istream&) const {
    return ds::EdgeMetadataValue{.is_natural_edge = true};
  }

  void writeValue(std::ostream&, const ds::EdgeMetadataValue&) const {}
};

struct EdgeOccurrenceIO {
  static constexpr EdgeMetadataType type = EdgeMetadataType::edge_occurrence;
  static constexpr bool has_header = true;

  ds::EdgeMetadataValue parseValue(std::istream& stream) const {
    uint32_t occurrence_count;
    if (!(stream >> occurrence_count)) {
      throw InvalidInputException("Invalid edge occurrence value.");
    }
    return ds::EdgeMetadataValue{.occurrence_count = occurrence_count};
  }

  void writeValue(std::ostream& stream, const ds::EdgeMetadataValue& value) const {
    stream << value.occurrence_count << " ";
  }

  ds::EdgeMetadataInfo readInfo(std::istream& stream) const {
    ds::EdgeMetadataInfo info{};
    uint32_t observations;
    if (stream >> observations) {
      info.observations = observations;
    }
    return info;
  }

  void writeInfo(std::ostream& stream, const ds::EdgeMetadataInfo& info) const {
    if (info.observations.has_value()) {
      stream << info.observations.value();
    }
  }
};

template<class Parser>
ds::EdgeMetadataList readEdgeMetadataImpl(
    const std::string& filename,
    Parser parser) {

  std::ifstream file(filename);
  if (!file) {
    throw InvalidInputException("Could not open edge metadata file: " + filename);
  }

  ds::EdgeMetadataList metadata_list{};
  metadata_list.type = Parser::type;

  std::string header_line;
  if (file.peek() == HEADER_PREFIX) {
    std::getline(file, header_line);
  }

  if constexpr (Parser::has_header) {
    if (header_line.empty()) {
      throw InvalidInputException("Missing edge metadata header in file: " + filename);
    }

    std::istringstream header_stream(header_line.substr(1));
    metadata_list.info = parser.readInfo(header_stream);
    header_stream >> std::ws;
    if (!header_stream.eof()) {
      throw InvalidInputException("Unexpected content in edge metadata header: " + filename);
    }
  } else if (!header_line.empty()) {
    throw InvalidInputException("Unexpected header in edge metadata file: " + filename);
  }

  std::string line;
  size_t line_number = 0;

  while (std::getline(file, line)) {
    ++line_number;

    std::istringstream line_stream(line);

    ds::EdgeMetadataEntry entry{};
    entry.value = parser.parseValue(line_stream);

    if (!(line_stream >> entry.u >> entry.v)) {
      throw InvalidInputException("Invalid edge metadata at line " + std::to_string(line_number));
    }

    if (entry.u == 0 || entry.v == 0) {
      throw InvalidInputException("Vertex IDs must be positive at line " + std::to_string(line_number));
    }

    line_stream >> std::ws;
    if (!line_stream.eof()) {
      throw InvalidInputException("Unexpected content at line " + std::to_string(line_number));
    }

    --entry.u;
    --entry.v;

    metadata_list.entries.push_back(entry);
  }

  if (file.bad()) {
    throw InvalidInputException("Error reading edge metadata file: " + filename);
  }

  return metadata_list;
}

template<class Writer>
void writeEdgeMetadataImpl(
    const std::string& filename,
    const ds::EdgeMetadataList& metadata,
    Writer writer) {

  using Traits = ds::EdgeMetadataTraits<Writer::type>;

  std::ofstream file(filename);
  if (!file) {
    throw InvalidInputException("Could not open edge metadata file: " + filename);
  }

  if constexpr (Writer::has_header) {
    file << HEADER_PREFIX;
    writer.writeInfo(file, metadata.info);
    file << "\n";
  }

  for (const auto& entry : metadata.entries) {
    if (Traits::isDefault(entry.value)) continue;
    writer.writeValue(file, entry.value);
    file << (entry.u + 1) << " " << (entry.v + 1) << "\n";
  }

  file.close();

  if (!file) {
    throw InvalidInputException("Could not write edge metadata file: " + filename);
  }
}

} // namespace

ds::EdgeMetadataList readEdgeMetadata(const std::string& filename, EdgeMetadataType type) {
  switch (type) {
    case EdgeMetadataType::natural_edge:
      return readEdgeMetadataImpl(filename, NaturalEdgeIO());
    case EdgeMetadataType::edge_occurrence:
      return readEdgeMetadataImpl(filename, EdgeOccurrenceIO());
    default:
      throw InvalidInputException("Unsupported edge metadata type.");
  }
}

void writeEdgeMetadata(const std::string& filename, const ds::EdgeMetadataList& metadata) {
  switch (metadata.type) {
    case EdgeMetadataType::natural_edge:
      return writeEdgeMetadataImpl(filename, metadata, NaturalEdgeIO());
    case EdgeMetadataType::edge_occurrence:
      return writeEdgeMetadataImpl(filename, metadata, EdgeOccurrenceIO());
    default:
      throw InvalidInputException("Unsupported edge metadata type.");
  }
}

} // namespace mt_kahypar::io