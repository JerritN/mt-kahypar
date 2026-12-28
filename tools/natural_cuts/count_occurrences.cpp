#include "tools/natural_cuts/count_occurrences.h"

#include <ranges>

#include "mt-kahypar/datastructures/metadata/edge_metadata.h"
#include "mt-kahypar/partition/preprocessing/natural_cuts/consensus/edge_occurrences.h"
#include "mt-kahypar/partition/preprocessing/natural_cuts/consensus/path_mapping.h"
#include "mt-kahypar/io/metadata_io.h"
#include "mt-kahypar/io/path_io.h"

namespace mt_kahypar::tools {

namespace {

template<class Mapping>
ds::EdgeMetadataList countOccurrences(
    const std::vector<std::string>& filenames,
    const Mapping& mapping) {

  natural_cuts::EdgeOccurrenceCounter counter;

  for (const auto& filename : filenames) {
    const auto member = io::readEdgeMetadata(
        filename,
        EdgeMetadataType::natural_edge);

    counter.add(member, mapping);
  }

  return std::move(counter).build();
}

void writeOccurrences(
    const std::string& filename,
    ds::EdgeMetadataList occurrences) {

  std::ranges::sort(
    occurrences.entries,
    {},
    &ds::EdgeMetadataEntry::key);

  io::writeEdgeMetadata(
      filename,
      occurrences);
}

auto resolveRepresentativeFunction(const std::string& representative) {
  if (representative == "middle") {
    return natural_cuts::middleEdge;
  } else if (representative == "minimum") {
    return natural_cuts::minimumEdge;
  } else {
    throw InvalidInputException(
        "Invalid representative function: " + representative);
  }
}

}

void NaturalEdgeEnsembleInput::registerOptions(CLI::App& cmd) {
  cmd.add_option(
      "-m,--members",
      filenames,
      "Input files containing natural edges of different members"
  )->required()->check(CLI::ExistingFile);
}

void DirectOccurrencesCommand::execute() const {
  const auto occurrences = countOccurrences(
      _members.filenames,
      std::identity{});

  writeOccurrences(
      _output_file.filename,
      std::move(occurrences));
}

void DirectOccurrencesCommand::registerOptions(CLI::App& cmd) {
  _members.registerOptions(cmd);

  _output_file.registerOptions(
      cmd,
      "Output file containing edge occurrence counts"
  );
}

void PathAwareOccurrencesCommand::execute() const {
  const auto representative = resolveRepresentativeFunction(_representative);

  const natural_cuts::PathMapping mapping(
      io::readPaths(_paths_filename),
      representative);

  const auto occurrences = countOccurrences(
      _members.filenames,
      mapping);

  writeOccurrences(
      _output_file.filename,
      std::move(occurrences));
}

void PathAwareOccurrencesCommand::registerOptions(CLI::App& cmd) {
  _members.registerOptions(cmd);

  _output_file.registerOptions(
      cmd,
      "Output file containing edge occurrence counts"
  );

  cmd.add_option(
      "-p,--paths",
      _paths_filename,
      "Input file containing degree-two paths"
  )->required()->check(CLI::ExistingFile);

  cmd.add_option(
      "-r,--representative",
      _representative,
      "Representative function for mapping edges of degree-two paths to a common representative (middle or minimum)"
  )->capture_default_str();
}

}