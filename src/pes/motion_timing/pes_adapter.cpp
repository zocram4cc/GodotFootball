// 0x1406BA5E0(record, motion, unknown, flag, motions): fills the 0x20 bytes kept about one motion with PES's answers about it (asked by 0x1406BA6C0).
// What each answer means is OPEN; no rule of its own.
#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(1406AF620) X(1406AF8E0) X(1406B1F00) X(1406B1D00) X(1406B1C70)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

void Fill(PesState& s, uint64_t record, int16_t motion, uint32_t unknown, uint8_t flag, uint64_t motions) {
  const int32_t id = motion;
  At<int16_t>(record) = motion;
  At<uint32_t>(record + 0x04) = unknown;
  At<uint32_t>(record + 0x08) = CallFromPesFrame<uint32_t>(s, pes_fn_1406AF620, motions, id, 1.0f);
  At<uint32_t>(record + 0x0C) = CallFromPesFrame<uint32_t>(s, pes_fn_1406AF8E0, motions, id, 1.0f, 0);
  At<uint32_t>(record + 0x10) = CallFromPesFrame<uint32_t>(s, pes_fn_1406B1F00, motions, id, 1.0f, 0);
  At<uint32_t>(record + 0x14) = CallFromPesFrame<uint32_t>(s, pes_fn_1406B1D00, motions, id, 1.0f, 0);
  At<int32_t>(record + 0x18) = int32_t(CallFromPesFrame<float>(s, pes_fn_1406B1C70, motions, id, flag, 0));
  At<int32_t>(record + 0x1C) = int32_t(CallFromPesFrame<float>(s, pes_fn_1406B1C70, motions, id, 0, 0));
}

void FillsTheRecord(PesState& s) {
  const uint64_t record = s.gpr[RCX], motions = At<uint64_t>(s.gpr[RSP] + 0x28);
  const int16_t motion = int16_t(s.gpr[RDX]);
  const uint32_t unknown = uint32_t(s.gpr[R8]);
  const uint8_t flag = uint8_t(s.gpr[R9]);
  s.gpr[RSP] -= 0x38;  // PES's stack at its calls
  Fill(s, record, motion, unknown, flag, motions);
  s.gpr[RSP] += 0x38;
}

}  // namespace

PES_REPLACE(1406BA5E0, FillsTheRecord, {s.gpr[RCX], 0x20})
