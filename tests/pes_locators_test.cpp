#include <gtest/gtest.h>

#include <cstring>

#include "pes/locators.hpp"

namespace {

// Two groups: one lamp, then two, laid out as in the stadiums' files.
std::vector<uint8_t> Model() {
  constexpr size_t kOrigin = 0x60, kTable = 0x10, kMatrices[] = {0x30, 0x60}, kRecords[] = {0xC0, 0xE0};
  constexpr uint32_t kLamps[] = {1, 2}, kRecordSize = 28;
  std::vector<uint8_t> file(0x200);
  const auto put = [&](size_t at, auto value) { std::memcpy(file.data() + at, &value, sizeof value); };
  std::memcpy(file.data(), "MODEL", 5);
  put(0x4C, uint32_t(kOrigin - 16 - 8));
  put(kOrigin + 4, uint32_t(2)), put(kOrigin + 8, uint32_t(kTable));
  uint32_t n = 0;
  for (size_t g = 0; g < 2; ++g) {
    const size_t group = kOrigin + kTable + g * 16;
    put(group + 4, uint32_t(kMatrices[g])), put(group + 8, uint32_t(kRecords[g])), put(group + 12, kLamps[g]);
    for (uint32_t i = 0; i < kLamps[g]; ++i, ++n) {
      const float rows[12] = {0, 0, 3, 10.0f + n, 2, 0, 0, 20, 0, 1, n == 2 ? 0.0f : 4.0f, 30};
      const size_t matrix = kOrigin + kMatrices[g] + i * sizeof rows;
      std::memcpy(file.data() + matrix, rows, sizeof rows);
      if (n == 2) put(matrix + 8, 0.0f);  // no third axis
      const uint32_t record = kLamps[g] * 4 + i * kRecordSize;
      put(kOrigin + kRecords[g] + i * 4, record), put(kOrigin + kRecords[g] + record + 16, n + 1);
    }
  }
  return file;
}

TEST(LampLocators, EveryGroupsLampsWithPlaceAxisScaleAndPicture) {
  std::string error;
  const auto lamps = pes::ParseLampLocators(Model(), &error);
  ASSERT_TRUE(lamps) << error;
  ASSERT_EQ(lamps->size(), 3u);
  EXPECT_EQ((*lamps)[1].position, (std::array<float, 3>{11, 20, 30}));
  EXPECT_FLOAT_EQ((*lamps)[1].scale, 2);
  EXPECT_FLOAT_EQ((*lamps)[1].axis[0], 0.6f);
  EXPECT_FLOAT_EQ((*lamps)[1].axis[2], 0.8f);
  EXPECT_EQ((*lamps)[1].picture, 2u);
}

TEST(LampLocators, AZeroAxisStaysZero) {
  const auto lamps = pes::ParseLampLocators(Model(), nullptr);
  ASSERT_TRUE(lamps);
  EXPECT_EQ((*lamps)[2].axis, (std::array<float, 3>{0, 0, 0}));
}

TEST(LampLocators, AWallWithoutLampsIsNoError) {
  const auto lamps = pes::ParseLampLocators(std::vector<uint8_t>(32), nullptr);
  ASSERT_TRUE(lamps);
  EXPECT_TRUE(lamps->empty());
}

TEST(LampLocators, ACutFileIsAnError) {
  auto file = Model();
  file.resize(0x130);
  std::string error;
  EXPECT_FALSE(pes::ParseLampLocators(file, &error));
  EXPECT_FALSE(error.empty());
}

}  // namespace
