// 0x1406216A0 (with 0x1406213B0 and 0x140621550): how far, of 100, a marker follows his man out of his place in the formation. The two blends
// move him that share of the way. The numbers are in numbers.hpp. UNPROVEN: not built, not compared.
#include <algorithm>
#include <cmath>

#include "numbers.hpp"
#include "place.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(141E532D0) X(141E532E0) X(140A6C6D0) X(140A62780) X(140A533A0) X(140A4C930)       \
  X(140A72E70) X(140A627E0) X(140529490) X(140A63950) X(140A92D40) X(14043A0A0) X(140A3E190) X(140A6E320) X(140A58550) X(140A62180)       \
  X(140A55D40) X(140A74EC0) X(1408C50A0) X(140A64260) X(140A40BD0) X(140A603C0) X(140A63880)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::mark_place {

using namespace pes::carrier;
using namespace pes::defence;
using marking::Side;

namespace {

constexpr uint64_t kBallAhead = 0x2482C, kOwnLine = 0x44, kOwnLineBytes = 0x14;  // of the analysis
constexpr uint64_t kRanks = 0x24710, kRankOfMan = 0x247BE;                       // of the analysis: by side, men by a squared distance (INF)
constexpr uint64_t kForwardListUp = 0x22B9C, kForwardListDown = 0x229B4;         // of the analysis, by the way the side attacks (OPEN)
constexpr uint64_t kTeamSheet = 0x8E08, kTeamPlaces = 0x4B4C;                    // of the match's team: a man's place, twelve bytes a man
constexpr uint64_t kTeamPlanMarks = 0xB8BC, kTeamDeepMark = 0xB8A3, kTeamAttackLevel = 0xB8A4, kTeamSpecial = 0xB8D0;
constexpr uint64_t kTeamPressTimerOn = 0xA53C, kTeamMainMan = 0x78, kTeamHeadingDeg = 0x250;
constexpr uint64_t kMatchSpot = 0x155C, kMatchTaker = 0x173C, kMatchClock = 0x11A0, kMainPads = 0x180;
constexpr uint64_t kBoxLine = 0x18, kBoxHalf = 0x1C;
constexpr uint64_t kMotionFramesIn = 0x1A, kMotionContactFrame = 0x1C, kEventRestart = 0x1C, kEventWay = 0x40;
constexpr int kThrowInMotion = 0x1C;                                       // what the taker of a throw does
constexpr uint32_t kBitOfThrowZone = 10, kBitOfCrossZone = 12, kBitOfBoxZone = 13;  // of 0x140A72E70's answer (INF)
constexpr int kThrowIn = 2, kCorner = 4, kFreeKick = 5, kEventOfARestart = 3, kAdvantage = 8;
constexpr int kInstructionOwnLine = 11, kInstructionMarkTight = 12, kInstructionHold = 13, kInstructionMan = 14;
constexpr int kTeamInstructionFour = 4, kPadQuestion = 3, kLevelCap = 0xD, kActionOfDelivery = 7;  // OPEN
constexpr uint32_t kNoMan = 255;

const Numbers& n = kPes;

float Ramp(float x, float at_zero, float at_one) {  // 0 up to at_zero, 1 from at_one on
  if (at_zero >= x) return 0;
  return x >= at_one ? 1.0f : (x - at_zero) / (at_one - at_zero);
}
float Fall(float x, float at_one, float at_zero) {  // 1 up to at_one, 0 from at_zero on
  if (at_one >= x) return 1;
  return x >= at_zero ? 0.0f : (x - at_zero) / -(at_zero - at_one);
}
// 0 up to `from`, up to 1 at `full`, 1 until `end`, back to 0 at `gone`.
float Between(float x, float from, float full, float end, float gone) {
  if (from >= x || x >= gone) return 0;
  if (x >= full && end >= x) return 1;
  return full > x ? (x - from) / (full - from) : (x - gone) / -(gone - end);
}
// The bearing from (from_x, from_z) to (to_x, to_z) in degrees, 0 where they are the same point.
float Bearing(PesState& s, float from_x, float from_z, float to_x, float to_z) {
  if (to_z == from_z && to_x == from_x) return 0.0f;
  float a = pes::CallFromPesFrame<float>(s, pes_fn_140A92D40, to_x - from_x, to_z - from_z);
  if (0.0f > a) a += 6.2831854820251465f;
  return a * 57.2957763671875f;
}

}  // namespace

// 0x1406213B0: at a free kick, the nearer our goal his man and the farther his own place is beyond him, the more he follows.
void RateAtAFreeKick(PesState& s, const Side& side, uint32_t man, uint32_t target, float& rate) {
  if (At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchRestart) != kFreeKick) return;
  if (pes::CallFromPesFrame<bool>(s, pes_fn_140A63880, side.teams)) return;
  const uint64_t team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side.side);
  const float f = float(At<int8_t>(team + kTeamForward));
  const float x = At<float>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), target) + kMotionPosition);
  const float box = At<float>(At<uint64_t>(Main() + kMainField) + kBoxLine), depth = x * f;
  const float near = Fall(depth, n.rate_free_kick_near - box, n.rate_free_kick_far - box);
  const float place = At<float>(team + kTeamPlaces + 12 * uint64_t(IsPlayer(man) ? man % kTeamSize : 0));
  float beyond = 0;
  if (place * f > depth) beyond = Ramp(std::fabs(x - place), 0.0f, n.rate_place_beyond);
  // PES's two maxima: of two that cannot be ordered the second is kept (std::max keeps the first).
  const float of_100 = (near > beyond ? near : beyond) * n.rate_percent;
  rate = rate > of_100 ? rate : of_100;
}

// 0x140621550: at a throw-in near our goal line, a man close to the throw is followed.
void RateAtAThrowIn(PesState& s, const Side& side, uint64_t target_cell, float& rate) {
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  if (At<int32_t>(match + kMatchRestart) != kThrowIn) return;
  const float box = At<float>(At<uint64_t>(Main() + kMainField) + kBoxLine);
  const uint64_t team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side.side);
  const float depth = float(At<int8_t>(team + kTeamForward)) * At<float>(match + kMatchSpot);
  const float deep = Fall(depth, n.rate_throw_deep - box, n.rate_throw_shallow - box);
  const Vec3& him = At<Vec3>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), At<uint32_t>(target_cell)) + kMotionPosition);
  const float dz = At<float>(match + kMatchSpot + 8) - him.z, dx = At<float>(match + kMatchSpot) - him.x;
  const float near = Fall(std::sqrt(dz * dz + dx * dx), n.rate_throw_near, n.rate_throw_far);
  const float of_100 = deep * n.rate_percent * near;
  if (of_100 > rate) rate = of_100;
}

// 0x1406216A0. `cell` is the argument's own place PES uses as room for the rate (it hands its address on).
float Rate(PesState& s, const Side& side, uint64_t team, uint64_t man_cell, uint64_t target_cell, float ahead_frames, float& cell, bool danger) {
  const uint64_t teams = side.teams;
  const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
  const Vec3& ball = At<Vec3>(analysis + kBallAhead);
  const auto call_team = [&](int which) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), which); };
  const auto body = [&](uint32_t m) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), m); };
  const auto told = [&](int instruction, uint32_t about) {
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, teams, side.side, instruction, about);
  };
  const auto fps = [&] { return pes::CallFromPesFrame<int>(s, pes_fn_141E532E0); };
  const auto since_the_ball_changed = [&] {
    return pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A74EC0, At<uint64_t>(teams + kTeamsBallEvents), At<uint64_t>(Main() + kMainMatch));
  };
  const int opponents = side.side <= 1 ? side.side == 0 : 0;

  const uint64_t his = body(At<uint32_t>(target_cell));
  float velocity[4] = {};
  pes::CallFromPesFrame(s, pes_fn_140A6C6D0, his, AddressOf(velocity), n.slow_run / pes::CallFromPesFrame<float>(s, pes_fn_141E532D0));
  const float his_z = velocity[2] * ahead_frames + At<Vec3>(his + kMotionPosition).z;
  const float his_x = velocity[0] * ahead_frames + At<Vec3>(his + kMotionPosition).x;
  int8_t forward = At<int8_t>(team + kTeamForward);  // PES hands its address to 0x140A72E70
  float goal[4] = {};
  pes::CallFromPesFrame(s, pes_fn_140A62780, AddressOf(goal), teams, side.side);
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const auto zone = [&](uint64_t field, float x, float z) {
    return pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A72E70, field, x, z, AddressOf(forward));
  };

  // Some set pieces are followed all the way.
  if (pes::CallFromPesFrame<bool>(s, pes_fn_140A533A0, teams, 0)) {
    const uint64_t field = At<uint64_t>(Main() + kMainField);
    float box = At<float>(field + kBoxLine);
    const float half = At<float>(field + kBoxHalf);
    const uint32_t man = At<uint32_t>(man_cell);
    if (pes::CallFromPesFrame<bool>(s, pes_fn_140A4C930, teams, man, his_x)) {
      box -= n.rate_box_margin;
      if (std::fabs(his_x) > box && half > std::fabs(his_z)) return n.rate_percent;
    }
    const int k = IsPlayer(At<uint32_t>(man_cell)) ? int(At<uint32_t>(man_cell) % kTeamSize) : 0;
    if (At<int32_t>(team + kTeamPlanMarks) >> k & 1) return n.rate_percent;
  } else if (At<int32_t>(match + kMatchRestart) == kThrowIn) {
    const uint32_t taker = At<uint32_t>(match + kMatchTaker);
    if (IsPlayer(taker) && At<int8_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), taker) + 1) == kThrowInMotion) {
      const Vec3& at = At<Vec3>(his + kMotionPosition);
      if (zone(At<uint64_t>(Main() + kMainField), at.x, at.z) >> kBitOfThrowZone & 1) return n.rate_percent;
    }
  }

  uint32_t carrier = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
  if (!IsPlayer(carrier)) carrier = At<uint32_t>(call_team(opponents) + kTeamMainMan);
  float rate = pes::CallFromPesFrame<float>(s, pes_fn_140529490, teams, At<uint32_t>(target_cell)) * n.rate_percent;
  const float his_ball_z = At<Vec3>(his + kMotionPosition).z - ball.z, his_ball_x = At<Vec3>(his + kMotionPosition).x - ball.x;
  const float from_ball = std::sqrt(his_ball_z * his_ball_z + his_ball_x * his_ball_x);
  if (At<uint8_t>(team + kTeamDeepMark) != 0) rate *= n.rate_deep_mark_share;
  if (told(kInstructionHold, kNoMan)) rate = n.rate_percent;

  // The ball where a cross comes from.
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  bool cross = zone(field, ball.x, ball.z) >> kBitOfCrossZone & 1;
  if (zone(field, ball.x, ball.z) >> kBitOfBoxZone & 1 && danger) cross = true;
  if (zone(field, ball.x, ball.z) >> kBitOfThrowZone & 1) {
    const uint64_t them = call_team(opponents);
    const float to_goal = Bearing(s, ball.x, ball.z, goal[0], goal[2]);
    if (std::fabs(pes::CallFromPesFrame<float>(s, pes_fn_14043A0A0, to_goal, At<float>(them + kTeamHeadingDeg))) > n.rate_turned_out)
      cross = true;
  }
  const uint64_t event = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(teams + kTeamsBallEvents), 0);
  const int kind = At<int32_t>(event);
  if (kind == kEventOfARestart && uint32_t(At<int32_t>(event + kEventWay) - kind) <= 1) cross = true;
  const int restart_of_ball = At<int32_t>(event + kEventRestart);
  if (restart_of_ball == kCorner && kind == kEventOfARestart) cross = true;
  if (restart_of_ball == kFreeKick && kind == kEventOfARestart) cross = true;
  if (cross) {  // and his man in our box
    if (At<float>(field + kBoxHalf) > std::fabs(his_z) && At<float>(field + kBoxLine) - n.rate_cross_depth > float(forward) * his_x)
      rate = n.rate_percent;
    else
      cross = false;
  }
  const bool carried = At<uint8_t>(call_team(side.side) + kTeamDeepMark) != 0
                           ? IsPlayer(pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0))
                           : IsPlayer(carrier);
  // The man with the ball turned away from him, and far off: less. Not for a cross under the order to hold the line.
  if (!(cross && told(kInstructionOwnLine, kNoMan)) && carried) {
    const float facing = At<float>(body(carrier) + kMotionFacing);
    const float to_him = Bearing(s, ball.x, ball.z, his_x, his_z);
    const float turned = Fall(std::fabs(pes::CallFromPesFrame<float>(s, pes_fn_14043A0A0, facing, to_him)), n.rate_facing_him,
                              n.rate_facing_away);
    const float less = turned * rate;
    const float far = Ramp(from_ball, n.rate_ball_close, n.rate_ball_far);
    if (rate > less) rate += (less - rate) * (far * n.rate_percent) / n.rate_percent;
  }

  const float line = At<float>(analysis + kOwnLine + kOwnLineBytes * side.side);
  bool coming = false;  // the ball is about to be played
  if (IsPlayer(carrier)) {
    const uint64_t does = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), carrier);
    if (pes::CallFromPesFrame<bool>(s, pes_fn_140A6E320, int(At<int8_t>(does + 1))) &&
        At<uint16_t>(does + kMotionFramesIn) < At<uint16_t>(does + kMotionContactFrame))
      coming = true;
    if (At<int32_t>(body(carrier) + kMotionAction) == kActionOfDelivery) coming = true;
  }
  if (danger) {  // a man about our line, the ball near him: at least 60 of the way, more by an ability
    const float f = float(forward), beyond = f * At<Vec3>(his + kMotionPosition).x - f * line;
    float by_line = Between(beyond, n.rate_line_from, 0.0f, n.rate_line_end, n.rate_line_gone);
    float by_ball = Fall(from_ball, n.rate_near_ball, n.rate_far_ball);
    if (coming) {
      by_line = Between(beyond, n.rate_line_from, 0.0f, n.rate_coming_end, n.rate_coming_gone);
      by_ball = Fall(from_ball, n.rate_coming_near, n.rate_coming_far);
    }
    const uint8_t ability = pes::CallFromPesFrame<uint8_t>(
        s, pes_fn_140A58550, pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), At<uint32_t>(man_cell)));
    const float up = by_ball * by_line * n.rate_percent - rate;
    const float of_ability = float(ability) * n.rate_by_ability / n.rate_percent + n.rate_ability_base;
    const float more = of_ability * up / n.rate_percent + rate;
    if (more > rate) rate = more;
  }

  if (At<uint8_t>(team + kTeamPressTimerOn) != 0) rate = n.rate_percent;
  const uint8_t attack = At<uint8_t>(team + kTeamAttackLevel);
  if (pes::CallFromPesFrame<int>(s, pes_fn_140A62180, teams, side.side, kTeamInstructionFour) == 0 &&
      !pes::CallFromPesFrame<bool>(s, pes_fn_140A55D40, At<uint64_t>(Main() + kMainPads), side.side, kPadQuestion) &&
      At<uint8_t>(call_team(side.side) + kTeamAttackLevel) >= 2) {
    const uint32_t clock = At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchClock);
    if (clock < uint32_t(fps()) * n.rate_first_seconds) {  // just after a start, three men the analysis lists
      const uint64_t list = At<uint64_t>(teams + kTeamsAnalysis) + (forward > 0 ? kForwardListUp : kForwardListDown);
      const uint32_t man = At<uint32_t>(man_cell);
      for (int i = 0; i < 3; ++i) {
        const uint64_t entry = side.side < 2 ? list + 8 * uint64_t(side.side * kTeamSize + i) : list;
        if (At<uint32_t>(entry) == man) rate = n.rate_percent;
      }
    }
    if (since_the_ball_changed() < uint32_t(fps()) << 2) rate = n.rate_percent;
  }

  const uint32_t man = At<uint32_t>(man_cell);
  const int place = pes::CallFromPesFrame<int>(s, pes_fn_1408C50A0, call_team(side.side) + kTeamSheet,
                                               uint32_t(IsPlayer(man) ? man % kTeamSize : 0), 3);
  const uint32_t target = At<uint32_t>(target_cell);
  if (uint32_t(opponents * kTeamSize + place) == target && n.rate_facing_place > rate) rate = n.rate_facing_place;
  if (told(kInstructionMan, target) && n.rate_percent > rate) rate = n.rate_percent;

  // The more the side attacks, the farther they follow.
  const float level = float(attack);
  float keen;
  if (At<int32_t>(match + kMatchPlay) == kInPlay)
    keen = n.rate_keen_from >= level ? 0.0f : level >= n.rate_keen_full ? 1.0f : (level - n.rate_keen_from) * 0.5f;
  else
    keen = n.rate_keen_from >= level ? 0.0f : level >= n.rate_keen_stopped ? 1.0f : level - n.rate_keen_from;
  rate += keen * n.rate_percent * (n.rate_percent - rate) / n.rate_percent;
  cell = rate;
  const uint32_t now_man = At<uint32_t>(man_cell);
  const uint32_t marked = At<uint32_t>(team + kTeamMarks + 4 * uint64_t(IsPlayer(now_man) ? now_man % kTeamSize : 0));
  if (marked == At<uint32_t>(team + kTeamSpecial) && n.rate_percent > rate) cell = rate = n.rate_percent;
  if (told(kInstructionMarkTight, kNoMan)) {
    const float f = float(forward), beyond = f * At<Vec3>(his + kMotionPosition).x - f * line;
    float by_line = Between(beyond, n.rate_line_from, 0.0f, n.rate_tight_end, n.rate_tight_gone);
    if (danger) by_line = 1;
    by_line *= n.rate_percent;
    if (by_line > rate) cell = rate = by_line;
  }

  const int restart = At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchRestart);
  if (restart != 0 && restart != kAdvantage) {
    if (restart == kThrowIn) {
      RateAtAThrowIn(s, side, target_cell, cell);
      rate = cell;
    } else if (restart == kFreeKick) {
      RateAtAFreeKick(s, side, At<uint32_t>(man_cell), At<uint32_t>(target_cell), cell);
      rate = cell;
    } else if (restart == kCorner) {  // a man near something the analysis ranks is followed
      const uint32_t him = At<uint32_t>(target_cell);
      float squared = 0;
      if (IsPlayer(him)) {
        const uint64_t lists = At<uint64_t>(teams + kTeamsAnalysis);
        const uint64_t base = him < uint32_t(kTeamSize) ? 0 : kTeamSize;
        squared = At<float>(lists + kRanks + 8 * (At<uint8_t>(lists + kRankOfMan + him) + base));
      }
      const float near = Fall(std::sqrt(squared), n.rate_corner_near, n.rate_corner_far) * n.rate_percent;
      if (!(rate > near)) rate = near;
    }
    if (pes::CallFromPesFrame<bool>(s, pes_fn_140A64260, teams, At<uint32_t>(target_cell)) && !(rate > n.rate_humans_man))
      rate = n.rate_humans_man;  // a human plays him
  }

  const uint64_t of_level = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A40BD0, call_team(side.side), AddressOf(cell));
  const float cap = pes::CallFromPesFrame<float>(s, pes_fn_140A603C0, of_level, kLevelCap);
  if (rate > cap) rate = cap;
  if (rate > n.rate_percent) rate = n.rate_percent;
  return rate;
}

}  // namespace pes::mark_place
