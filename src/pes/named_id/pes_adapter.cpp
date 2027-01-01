// The id behind a name built from a record (0x140A6A200), with PES's own string objects. See README.md.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(1403CF8B0) X(14044E0C0) X(14041B930) X(140A62E90) X(141B55850)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::named_id::kNumbers;
using pes::shape::AddressOf;
using pes::shape::kTeamSize;

enum { RAX = 0, RCX = 1, RSP = 4 };

constexpr uint64_t kFrameBytes = 0x88, kRecordIndex = 0x10, kRecordCount = 0x14, kRecordOther = 0x108, kRecordMode = 0x164;
// In PES's program: the format, its two arguments, and the string object's two method tables.
constexpr uint64_t kFormat = 0x142596830, kFirstWord = 0x142596828, kSecondWord = 0x14259682C;
constexpr uint64_t kStringTable = 0x1425968E8, kStringTableAtEnd = 0x1425968A8;

// PES's string object as it stands on the stack here.
struct Text {
  uint64_t table = kStringTable;
  uint64_t owns = 0;  // its first byte
  uint64_t held = 0, chars = 0, rest = 0;
};

uint8_t IdOf(PesState& s, uint64_t record) {
  const int32_t count = At<int32_t>(record + kRecordCount);
  const int32_t mode = At<int32_t>(record + kRecordMode);
  const bool second = mode == 0 ? count != 0 : (mode != 1 || count != mode);
  const uint32_t index = At<uint32_t>(record + kRecordIndex);
  uint32_t value;
  if (count >= kNumbers.own_counts || index >= uint32_t(kTeamSize)) value = At<uint32_t>(record + kRecordOther);
  else value = At<uint32_t>(record + 4 * (int64_t(count + kNumbers.row_offset) * kTeamSize + index));

  alignas(16) char name[32] = {};
  Text text;
  CallFromPesFrame(s, pes_fn_1403CF8B0, AddressOf(name), kNumbers.name_bytes, kFormat, second ? kSecondWord : kFirstWord);
  const uint64_t kind = CallFromPesFrame<uint64_t>(s, pes_fn_14044E0C0, AddressOf(text));
  CallFromPesFrame(s, pes_fn_14041B930, AddressOf(text), AddressOf(name), kind);
  At<uint8_t>(AddressOf(text.owns)) = 1;

  if (text.chars == 0) text.chars = At<uint64_t>(text.held + 0x10) + 8;
  uint8_t id = uint8_t(kNumbers.none);
  if (text.chars != 0) {
    id = uint8_t(CallFromPesFrame<uint32_t>(s, pes_fn_140A62E90, text.chars, value));
    text.chars = 0;
  }
  text.table = kStringTableAtEnd;
  const auto release = [&] {
    CallFromPesFrame(s, pes_fn_141B55850, AddressOf(text.held), text.held, uint8_t(At<uint32_t>(text.held + 0x18) != 0));
  };
  if (At<uint8_t>(AddressOf(text.owns)) != 0 && text.held != 0) {
    release();
    text.held = 0;
  }
  At<uint8_t>(AddressOf(text.owns)) = 0;
  if (text.held != 0) release();
  return id;
}

// (the record) -> the id, or 255
void IdBehindTheName(PesState& s) {
  const uint64_t record = s.gpr[RCX];
  s.gpr[RSP] -= kFrameBytes;
  const uint8_t id = IdOf(s, record);
  s.gpr[RSP] += kFrameBytes;
  s.gpr[RAX] = id;
}

}  // namespace

PES_REPLACE_ANSWERS(140A6A200, IdBehindTheName, 1)
