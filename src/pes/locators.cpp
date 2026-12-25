#include "pes/locators.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace pes {
namespace {

constexpr char kMagic[8] = "MODEL";
constexpr size_t kHeader = 16;              // the header's offsets count from here
constexpr size_t kGroupSection = 0x4C;      // the offset of the section with the groups of locators
constexpr size_t kSectionHead = 8;          // before the group table's own origin
constexpr size_t kGroupCount = 4, kGroupTable = 8;                       // from that origin
constexpr size_t kGroupSize = 16, kMatrices = 4, kRecords = 8, kCount = 12;  // a group; its offsets count from the origin too
constexpr size_t kMatrixSize = 48;          // 3 rows of 4 floats, the translation last
constexpr size_t kPicture = 16;             // in a locator's record

}  // namespace

std::optional<std::vector<LampLocator>> ParseLampLocators(std::span<const uint8_t> file, std::string* error) {
  if (std::all_of(file.begin(), file.end(), [](uint8_t b) { return b == 0; })) return std::vector<LampLocator>{};
  bool whole = file.size() >= sizeof kMagic && !std::memcmp(file.data(), kMagic, sizeof kMagic);
  const auto read = [&](size_t at, auto& value) {
    if (at > file.size() || file.size() - at < sizeof value) return void(whole = false);
    std::memcpy(&value, file.data() + at, sizeof value);
  };
  const auto word = [&](size_t at) {
    uint32_t value = 0;
    read(at, value);
    return size_t(value);
  };
  std::vector<LampLocator> lamps;
  const size_t origin = kHeader + word(kGroupSection) + kSectionHead;
  const size_t groups = word(origin + kGroupCount), table = origin + word(origin + kGroupTable);
  for (size_t g = 0; whole && g < groups; ++g) {
    const size_t group = table + g * kGroupSize;
    const size_t matrices = origin + word(group + kMatrices), records = origin + word(group + kRecords), count = word(group + kCount);
    for (size_t i = 0; whole && i < count; ++i) {
      std::array<float, 12> m = {};
      read(matrices + i * kMatrixSize, m);
      LampLocator lamp;
      lamp.position = {m[3], m[7], m[11]};
      lamp.scale = std::hypot(m[0], m[4], m[8]);
      if (const float length = std::hypot(m[2], m[6], m[10]); length > 0) lamp.axis = {m[2] / length, m[6] / length, m[10] / length};
      lamp.picture = uint32_t(word(records + word(records + i * sizeof(uint32_t)) + kPicture));
      lamps.push_back(lamp);
    }
  }
  if (whole) return lamps;
  if (error) *error = "not a whole locator model";
  return std::nullopt;
}

}  // namespace pes
