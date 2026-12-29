#include "tools/natural_cuts/edge_selection.h"

#include "mt-kahypar/io/metadata_io.h"

namespace mt_kahypar::tools {

namespace {

ds::EdgeMetadataList selectByRange(
    const ds::EdgeMetadataList& occurrences,
    const OccurrenceRange& range) {

  if (occurrences.type != EdgeMetadataType::edge_occurrence) {
    throw InvalidInputException("Expected edge occurrence metadata.");
  }

  ds::EdgeMetadataList selected;
  selected.type = EdgeMetadataType::natural_edge;

  for (const auto& entry : occurrences.entries) {
    if (!range.contains(entry.value.occurrence_count)) continue;

    selected.entries.push_back({
        .u = entry.u,
        .v = entry.v,
        .value = {.is_natural_edge = true}
    });
  }

  return selected;
}

}

void EdgeSelectionCommand::registerOptions(CLI::App& cmd) {
  cmd.add_option(
      "--occurrences",
      _occurrences_filename,
      "Input file containing one pair of 1-based vertex IDs and an occurrence count per natural edge"
  )->required()->check(CLI::ExistingFile);

  cmd.add_option(
      "--min-occurrences",
      _range.minimum,
      "Minimum number of detections required for selection"
  )->capture_default_str()->check(CLI::PositiveNumber);

  cmd.add_option(
      "--max-occurrences",
      _range.maximum,
      "Maximum number of detections allowed for selection"
  )->default_str("unbounded")->check(CLI::PositiveNumber);

  _output_file.registerOptions(cmd,
      "Output file containing one pair of 1-based vertex IDs per natural edge"
  );
}

void EdgeSelectionCommand::execute() const {
  if (_range.minimum > _range.maximum) {
    throw InvalidInputException("Minimum occurrences exceed maximum occurrences.");
  }

  const auto occurrences = io::readEdgeMetadata(
      _occurrences_filename,
      EdgeMetadataType::edge_occurrence);

  const auto selected = selectByRange(occurrences, _range);

  io::writeEdgeMetadata(_output_file.filename, selected);
}

}