#pragma once

#include <charconv>
#include <istream>
#include <string>

namespace mt_kahypar::io {

template<typename Number>
bool readNumber(std::istream& stream, Number& number) {
  std::string token;
  if (!(stream >> token)) {
    return false;
  }

  Number value;
  const auto* end = token.data() + token.size();
  const auto [ptr, ec] = std::from_chars(token.data(), end, value);

  if (ec != std::errc{} || ptr != end) {
    return false;
  }

  number = value;
  return true;
}

}