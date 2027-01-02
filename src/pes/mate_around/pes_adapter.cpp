// 0x140632850: whether one of his side stands in one of two arcs from a man: towards the middle of the pitch, or towards where the
// team plays. Only for a man wide (order 5 of 0x140A62180 at 1) or inside (else), while the man of 0x140A62960 is not in line 2.
#include <cmath>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A62180) X(140A62960) X(140A4DB20) X(140A53DA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::AddressOf;
using pes::carrier::Main;

constexpr uint64_t kSide = 0x10, kField = 0x2AA8, kBody = 0x55C, kTeamLines = 0x87D0, kTeamForward = 0x254, kTeamWay = 0x250;
constexpr uint64_t kMatch = 0x270, kOnPitch = 0x1748;
constexpr uint64_t kEntryBelow = 0xC8;  // four registers and 0xA8 bytes
constexpr float kInsideMargin = 5.0f, kInwardArc = 100.0f, kInwardReach = 10.0f, kForwardArc = 90.0f, kForwardReach = 15.0f;

bool Around(PesState& s, uint64_t context, uint64_t record, uint32_t man) {
  const uint64_t field = At<uint64_t>(Main() + kField);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  const int32_t order = CallFromPesFrame<int32_t>(s, pes_fn_140A62180, At<uint64_t>(context), At<uint32_t>(context + kSide), 5);
  const float wide = std::fabs(At<float>(body + kBody + 8));
  if (order == 1 ? At<float>(field + 0x1C) > wide : wide > At<float>(field + 0x1C) - kInsideMargin) return false;
  const uint32_t named = CallFromPesFrame<uint32_t>(s, pes_fn_140A62960, At<uint64_t>(context), At<uint32_t>(context + kSide));
  if (named > 21 || At<int32_t>(record + kTeamLines + 8 * uint64_t(named % 11)) == 2) return false;
  const uint64_t match = At<uint64_t>(Main() + kMatch);
  const float inward = At<float>(body + kBody + 8) > 0.0f ? 180.0f : 0.0f;
  float unused[4] = {};
  CallFromPesFrame<uint64_t>(s, pes_fn_140A4DB20, AddressOf(unused), uint32_t(At<uint8_t>(record + kTeamForward)));
  bool in = false, ahead = false;
  for (int k = 0; k < 11; ++k) {
    const uint32_t mate = At<uint32_t>(context + kSide) * 11 + uint32_t(k);
    if (mate > 21 || At<uint8_t>(match + kOnPitch + mate) == 0) continue;
    if (CallFromPesFrame<bool>(s, pes_fn_140A53DA0, At<uint64_t>(context), mate, body + kBody, inward, kInwardArc, kInwardReach, 0.0f))
      in = true;
    if (CallFromPesFrame<bool>(s, pes_fn_140A53DA0, At<uint64_t>(context), mate, body + kBody, At<float>(record + kTeamWay),
                               kForwardArc, kForwardReach, 0.0f))
      ahead = true;
  }
  return in || ahead;
}

// (context, team record, man) -> whether
void AskAround(PesState& s) {
  enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
  const uint64_t context = s.gpr[RCX], record = s.gpr[RDX];
  const uint32_t man = uint32_t(s.gpr[R8]);
  s.gpr[RSP] -= kEntryBelow;
  const bool around = Around(s, context, record, man);
  s.gpr[RSP] += kEntryBelow;
  s.gpr[RAX] = around;
}

}  // namespace

PES_REPLACE_ANSWERS(140632850, AskAround, 1)
