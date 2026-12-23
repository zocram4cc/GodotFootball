// PES's video container: which bytes belong to the picture and which to its transparency.
#include <gtest/gtest.h>

#include "pes/usm.hpp"

namespace {

void Chunk(std::vector<uint8_t>& file, const char* name, uint8_t kind, std::vector<uint8_t> data, uint8_t padding) {
  constexpr uint8_t kFields = 0x18;
  const uint32_t size = uint32_t(kFields + data.size() + padding);
  file.insert(file.end(), name, name + 4);
  for (int shift : {24, 16, 8, 0}) file.push_back(uint8_t(size >> shift));
  std::vector<uint8_t> fields(kFields);
  fields[1] = kFields;
  fields[3] = padding;
  fields[7] = kind;
  file.insert(file.end(), fields.begin(), fields.end());
  file.insert(file.end(), data.begin(), data.end());
  file.insert(file.end(), padding, 0xEE);
}

TEST(PesUsm, SplitsPictureAndAlphaWithoutHeadersAndPadding) {
  std::vector<uint8_t> file;
  std::string error;
  Chunk(file, "CRID", 1, {9}, 3);
  Chunk(file, "@SFV", 1, {8}, 0);
  Chunk(file, "@SFV", 0, {1, 2}, 2);
  Chunk(file, "@ALP", 0, {5}, 1);
  Chunk(file, "@SFV", 0, {3}, 0);
  const auto film = pes::ParseUsm(file, &error);
  ASSERT_TRUE(film) << error;
  EXPECT_EQ(film->picture, (std::vector<uint8_t>{1, 2, 3}));
  EXPECT_EQ(film->alpha, (std::vector<uint8_t>{5}));
  file.pop_back();
  EXPECT_FALSE(pes::ParseUsm(file, &error));
}

}  // namespace
