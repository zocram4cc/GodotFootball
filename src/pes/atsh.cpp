// The .atsh tables of a light rig: the sky's radiance and the sun's light over the day, clear and cloudy (report Part B §9).
#include "pes/lighting.hpp"

#include <cstdio>
#include <cstring>

namespace pes {
namespace {

// The file's layout (lighting.hpp, AtshTable).
constexpr size_t kParamsAt = 0x70, kParamsEnd = 0xb0, kTimesAt = 0xb0, kEntriesAt = 0x150;
constexpr uint32_t kTimes = 40, kWeathers = 2, kEntryBytes = 60;  // of a time: nine coefficients and the light, three half floats each
constexpr uint32_t kUintParam = 0x1c;
constexpr uint64_t kNumDivHash = 0x0a4a00100000ull, kNumWeathersHash = 0x0a9b00000000ull, kLow48 = 0xffffffffffffull;

// The .atsh fp16 is non-IEEE (report Part B §9): exponent 31 is a normal
// exponent (no Inf/NaN), so 0x7FFF is 131008.
float AtshHalf(uint16_t h) {
  const uint32_t s = (h >> 15) & 1, e = (h >> 10) & 31, f = h & 1023;
  if (e == 0) return (s ? -1.0f : 1.0f) * f * 5.960464477539063e-08f;  // 2^-24
  uint32_t b = (s << 31) | ((e + 112) << 23) | (f << 13);
  float out;
  std::memcpy(&out, &b, sizeof out);
  return out;
}
uint32_t Load32(const uint8_t* p) {
  uint32_t v;
  std::memcpy(&v, p, sizeof v);
  return v;
}
uint16_t Load16(const uint8_t* p) {
  uint16_t v;
  std::memcpy(&v, p, sizeof v);
  return v;
}
}  // namespace

std::optional<AtshTable> ParseAtsh(std::span<const uint8_t> blob, std::string* error) {
  auto fail = [&](const std::string& m) {
    if (error) *error = m;
    return std::optional<AtshTable>();
  };
  if (blob.size() < kEntriesAt) return fail("atsh too small");
  if (Load32(blob.data()) != 1 || Load32(blob.data() + 8) != blob.size())
    return fail("atsh header mismatch");
  // Params at 0x70: {u64 name hash, u32 type 0x1c, u32 value} records (the
  // type name "AtmosphereSHCoefficients" sits at 0x50). numDiv and
  // numWeathers are found by their low-48-bit hashes.
  const uint8_t* params = blob.data() + kParamsAt;
  uint32_t numDiv = 0, numWeathers = 0;
  for (; params + 16 <= blob.data() + kParamsEnd; params += 16) {
    if (Load32(params + 8) != kUintParam) continue;
    // Fox hashes are the low 48 bits of StrCode64 (fox2 format doc §6).
    const uint64_t h =
        (uint64_t(Load32(params)) | (uint64_t(Load32(params + 4)) << 32)) & kLow48;
    if (h == kNumDivHash)
      numDiv = Load32(params + 12);
    else if (h == kNumWeathersHash)
      numWeathers = Load32(params + 12);
  }
  if (numDiv != kTimes || numWeathers != kWeathers) return fail("atsh dims not 40x2");
  if (blob.size() != kEntriesAt + kWeathers * kTimes * kEntryBytes) return fail("atsh size mismatch");
  AtshTable t;
  for (uint32_t k = 0; k < kTimes; ++k) t.times[k] = Load32(blob.data() + kTimesAt + 4 * k);
  const uint8_t* p = blob.data() + kEntriesAt;
  for (uint32_t w = 0; w < kWeathers; ++w)
    for (uint32_t k = 0; k < kTimes; ++k) {
      for (int c = 0; c < 9; ++c) {
        t.sh[w][k][c] = {0, 0, 0};
        for (int ch = 0; ch < 3; ++ch) {
          (&t.sh[w][k][c].x)[ch] = AtshHalf(Load16(p));
          p += 2;
        }
      }
      t.light[w][k] = {AtshHalf(Load16(p)), AtshHalf(Load16(p + 2)), AtshHalf(Load16(p + 4))};
      p += 6;
    }
  return t;
}

std::optional<AtshTable> LoadAtsh(const PesVfs& vfs, int stadiumId, bool rain, std::string* error) {
  // The packed rig: same folder, .fpk instead of .fpkd (report Part B §9).
  std::string path = LightRigPath(stadiumId, rain);
  path.resize(path.size() - 1);  // ".fpkd" -> ".fpk"
  auto blob = vfs.Read(path, error);
  if (!blob) return std::nullopt;
  char member[16];
  std::snprintf(member, sizeof member, "_a%c.atsh", rain ? 'r' : 'f');
  auto atshBlob = FpkMember(*blob, member, error);
  if (!atshBlob) {
    if (error) *error = path + ": " + *error;
    return std::nullopt;
  }
  auto atsh = ParseAtsh(*atshBlob, error);
  if (!atsh && error) *error = path + ": " + *error;
  return atsh;
}

}  // namespace pes
