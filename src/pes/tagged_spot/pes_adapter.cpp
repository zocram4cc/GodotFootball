// Between PES's match and record.hpp.
#include <bit>

#include "../marking/marking.hpp"
#include "../pes_replace.hpp"
#include "record.hpp"

#define PES_FUNCTIONS(X) X(14063C660) X(140698320) X(140699610) X(140698D10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::tagged_spot;
using pes::At;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kNoSpot = 0x1425CF058;

void EmptyRecord(PesState& s) {
  Empty(At<Record>(s.gpr[RCX]), Numbers{});
  s.gpr[RAX] = 0;
}
void SpotOfRecord(PesState& s) { s.gpr[RAX] = SpotOf(At<const Record>(s.gpr[RCX]), s.gpr[RCX], kNoSpot, Numbers{}); }

float Argument(PesState& s, int xmm) { return std::bit_cast<float>(uint32_t(s.xmm[xmm][0])); }

// (record, spot, first, second, -, fourth, third)
void Full(PesState& s) {
  constexpr uint64_t kBelow = 0x48;  // one register and 0x40 bytes
  const uint64_t at = s.gpr[RCX], spot = s.gpr[RDX];
  const float first = Argument(s, 2), second = Argument(s, 3);
  const float fourth = std::bit_cast<float>(uint32_t(s.rd(s.gpr[RSP] + 0x30, 4)));
  const float third = std::bit_cast<float>(uint32_t(s.rd(s.gpr[RSP] + 0x38, 4)));
  Record& record = At<Record>(at);
  record.kind = Numbers{}.kind_full;
  s.gpr[RSP] -= kBelow;
  pes::CallFromPesFrame(s, pes_fn_14063C660, at + 4, spot);
  s.gpr[RSP] += kBelow;
  SetFull(record, first, second, third, fourth);
}
// (record, spot, first, second)
void Paced(PesState& s) {
  constexpr uint64_t kBelow = 0x48;
  const uint64_t at = s.gpr[RCX], spot = s.gpr[RDX];
  const float first = Argument(s, 2), second = Argument(s, 3);
  Record& record = At<Record>(at);
  record.kind = Numbers{}.kind_paced;
  s.gpr[RSP] -= kBelow;
  pes::CallFromPesFrame(s, pes_fn_14063C660, at + 4, spot);
  s.gpr[RSP] += kBelow;
  SetPaced(record, first, second);
}
// (object, a, b, c, d, byte) -> object
void Make(PesState& s) {
  constexpr uint64_t kBelow = 0x48;  // three registers and 0x30 bytes
  const uint64_t object = s.gpr[RCX], a = s.gpr[RDX], b = s.gpr[R8], c = s.gpr[R9];
  const uint64_t d = s.rd(s.gpr[RSP] + 0x28, 8);
  const uint8_t byte = uint8_t(s.rd(s.gpr[RSP] + 0x30, 1));
  s.gpr[RSP] -= kBelow;
  for (int i = 0; i < Numbers{}.records; ++i) pes::CallFromPesFrame(s, pes_fn_140698320, object + sizeof(Record) * i);
  pes::CallFromPesFrame(s, pes_fn_140699610, object);
  pes::CallFromPesFrame(s, pes_fn_140698D10, object, a, b, c, d, byte);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = object;
}

}  // namespace

PES_REPLACE(140698910, EmptyRecord, {s.gpr[RCX], sizeof(Record)})
PES_REPLACE_ANSWERS(140698930, SpotOfRecord, 8)
PES_REPLACE(140698B80, Full, {s.gpr[RCX], sizeof(Record)})
PES_REPLACE(140698BE0, Paced, {s.gpr[RCX], sizeof(Record)})
PES_REPLACE_ANSWERS(140698C30, Make, 8, {s.gpr[RCX], 13 * sizeof(Record)})
