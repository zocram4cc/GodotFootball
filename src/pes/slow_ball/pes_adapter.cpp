// Between PES's match and numbers.hpp: 0x140584EA0.
#include "../defence_match.hpp"
#include "../keeper_memory.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A57650) X(140A6E450)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::slow_ball;
using pes::At;
using pes::CallFromPesFrame;
using pes::keeper::Thinks;

constexpr uint64_t kFrame = 0x48;  // PES's own stack below the return address: three pushes and 0x30
constexpr uint64_t kPadsMen = 0x20, kPadsManBytes = 116, kClipKind = 1, kTeamsOfThinks = 0x38;

template <typename Result = void, typename... Arguments>
Result Ask(PesState& s, void (*function)(PesState&), Arguments... arguments) {
  return CallFromPesFrame<Result>(s, function, arguments...);
}

bool AtAPad(uint64_t pads, uint32_t me) {
  if (me >= kPlayers) return false;
  for (int nth = 0; nth < 24; ++nth) {
    if (At<uint32_t>(pads + kPadsMen + nth * kPadsManBytes) == me) return true;
  }
  return false;
}

bool SlowBall(PesState& s, int32_t& frames, uint8_t& flag, const int32_t& from_frame, const Thinks& he) {
  const uint64_t teams = At<uint64_t>(AddressOf(he) + kTeamsOfThinks);
  const uint64_t pads = At<uint64_t>(Main() + kMainPads);
  if (AtAPad(pads, he.player) && he.order && Ask<uint32_t>(s, pes_fn_140A627E0, teams, 0) >= kPlayers) {
    frames = int32_t(Ask<uint32_t>(s, pes_fn_141E532E0) / 3);
    flag = 1;
    return true;
  }
  const uint64_t ball = At<uint64_t>(Main() + kMainBall);
  const float slow = kPes.slow_metres / (Ask<float>(s, pes_fn_141E532D0) * kPes.seconds_per_hour);
  if (!(slow > Ask<float>(s, pes_fn_140A57650, ball, from_frame))) return false;  // a speed that is not a number too, as in PES
  const int8_t kind = At<int8_t>(Ask<uint64_t>(s, pes_fn_140A48910, Main(), he.player) + kClipKind);
  if (Ask<bool>(s, pes_fn_140A6E450, int64_t(kind))) {
    const uint32_t me = he.player;
    const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
    const int other = (int32_t(me) >= 11 && int32_t(me) < 22) ^ 1;
    const float theirs = At<Distances>(analysis + kAnalysisBallTimes).of[other][0].distance_squared;  // frames
    if (theirs > Ask<float>(s, pes_fn_141E532D0) * kPes.theirs_soon) return false;
  }
  flag = 1;
  return false;
}

void AskSlowBall(PesState& s) {
  int32_t& frames = At<int32_t>(s.gpr[1]);
  uint8_t& flag = At<uint8_t>(s.gpr[2]);
  const int32_t& from_frame = At<int32_t>(s.gpr[8]);
  const Thinks& he = At<Thinks>(s.gpr[9]);
  const uint64_t stack = s.gpr[4];
  s.gpr[4] = stack - kFrame;
  const bool held = SlowBall(s, frames, flag, from_frame, he);
  s.gpr[4] = stack;
  s.gpr[0] = held;
}

}  // namespace

PES_REPLACE_ANSWERS(140584EA0, AskSlowBall, 1, {s.gpr[1], 4}, {s.gpr[2], 1}, {s.gpr[4] + 8, 0x20, true})
