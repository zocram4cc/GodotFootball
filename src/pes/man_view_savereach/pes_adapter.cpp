// Between PES's match and the record it keeps of one man's surroundings: 0x140676A50.
#include <cstddef>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A489D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using pes::At;
using pes::CallFromPesFrame;

constexpr uint64_t kFrame = 0x28;  // PES's own stack below the return address: one push and 0x20

struct ManView {
  uint64_t motion, think, clip;
  uint64_t team[2], asked[2];  // the second: 0x140A489D0's answer, OPEN what
  uint64_t pitch, analysis, events, match, ball;
  uint32_t player;
  uint8_t flag;  // OPEN
  uint8_t unused_65[3];
  int32_t kind;  // OPEN
  uint32_t zero[4];
};
static_assert(offsetof(ManView, pitch) == 0x38 && offsetof(ManView, ball) == 0x58 && offsetof(ManView, zero) == 0x6C);

constexpr uint64_t kPitch = 0x2AA8, kTeamsAnalysisOf = 0x18, kTeamsEventsOf = 0xE0;

void Gather(PesState& s, ManView& view, uint64_t teams, const uint32_t& player, uint8_t flag, int32_t kind) {
  view.pitch = At<uint64_t>(Main() + kPitch);
  view.analysis = At<uint64_t>(teams + kTeamsAnalysisOf);
  view.ball = At<uint64_t>(Main() + kMainBall);
  view.events = At<uint64_t>(teams + kTeamsEventsOf);
  view.match = At<uint64_t>(Main() + kMainMatch);
  view.player = player;
  view.kind = kind;
  view.flag = flag;
  for (uint32_t& word : view.zero) word = 0;
  view.motion = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  view.think = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), player);
  view.clip = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), player);
  for (int side = 0; side < 2; ++side) {
    view.team[side] = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
    view.asked[side] = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, Main(), side);
  }
}

void GatherAMan(PesState& s) {
  const uint64_t out = s.gpr[1], teams = s.gpr[2], stack = s.gpr[4];
  const uint32_t& player = At<uint32_t>(s.gpr[8]);
  const uint8_t flag = uint8_t(s.gpr[9]);
  const int32_t kind = At<int32_t>(stack + 0x28);
  s.gpr[4] = stack - kFrame;
  Gather(s, At<ManView>(out), teams, player, flag, kind);
  s.gpr[4] = stack;
  s.gpr[0] = out;
}

}  // namespace

// The three bytes after the flag are not written.
PES_REPLACE_ANSWERS(140676A50, GatherAMan, 8, {s.gpr[1], 0x65}, {s.gpr[1] + 0x68, 0x14}, {s.gpr[4] + 8, 0x10, true})
