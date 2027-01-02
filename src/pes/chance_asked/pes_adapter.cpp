// Three questions src/pes/chance_run asks, read from PES's memory. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A48A10) X(140A48A30) X(140A92D40) X(140A71260) X(14043A0A0) X(140599D90) X(140A4C720) X(1405A0D20) X(1405A5C90) X(140A63020) X(140A627E0)                \
  X(140A4E250) X(140A4E720) X(140A3E190) X(141E532E0) X(140A6CBD0) X(140439EF0) X(1405969B0) X(140603370) X(140602F20)  \
  X(140607BC0) X(140A4FEA0) X(140A53DA0) X(140A4F720) X(140439FE0) X(1404C8EA0) X(1405988F0) X(140A48910) X(140A6E340)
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
constexpr uint64_t kAnalysisBall = 0x2482C, kAnalysisDepthLines = 0x44;
constexpr uint64_t kPitch = 0x2AA8, kPitchFarEnd = 0x4, kPitchHalfLength = 0x18, kPitchWideBeyond = 0x1C;
constexpr uint64_t kMatchOfMain = 0x270, kMatchFrame = 0x1198, kMatchManIsIn = 0x1748;
constexpr uint64_t kMatchAiPasses = 0xE0, kPassSince = 0x10, kPassPoint = 0x50;  // OPEN: what 0x140A3E190 hands out
constexpr uint64_t kTeamStates = 0xA2A0, kTeamRecords = 0x28C, kTeamRecordBytes = 0x40;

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
  const float side_of_direction = 0.0f > off ? -1.0f : 1.0f;  // one for a value that is not a number, as PES's jump takes it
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

// The run off a fresh pass that is still on its way: only the man for it who is nearest the ball goes.
class OffThePass {
 public:
  OffThePass(PesState& s, uint64_t context, uint32_t player) : s_(s), context_(context), player_(player) {}

  bool Answer(uint64_t out) {
    const uint32_t side = int32_t(player_) > 10 && int32_t(player_) < kPlayers;
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side);
    const uint64_t pass = Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(MatchAi() + kMatchAiPasses), 0);
    if (At<uint32_t>(pass) - 1 > 1) return false;  // OPEN: the two kinds
    const int32_t since = int32_t(At<uint32_t>(At<uint64_t>(Main() + kMatchOfMain) + kMatchFrame) - At<uint32_t>(pass + kPassSince));
    const int32_t age = int32_t(std::fabs(float(since)));
    if (age > Ask<int32_t>(pes_fn_141E532E0)) return false;  // a second old at most
    if (Ask<uint32_t>(pes_fn_140A627E0, MatchAi(), 0) < uint32_t(kPlayers)) return false;

    const float faced = At<float>(team + kTeamWayFaced);
    alignas(16) float point[4] = {};
    Ask(pes_fn_140A6CBD0, pass + kPassPoint, AddressOf(point));
    const uint64_t ball_at = At<uint64_t>(MatchAi() + kAnalysisOfMatchAi) + kAnalysisBall;
    const float angle = Ask<float>(pes_fn_140439EF0, AddressOf(point), ball_at);
    if (std::fabs(Ask<float>(pes_fn_14043A0A0, faced, angle)) > kNumbers.pass_off_team_way_max_deg) return false;
    const uint32_t from = Ask<uint32_t>(pes_fn_1405969B0, MatchAi(), side);  // INF: who the pass is from
    if (from >= uint32_t(kPlayers)) return false;

    const Vec3& ball = At<Vec3>(ball_at);
    const uint32_t theirs = side < 2 ? side ^ 1 : 0;
    const uint8_t forward = At<uint8_t>(team + kTeamForward);
    const float their_line = At<float>(At<uint64_t>(MatchAi() + kAnalysisOfMatchAi) + kAnalysisLines + theirs * kLineBytes);
    if (!Ask<bool>(pes_fn_140A4C720, their_line, ball.x, forward, 0.0f)) return false;
    const uint64_t passer = Body(from);
    const uint64_t me = Body(player_);
    const Vec3& his = At<Vec3>(passer + kBodyPlace);
    const Vec3& mine = At<Vec3>(me + kBodyPlace);
    if (!Beyond(his, mine, ball)) return false;
    if (!Goes(player_, out)) return false;

    const float my_distance = (mine.z - ball.z) * (mine.z - ball.z) + (mine.x - ball.x) * (mine.x - ball.x);
    Vec3 scratch{};
    for (int i = 0; i < kTeamSize; ++i) {
      const uint32_t mate = side * kTeamSize + i;
      if (mate == player_) continue;
      const uint64_t match = At<uint64_t>(Main() + kMatchOfMain);
      if (mate >= uint32_t(kPlayers) || !At<uint8_t>(match + kMatchManIsIn + mate)) continue;
      const Vec3& at = At<Vec3>(Body(mate) + kBodyPlace);
      if (!Beyond(his, at, ball) || !Goes(mate, AddressOf(scratch))) continue;
      if (my_distance > (at.z - ball.z) * (at.z - ball.z) + (at.x - ball.x) * (at.x - ball.x)) return false;
    }
    return true;
  }

 private:
  static float Sign(float value) { return 0.0f > value ? -1.0f : 1.0f; }
  // Further from the middle than the passer, and on the ball's side of him.
  static bool Beyond(const Vec3& passer, const Vec3& man, const Vec3& ball) {
    return !(std::fabs(passer.z) > std::fabs(man.z)) && Sign(ball.z - passer.z) == Sign(man.z - passer.z);
  }
  // Either of the two builders of places has one for him.
  bool Goes(uint32_t man, uint64_t out) {
    return Ask<bool>(pes_fn_140603370, context_, man, out) || Ask<bool>(pes_fn_140602F20, context_, man, out);
  }

  template <typename R = void, typename... A>
  R Ask(void (*f)(PesState&), A... a) {
    return CallFromPesFrame<R>(s_, f, a...);
  }
  uint64_t Body(uint32_t player) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), player); }
  uint64_t MatchAi() const { return At<uint64_t>(context_ + kContextMatchAi); }

  PesState& s_;
  const uint64_t context_;
  const uint32_t player_;
};

// (what the manager handed out, the man, the place to fill) -> true: there is one
void RunOffThePass(PesState& s) {
  const uint64_t context = s.gpr[RCX], out = s.gpr[R8];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const PesFrame frame(s, 0xB8);
  s.gpr[RAX] = OffThePass(s, context, player).Answer(out);
}

// The ball out wide on his side and he inside it: does he go for the far end of the cross.
class FromTheMiddle {
 public:
  FromTheMiddle(PesState& s, uint64_t context, uint32_t player) : s_(s), context_(context), player_(player) {}

  bool Answer() {
    if (!Ask<bool>(pes_fn_140607BC0, context_, player_)) return false;
    const uint64_t ball_at = At<uint64_t>(MatchAi() + kAnalysisOfMatchAi) + kAnalysisBall;
    const Vec3& ball = At<Vec3>(ball_at);
    const float wide = At<float>(At<uint64_t>(Main() + kPitch) + kPitchWideBeyond);
    if (wide > std::fabs(ball.z)) return false;
    const uint64_t body = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_);
    const Vec3& me = At<Vec3>(body + kBodyPlace);
    if (std::fabs(me.z) > wide) return false;
    if ((0.0f > me.z) != (0.0f > ball.z)) return false;

    const uint8_t forward = At<uint8_t>(At<uint64_t>(context_ + kContextTeam) + kTeamForward);
    if (!Ask<bool>(pes_fn_140A4C720, ball.x, me.x, forward, kNumbers.cross_ball_ahead_m)) return false;
    const float way = float(int8_t(forward));
    const float deepest = At<float>(At<uint64_t>(Main() + kPitch) + kPitchHalfLength) - kNumbers.cross_goal_line_margin_m;
    if (way * me.x > deepest) return false;
    if (std::fabs(ball.z - me.z) > kNumbers.cross_ball_across_max_m) return false;
    if (way * ball.x > deepest) return false;

    const float faced = At<float>(At<uint64_t>(context_ + kContextTeam) + kTeamWayFaced);
    if (!InTheWay(Theirs(), ball_at, faced, kNumbers.cross_way_near_deg, kNumbers.cross_way_near_reach) &&
        !InTheWay(Theirs(), ball_at, faced, kNumbers.cross_way_wide_deg, kNumbers.cross_way_wide_reach))
      return false;
    const uint32_t other = Ask<uint32_t>(pes_fn_140A63020, MatchAi(), Side());  // INF: the man the ball is for
    if (other >= uint32_t(kPlayers)) return false;
    if (MateHasIt(other, ball_at, faced)) return false;

    const uint32_t theirs = Theirs();
    const float towards = 0.0f > ball.z ? -1.0f : 1.0f;
    Vec3 far_end{};
    far_end.x = At<float>(At<uint64_t>(MatchAi() + kAnalysisOfMatchAi) + kAnalysisDepthLines + theirs * kLineBytes);
    far_end.z = towards * At<float>(At<uint64_t>(Main() + kPitch) + kPitchFarEnd);
    const uint32_t slot = player_ < uint32_t(kPlayers) ? player_ % kTeamSize : 0;
    const uint16_t but_the_two = uint16_t((1u << slot) | (1u << (other % kTeamSize)));
    if (Ask<uint8_t>(pes_fn_140A4F720, MatchAi(), AddressOf(far_end), Side(), kNumbers.far_post_radius_m, uint8_t(0), but_the_two) != 0)
      return false;
    return Ask<bool>(pes_fn_1405A5C90, MatchAi(), Side());
  }

 private:
  bool InTheWay(uint32_t theirs, uint64_t ball_at, float faced, float degrees, float reach) {
    return Ask<bool>(pes_fn_140A4FEA0, MatchAi(), theirs, ball_at, faced, degrees, reach, 0.0f, uint8_t(0));
  }

  // A mate on a chance run already has the place: his record says so, or he is free where the ball is (INF).
  bool MateHasIt(uint32_t other, uint64_t ball_at, float faced) {
    const uint64_t match = At<uint64_t>(Main() + kMatchOfMain);
    for (int i = 0; i < kTeamSize; ++i) {
      const uint32_t side = Side(), mate = side * kTeamSize + i;
      if (mate >= uint32_t(kPlayers) || !At<uint8_t>(match + kMatchManIsIn + mate) || mate == player_ || mate == other) continue;
      const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side);
      if (At<int32_t>(team + kTeamStates + 4 * i) != kNumbers.state_chance) continue;
      const uint64_t again = Ask<uint64_t>(pes_fn_140A48A30, Main(), Side());
      if (At<int32_t>(again + kTeamRecords + kTeamRecordBytes * i) == kNumbers.chance_record_taken) return true;
      if (Ask<bool>(pes_fn_140A53DA0, MatchAi(), mate, ball_at, faced, kNumbers.mate_free_deg, kNumbers.mate_free_reach, 0.0f)) return true;
    }
    return false;
  }

  template <typename R = void, typename... A>
  R Ask(void (*f)(PesState&), A... a) {
    return CallFromPesFrame<R>(s_, f, a...);
  }
  uint64_t MatchAi() const { return At<uint64_t>(context_ + kContextMatchAi); }
  uint32_t Side() const { return At<uint32_t>(context_ + kContextSide); }
  uint32_t Theirs() const { return Side() <= 1 ? uint32_t(Side() == 0) : 0; }

  PesState& s_;
  const uint64_t context_;
  const uint32_t player_;
};

// (what the manager handed out, the man) -> true: he goes
void GoesFromTheMiddle(PesState& s) {
  const uint64_t context = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const PesFrame frame(s, 0xE8);
  s.gpr[RAX] = FromTheMiddle(s, context, player).Answer();
}

}  // namespace

PES_REPLACE_ANSWERS(140609970, BendsAwayFrom, 1)
PES_REPLACE_ANSWERS(14060A4D0, KeepsOffTheGeneralSearch, 1)
PES_REPLACE_ANSWERS_A_FLOAT(1406065B0, WorthOfTheSingledRun)
PES_REPLACE_ANSWERS(140602B20, RunOffThePass, 1, {s.gpr[R8], sizeof(Vec3)})


