#pragma once

#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <string>

#include "gmock/gmock.h"

namespace mt_kahypar::io {

class TemporaryFileFixture : public ::testing::Test {
 protected:
  void SetUp() override {
    const auto dir = std::filesystem::temp_directory_path() /
        ("mtkahypar-io-" + std::to_string(std::random_device{}()));
    ASSERT_TRUE(std::filesystem::create_directory(dir));
    directory = dir;
    filename = (directory / "data.txt").string();
  }

  void TearDown() override {
    if (!directory.empty()) {
      std::filesystem::remove_all(directory);
    }
  }

  void writeText(const std::string& text) const {
    std::ofstream out(filename);
    out << text;
    out.close();
    ASSERT_TRUE(out);
  }

  std::string readText() const {
    std::ifstream in(filename);
    EXPECT_TRUE(in.is_open());
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
  }

  std::string filename;

 private:
  std::filesystem::path directory;
};

}  // namespace mt_kahypar::io
