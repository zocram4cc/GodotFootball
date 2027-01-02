// 0x140608430 (rcx the chance run's object, rdx what the manager handed out): may another man set off? Not while the man on the ball is the one who
// set off, not within 3 s of the latest set-off, and not while a man on a chance run has only just set off. UNPROVEN: not built, not compared.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

void pes_fn_1405969B0(PesState& s);
void pes_fn_140A48A30(PesState& s);
void pes_fn_141E532D0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::runs::Context;
using pes::runs::kTeamStates;
using pes::shape::kMatchOnPitch;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kStartedFrame = 0x29C, kSetOff = 0x2A0;  // the run's object
constexpr uint64_t kMainMatch = 0x270, kMatchFrame = 0x1198, kTeamRecords = 0x28C, kTeamRecordBytes = 0x40;
constexpr int32_t kChanceRun = 0x1E;  // the man's state
constexpr int32_t kRecordSetOff = 2;  // OPEN: the word of a man's run record that says he has set off
constexpr uint64_t kStack = 0x48;

bool MaySetOff(PesState& s, uint64_t run, const Context& c) {
  const uint32_t passer = CallFromPesFrame<uint32_t>(s, pes_fn_1405969B0, c.match_ai, c.side);
  const uint32_t gone = At<uint32_t>(run + kSetOff);
  if (gone < kPlayers && passer == gone) return false;
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const int32_t since = int32_t(std::fabs(float(At<int32_t>(match + kMatchFrame) - At<int32_t>(run + kStartedFrame))));
  const float rate = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  if (since < int32_t(int64_t(rate * pes::set_off_rest::kNumbers.rest_s + 0.5f))) return false;
  for (int man = 0; man < kTeamSize; ++man) {
    const uint32_t player = uint32_t(c.side * kTeamSize + man);
    if (player >= kPlayers || !At<uint8_t>(At<uint64_t>(Main() + kMainMatch) + kMatchOnPitch + player)) continue;
    const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), c.side);
    if (At<int32_t>(team + kTeamStates + 4 * man) != kChanceRun) continue;
    const uint64_t again = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), c.side);
    if (At<int32_t>(again + kTeamRecords + kTeamRecordBytes * man) == kRecordSetOff) return false;
  }
  return true;
}

void Rest(PesState& s) {
  const uint64_t run = s.gpr[RCX];
  const Context& c = At<Context>(s.gpr[RDX]);
  const uint64_t entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kStack;
  s.gpr[RAX] = MaySetOff(s, run, c);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140608430, Rest, 1)
