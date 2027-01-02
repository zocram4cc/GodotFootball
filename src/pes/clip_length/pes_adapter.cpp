// 0x1406B1D00: (table, id, speed, part) -> how many frames that part of the entry lasts at that speed. The entry's part holds its length in the
// low ten bits of its word at +4, in units of a thirtieth of a second.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_convert.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R9 = 9 };
constexpr uint64_t kBelow = 0x38;  // one register and 0x30 bytes
constexpr uint32_t kEntries = 4389, kLengthBits = 1023;
constexpr uint64_t kEntryBytes = 912, kPartCount = 0x6, kParts = 0xC8, kPartWord = 0x4, kNoPart = 0x1436F23E8;
constexpr float kRate = 60.0f, kHalf = 0.5f;

void Frames(PesState& s) {
  const uint64_t table = s.gpr[RCX];
  const uint32_t id = uint32_t(s.gpr[RDX]), part = uint32_t(s.gpr[R9]);
  float speed = s.x_f32(2);
  const uint64_t entry = id < kEntries ? At<uint64_t>(table) + id * kEntryBytes : At<uint64_t>(table + 8);
  uint64_t of = kNoPart;
  if (part < At<uint8_t>(entry + kPartCount)) {
    of = At<uint64_t>(entry + kParts + uint64_t(part) * 8);
    if (of == 0) of = kNoPart;
  }
  const uint16_t length = uint16_t((At<uint16_t>(of + kPartWord) & kLengthBits) + 1);
  s.gpr[RSP] -= kBelow;
  float rate = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  if (0.0f >= speed) speed = 1.0f;
  if (0.0f >= rate) rate = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  s.gpr[RSP] += kBelow;
  const float frames = (float(length) + float(length)) / speed * (rate / kRate) + kHalf;
  s.gpr[RAX] = uint32_t(pes::Cvtt32(frames));
}

}  // namespace

PES_REPLACE_ANSWERS(1406B1D00, Frames, 4)
