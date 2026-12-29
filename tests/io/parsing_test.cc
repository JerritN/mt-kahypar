#include <cstdint>
#include <limits>
#include <sstream>

#include "gmock/gmock.h"

#include "mt-kahypar/io/parsing.h"

namespace mt_kahypar::io {
namespace {

TEST(NumberParsing, ReadsDecimalTokensThroughTheUnsignedLimit) {
  std::istringstream input("  010 0 4294967295");
  uint32_t value = 0;
  ASSERT_TRUE(readNumber(input, value));
  EXPECT_EQ(10u, value);
  ASSERT_TRUE(readNumber(input, value));
  EXPECT_EQ(0u, value);
  ASSERT_TRUE(readNumber(input, value));
  EXPECT_EQ(std::numeric_limits<uint32_t>::max(), value);
}

TEST(NumberParsing, RejectsInvalidUnsignedTokensWithoutChangingTheResult) {
  for (const char* token : {"", " ", "-1", "3x", "2.5", "4294967296"}) {
    SCOPED_TRACE(token);
    std::istringstream input(token);
    uint32_t value = 42;
    EXPECT_FALSE(readNumber(input, value));
    EXPECT_EQ(42u, value);
  }
}

}  // namespace
}  // namespace mt_kahypar::io
