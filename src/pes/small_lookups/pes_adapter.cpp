// Five short functions of PES: four look something up, one makes an object ready on first use.
#include <bit>
#include <cstdint>
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

void pes_fn_141B55730(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kEmptyString = 0x142543E35;
constexpr uint64_t kAnalysisManAngles = 0x247D4, kAnalysisNearest = 0x22E4C, kNearestBytes = 200;
constexpr uint64_t kRecordBytes = 116, kRecordKey = 0x20;
constexpr uint32_t kRecords = 24;

template <typename T>
uint64_t AddressOf(T& object) {
  return reinterpret_cast<uint64_t>(&object);
}

// 0x1404339F0: (object, first string, second string). Once, 0x141B55730 is handed both with their lengths and four of PES's functions.
void MakeReady(PesState& s) {
  constexpr uint64_t kBelow = 0x68;  // one register and 96 bytes
  const uint64_t object = s.gpr[RCX], second = s.gpr[RDX], first = s.gpr[R8];
  if (At<uint8_t>(object + 8) != 0) return;
  struct Text {
    uint64_t at, length;
  };
  Text a{first ? first : kEmptyString, first ? std::strlen(&At<const char>(first)) : 0};
  Text b{second ? second : kEmptyString, second ? std::strlen(&At<const char>(second)) : 0};
  s.gpr[RSP] -= kBelow;
  CallFromPesFrame(s, pes_fn_141B55730, AddressOf(b), AddressOf(a), object + 0x10, uint64_t{0x140421F40}, 3, uint64_t{0x14042F2D0},
                   uint64_t{0x14048B6A0}, uint64_t{0x141F53C60});
  s.gpr[RSP] += kBelow;
  At<uint8_t>(object + 8) = 1;
}

// 0x140439F50: (analysis, man) -> his angle of the analysis turned about, degrees.
void TurnedAbout(PesState& s) {
  float angle = At<float>(s.gpr[RCX] + uint64_t(int64_t(int32_t(s.gpr[RDX]))) * 4 + kAnalysisManAngles) + 180.0f;
  if (0.0f <= angle) {
    if (!(angle < 360.0f)) angle += -360.0f;
  } else {
    angle += 360.0f;
  }
  s.xmm[0][0] = std::bit_cast<uint32_t>(angle);
  s.xmm[0][1] = 0;
}

// 0x14043B870: (table, man) -> the man's record among 24, else 24.
void RecordOfMan(PesState& s) {
  const uint64_t table = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  uint32_t found = kRecords;
  if (man <= 21)
    for (uint32_t k = 0; k < kRecords; ++k)
      if (At<uint32_t>(table + k * kRecordBytes + kRecordKey) == man) {
        found = k;
        break;
      }
  s.gpr[RAX] = found;
}

// 0x14043C410: (man) -> his side.
void SideOfMan(PesState& s) {
  const int32_t man = int32_t(s.gpr[RCX]);
  s.gpr[RAX] = man >= 11 && man < 22;
}

// 0x140507740: (analysis, man) -> both teams by their distance to him; from 22 on, the first list.
void NearestListOfMan(PesState& s) {
  const uint64_t analysis = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  s.gpr[RAX] = analysis + kAnalysisNearest + (man >= 22 ? 0 : uint64_t(int64_t(man)) * kNearestBytes);
}

}  // namespace

PES_REPLACE(1404339F0, MakeReady, {s.gpr[RCX] + 8, 1})
PES_REPLACE_ANSWERS_A_FLOAT(140439F50, TurnedAbout)
PES_REPLACE_ANSWERS(14043B870, RecordOfMan, 4)
PES_REPLACE_ANSWERS(14043C410, SideOfMan, 4)
PES_REPLACE_ANSWERS(140507740, NearestListOfMan, 8)
