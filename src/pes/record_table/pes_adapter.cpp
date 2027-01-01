// PES's 0x1406AFBC0, 0x1406AFF30, 0x1406B0540, 0x1406B05E0, 0x1406B0840, 0x1406B12F0, 0x1406B1340, 0x1406B1360.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../vectors.hpp"
#include "table.hpp"

#define PES_FUNCTIONS(X) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;
using namespace pes::record_table;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kBase = 0x00, kSpare = 0x08;  // of the table: its records, and the record of any number past them
constexpr uint64_t kWidthTable = 0x1425DC5A0;    // PES's own: a number for each of 8 to 23
// What a record's list has when it has no such entry.
constexpr uint64_t kNoFlag = 0x1436F23F0, kNoPoints = 0x1436F2460, kNoOtherPoints = 0x1436F24D0, kNoWidth = 0x1436F24F0;

uint64_t Record(uint64_t table, uint32_t number) {
  return number < kRecords ? At<uint64_t>(table + kBase) + uint64_t(number) * kRecordBytes : At<uint64_t>(table + kSpare);
}
// Entry k of the list counted at +count with its pointers at +list.
uint64_t EntryOf(uint64_t record, uint32_t k, uint64_t count, uint64_t list, uint64_t none) {
  if (k >= At<uint8_t>(record + count)) return none;
  const uint64_t entry = At<uint64_t>(record + list + 8 * uint64_t(k));
  return entry ? entry : none;
}

void ByteOfRecord(PesState& s) {  // (table, number, which byte)
  s.gpr[RAX] = At<uint8_t>(Record(s.gpr[RCX], uint32_t(s.gpr[RDX])) + int64_t(int32_t(s.gpr[R8])));
}

void FramesFor(PesState& s) {  // (n, speed, frames a second or 0)
  const int32_t n = int32_t(s.gpr[RCX]);
  float speed = s.x_f32(1), fps = s.x_f32(2);
  if (0.0f >= speed) speed = kWholeSpeed;
  if (0.0f >= fps) {
    s.gpr[RSP] -= 0x38;
    fps = CallFromPesFrame<float>(s, pes_fn_141E532D0);
    s.gpr[RSP] += 0x38;
  }
  s.gpr[RAX] = Frames(n, speed, fps);
}

void ThreeOfEntry(PesState& s) {  // (table, out, number, entry, which list)
  const uint64_t table = s.gpr[RCX], out = s.gpr[RDX];
  const uint32_t number = uint32_t(s.gpr[R8]);
  uint32_t k = uint32_t(s.gpr[R9]);
  if (At<uint8_t>(s.gpr[RSP] + 0x28) != 0)
    k = At<uint32_t>(EntryOf(Record(table, number), k, 2, 0x48, kNoOtherPoints)) >> 15 & 1;  // the entry names one of the first list
  const uint64_t entry = EntryOf(Record(table, number), k, 1, 0x20, kNoPoints);
  At<uint32_t>(out) = At<uint32_t>(entry + 0x58);
  At<uint32_t>(out + 4) = At<uint32_t>(entry + 0x5C);
  At<uint32_t>(out + 8) = At<uint32_t>(entry + 0x54);
  s.gpr[RAX] = out;
}

void GroundOfEntry(PesState& s) {  // (table, out, number, entry, which list): the entry's x and z, at no height
  const uint64_t table = s.gpr[RCX], out = s.gpr[RDX];
  const uint32_t number = uint32_t(s.gpr[R8]), k = uint32_t(s.gpr[R9]);
  At<uint64_t>(out) = 0;
  At<uint32_t>(out + 8) = 0;
  const uint64_t record = Record(table, number);
  const bool other = At<uint8_t>(s.gpr[RSP] + 0x28) != 0;
  const uint64_t entry = other ? EntryOf(record, k, 2, 0x48, kNoOtherPoints) : EntryOf(record, k, 1, 0x20, kNoPoints);
  At<uint32_t>(out) = At<uint32_t>(entry + (other ? 0x08 : 0x30));
  At<uint32_t>(out + 8) = At<uint32_t>(entry + (other ? 0x10 : 0x38));
  At<uint32_t>(out + 4) = 0;
  s.gpr[RAX] = out;
}

void WidthOfEntry(PesState& s) {  // (table, number, whether to look it up, entry)
  const uint64_t record = Record(s.gpr[RCX], uint32_t(s.gpr[RDX]));
  const uint64_t entry = EntryOf(record, uint32_t(s.gpr[R9]), 3, 0x78, kNoWidth);
  const uint8_t which = uint8_t((At<uint32_t>(entry) >> 27 & 15) + 8);
  s.gpr[RAX] = uint8_t(s.gpr[R8]) != 0 ? At<uint32_t>(kWidthTable + 4 * uint64_t(which)) : uint32_t(which);
}

void FlagOfEntry(PesState& s) {  // (table, number, entry)
  const uint64_t record = Record(s.gpr[RCX], uint32_t(s.gpr[RDX]));
  s.gpr[RAX] = At<uint32_t>(EntryOf(record, uint32_t(s.gpr[R8]), 8, 0x100, kNoFlag)) >> 14 & 1;
}

void Clear(PesState& s) {  // an empty list of three pointers
  const uint64_t at = s.gpr[RCX];
  for (int k = 0; k < 3; ++k) At<uint64_t>(at + 8 * k) = 0;
  s.gpr[RAX] = at;
}

// PES builds an empty list here, asks its length, and with none gives the record's own byte +0xB.
void ByteB(PesState& s) { s.gpr[RAX] = At<uint8_t>(Record(s.gpr[RCX], uint32_t(s.gpr[RDX])) + 0x0B); }

}  // namespace

PES_REPLACE_ANSWERS(1406AFBC0, ByteOfRecord, 1)
PES_REPLACE_ANSWERS(1406AFF30, FramesFor, 4)
PES_REPLACE_ANSWERS(1406B0540, ThreeOfEntry, 8, {s.gpr[2], 12})
PES_REPLACE_ANSWERS(1406B05E0, GroundOfEntry, 8, {s.gpr[2], 12})
PES_REPLACE_ANSWERS(1406B0840, WidthOfEntry, 4)
PES_REPLACE_ANSWERS(1406B12F0, FlagOfEntry, 1)
PES_REPLACE_ANSWERS(1406B1340, Clear, 8, {s.gpr[1], 24})
PES_REPLACE_ANSWERS(1406B1360, ByteB, 1)
