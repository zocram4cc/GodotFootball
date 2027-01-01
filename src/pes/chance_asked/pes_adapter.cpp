// Three questions src/pes/chance_run asks, read from PES's memory. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A48A10) X(140A92D40) X(140A71260) X(14043A0A0) X(140599D90) X(140A4C720) X(1405A0D20) X(1405A5C90) X(140A63020) X(140A627E0)                \
  X(140A4E250) X(140A4E720) X(140439FE0) X(1404C8EA0) X(1405988F0) X(140A48910) X(140A6E340)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::chance_asked::kNumbers;
using pes::chance_asked::WrapDegrees;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

// What the run manager hands out.
constexpr uint64_t kContextMatchAi = 0x0, kContextTeam = 0x8, kContextSide = 0x18;
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kAnalysisBallAcross = 0x24834, kAnalysisLines = 0x40, kLineBytes = 0x14;
constexpr uint64_t kBodyHeading = 0x554, kBodyPlace = 0x55C, kTeamWayFaced = 0x250, kTeamForward = 0x254, kTeamPositions = 0x4C00;

// PES's stack inside the function while it calls.
class PesFrame {
 public:
  PesFrame(PesState& s, uint64_t bytes) : s_(s), bytes_(bytes) { s_.gpr[RSP] -= bytes_; }
  ~PesFrame() { s_.gpr[RSP] += bytes_; }

 private:
  PesState& s_;
  const uint64_t bytes_;
};

// (what the manager handed out, the man, the place) -> true: his way there bends off the team's way to the same side as the analysis' direction of
// him, turned about (0x140A71260; OPEN what that direction is of).
void BendsAwayFrom(PesState& s) {
  const uint64_t context = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const uint64_t to_at = s.gpr[R8];
  const PesFrame frame(s, 0x78);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  const uint64_t team = At<uint64_t>(context + kContextTeam);
  const Vec3 to = At<Vec3>(to_at), me = At<Vec3>(body + kBodyPlace);
  const uint8_t forward = At<uint8_t>(team + kTeamForward);
  const float faced = At<float>(team + kTeamWayFaced);
  float way = 0.0f;
  if (!(to.z == me.z && to.x == me.x)) {
    way = CallFromPesFrame<float>(s, pes_fn_140A92D40, to.x - me.x, to.z - me.z);
    if (0.0f > way) way += 6.2831854820251465f;
    way *= 57.2957763671875f;
  }
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(context + kContextMatchAi) + kAnalysisOfMatchAi);
  const uint64_t directions = CallFromPesFrame<uint64_t>(s, pes_fn_140A71260, analysis, forward);
  const float about = WrapDegrees(At<float>(directions + 4 * int64_t(int32_t(player))) + 180.0f);
  float off = WrapDegrees(about) - WrapDegrees(faced);
  if (std::fabs(off) > 180.0f) off -= (0.0f <= off ? 1.0f : -1.0f) * 360.0f;
  const float side_of_direction = 0.0f <= off ? 1.0f : -1.0f;
  const float turn = CallFromPesFrame<float>(s, pes_fn_14043A0A0, faced, way);
  const float side_of_way = 0.0f > turn ? -1.0f : 1.0f;
  s.gpr[RAX] = side_of_direction == side_of_way;
}

class KeepsOff {
 public:
  KeepsOff(PesState& s, uint64_t context, uint32_t player) : s_(s), context_(context), player_(player) {}

  bool Answer() {
    const uint64_t team = At<uint64_t>(context_ + kContextTeam);
    forward_ = At<uint8_t>(team + kTeamForward);
    const uint64_t body = Body(player_);
    const float line = Ask<float>(pes_fn_140599D90, MatchAi(), Side());
    if (!Ask<bool>(pes_fn_140A4C720, line, At<float>(body + kBodyPlace), forward_, kNumbers.man_behind_target_margin_m)) return false;
    if (Ask<bool>(pes_fn_1405A0D20, MatchAi(), player_)) return false;
    if (!Ask<bool>(pes_fn_1405A5C90, MatchAi(), Side())) return true;

    const uint32_t other = Ask<uint32_t>(pes_fn_140A63020, MatchAi(), Side());
    if (other >= uint32_t(kPlayers)) return false;
    if (Ask<uint32_t>(pes_fn_140A627E0, MatchAi(), 0) == other) return false;
    if (Ask<bool>(pes_fn_140A4E250, MatchAi(), other, kNumbers.free_man_pressed_m, 0)) return false;
    const float faced = At<float>(At<uint64_t>(context_ + kContextTeam) + kTeamWayFaced);
    if (Ask<bool>(pes_fn_140A4E720, MatchAi(), other, faced, kNumbers.free_man_angle_deg, kNumbers.free_man_reach_m, uint8_t(0), uint8_t(1), 0.0f))
      return false;

    const uint64_t his_body = Body(other);
    const uint64_t analysis = Analysis();
    const float to_man = Ask<float>(pes_fn_140439FE0, analysis, other, player_);
    const float looks_off = std::fabs(Ask<float>(pes_fn_14043A0A0, to_man, At<float>(his_body + kBodyHeading)));
    if (!(kNumbers.looks_away_min_deg <= looks_off) &&
        !(std::fabs(Ask<float>(pes_fn_14043A0A0, faced, to_man)) <= kNumbers.man_ahead_of_team_way_max_deg) &&
        kNumbers.apart_min_m2 > Ask<float>(pes_fn_1404C8EA0, analysis, player_, other))
      return false;
    return OtherIsAhead(body, his_body);
  }

 private:
  bool OtherIsAhead(uint64_t body, uint64_t his_body) {
    if (!Ask<bool>(pes_fn_140A4C720, At<float>(his_body + kBodyPlace), At<float>(body + kBodyPlace), forward_, kNumbers.other_ahead_margin_m))
      return false;
    const uint32_t side = Side();
    const uint32_t theirs = side <= 1 ? uint32_t(side == 0) : 0;
    const float their_line = At<float>(Analysis() + kAnalysisLines + theirs * kLineBytes);
    return !Ask<bool>(pes_fn_140A4C720, their_line, At<float>(his_body + kBodyPlace), forward_, kNumbers.other_line_margin_m);
  }

  template <typename R, typename... A>
  R Ask(void (*f)(PesState&), A... a) {
    return CallFromPesFrame<R>(s_, f, a...);
  }
  uint64_t Body(uint32_t player) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), player); }
  uint64_t MatchAi() const { return At<uint64_t>(context_ + kContextMatchAi); }
  uint32_t Side() const { return At<uint32_t>(context_ + kContextSide); }
  uint64_t Analysis() const { return At<uint64_t>(MatchAi() + kAnalysisOfMatchAi); }

  PesState& s_;
  const uint64_t context_;
  const uint32_t player_;
  uint8_t forward_ = 0;
};

// (what the manager handed out, the man) -> true: the chance run does not look for a place the general way
void KeepsOffTheGeneralSearch(PesState& s) {
  const uint64_t context = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const PesFrame frame(s, 0x78);
  s.gpr[RAX] = KeepsOff(s, context, player).Answer();
}

// (what the manager handed out, the man) -> the worth of the one-at-a-time kind
void WorthOfTheSingledRun(PesState& s) {
  const uint64_t context = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const PesFrame frame(s, 0x68);
  Vec3 place{};
  const float pressure = CallFromPesFrame<float>(s, pes_fn_1405988F0, At<uint64_t>(context + kContextMatchAi), player, AddressOf(place), 0);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(context + kContextMatchAi) + kAnalysisOfMatchAi);
  float worth =
      pes::chance_asked::SingledWorth(pressure, At<float>(body + kBodyPlace + 8), place.z, At<float>(analysis + kAnalysisBallAcross));
  const uint32_t slot = player < uint32_t(kPlayers) ? player % kTeamSize : 0;
  const uint64_t team = At<uint64_t>(context + kContextTeam);
  if (At<int32_t>(team + kTeamPositions + (slot < uint32_t(kTeamSize) ? 4 * slot : 0)) >= kNumbers.forward_positions_from)
    worth += -kNumbers.forward_cost;
  const uint64_t record = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), player);
  if (CallFromPesFrame<bool>(s, pes_fn_140A6E340, int32_t(At<int8_t>(record + 1)))) worth += -kNumbers.style_cost;
  s.set_x_f32(0, worth);
}

}  // namespace

PES_REPLACE_ANSWERS(140609970, BendsAwayFrom, 1)
PES_REPLACE_ANSWERS(14060A4D0, KeepsOffTheGeneralSearch, 1)
PES_REPLACE_ANSWERS_A_FLOAT(1406065B0, WorthOfTheSingledRun)
