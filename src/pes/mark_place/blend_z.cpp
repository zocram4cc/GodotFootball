// 0x1406276B0: how far across the pitch he follows the place against his man. `z` goes in as the place in his formation and comes out as that
// moved toward the place against his man by the rate; `x`, out of the blend along the pitch, may be drawn back for a man beyond him. The numbers
// are in numbers.hpp. The arithmetic keeps PES's order of operations, so the results are the same bit for bit.
#include <algorithm>
#include <cmath>

#include "numbers.hpp"
#include "place.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(14124DAD0) X(141E532D0) X(141E532E0) X(140A71500) X(140A72E70) X(140A627E0)       \
  X(140A6E320) X(140A3E190) X(140A74EC0) X(1408C50A0) X(140A63950) X(14062C400) X(140622A80)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::mark_place {

using namespace pes::carrier;
using namespace pes::defence;
using marking::Marking;
using marking::Side;

namespace {

constexpr uint64_t kBallAhead = 0x2482C, kOwnLine = 0x44, kOwnLineBytes = 0x14;  // of the analysis
constexpr uint64_t kDepthListBytes = 0x58, kDeepest = 8, kSecondDeepest = 0x10;  // of a side's list of its men by depth
constexpr uint64_t kTeamLines = 0x87D0, kTeamSheet = 0x8E08;                     // of the team as ordered and the match's team
constexpr uint64_t kTeamSpecial = 0xB8D0, kTeamNoRetreat = 0xC12A, kTeamMainMan = 0x78;
constexpr uint64_t kGoalAreaHalf = 0x14, kBoxLine = 0x18, kBoxHalf = 0x1C, kSpotLine = 0x20;  // of the field
constexpr uint64_t kMotionVelocity = 0x574;
constexpr uint64_t kMotionFramesIn = 0x1A, kMotionContactFrame = 0x1C;  // of what the body does
constexpr uint64_t kEventRestart = 0x1C, kEventWay = 0x40;
constexpr uint64_t kGiftsAcross = 0x15;  // the same ability the looks use (OPEN which)
constexpr uint32_t kBoxBit = 12;         // of 0x140A72E70's answer: the ball is where a cross comes from (INF)
constexpr int kActionOfDelivery = 7;     // an action of the man on the ball (OPEN)
constexpr int kEventOfARestart = 3, kCorner = 4, kFreeKick = 5;
constexpr int kFrontLine = 2;
constexpr int kInstructionMarkTight = 12, kInstructionMan = 14;
constexpr uint32_t kNoMan = 255;

const Numbers& n = kPes;

float Sign(float x) { return 0.0f > x ? -1.0f : 1.0f; }
float Ramp(float x, float at_zero, float at_one) {  // 0 up to at_zero, 1 from at_one on
  if (at_zero >= x) return 0;
  return x >= at_one ? 1.0f : (x - at_zero) / (at_one - at_zero);
}
float Fall(float x, float at_one, float at_zero) {  // 1 up to at_one, 0 from at_zero on
  if (at_one >= x) return 1;
  return x >= at_zero ? 0.0f : (x - at_zero) / -(at_zero - at_one);
}

// The facts the step across is worked out from.
struct Across {
  PesState& s;
  const Side& side;
  uint64_t team, teams, analysis, field, match, events;
  uint32_t man, target;
  int k, opponents;
  uint8_t forward;
  float f;                  // toward their goal along x
  Vec3 mine;                // where he is
  float his_x, his_z;       // where his man will be
  bool ball_to_be_played;   // near our box the ball is about to come

  const Vec3& Ball() const { return At<Vec3>(analysis + kBallAhead); }
  uint64_t CallTeam(int which) const { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), which); }
  uint64_t Body(uint32_t m) const { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), m); }
  bool Told(int instruction, uint32_t about) const {
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, teams, side.side, instruction, about);
  }
  uint32_t NthDeepest(uint64_t at) const {  // of our men, as the analysis lists them
    const uint64_t list = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A71500, analysis, int(forward));
    return At<uint32_t>(list + (side.side < 2 ? kDepthListBytes * uint64_t(side.side) + at : 0));
  }
};

// Whether he may be drawn beside his man at all: not when, his man in our box, the ball is about to come in there. Notes that it is.
bool FreeToStepAcross(Across& a) {
  bool free = true;
  if (At<float>(a.field + kBoxHalf) > std::fabs(a.his_z) && -At<float>(a.field + kBoxLine) > a.f * a.his_x) {
    const uint32_t zone =
        pes::CallFromPesFrame<uint32_t>(a.s, pes_fn_140A72E70, a.field, a.Ball().x, a.Ball().z, AddressOf(a.forward));
    if (zone >> kBoxBit & 1 && At<uint8_t>(a.CallTeam(a.side.side) + kTeamNoRetreat) == 0) {
      uint32_t carrier = pes::CallFromPesFrame<uint32_t>(a.s, pes_fn_140A627E0, a.teams, 0);
      if (!IsPlayer(carrier)) carrier = At<uint32_t>(a.CallTeam(a.opponents) + kTeamMainMan);
      if (IsPlayer(carrier)) {
        const uint64_t does = pes::CallFromPesFrame<uint64_t>(a.s, pes_fn_140A48910, Main(), carrier);
        if (pes::CallFromPesFrame<bool>(a.s, pes_fn_140A6E320, int(At<int8_t>(does + 1))) &&
            At<uint16_t>(does + kMotionFramesIn) < At<uint16_t>(does + kMotionContactFrame))
          a.ball_to_be_played = true;
        if (At<int32_t>(a.Body(carrier) + kMotionAction) == kActionOfDelivery) a.ball_to_be_played = true;
        if (a.ball_to_be_played) free = false;
      }
    }
    const uint64_t event = pes::CallFromPesFrame<uint64_t>(a.s, pes_fn_140A3E190, a.events, 0);
    const int kind = At<int32_t>(event);
    if (kind == kEventOfARestart) {
      const int restart = At<int32_t>(event + kEventRestart);
      if (uint32_t(At<int32_t>(event + kEventWay) - 3) <= 1 || restart == kCorner || restart == kFreeKick) free = false;
    }
  }
  return free;
}

// Metres across toward his man that he may go: 2, more for the man singled out, when he is told to, or when there is danger far from our line.
float RoomAcross(Across& a, float upfield, float near_ball, float line, float ball_depth, bool danger, float& wide) {
  float room = n.across_least;
  if (At<uint32_t>(a.team + kTeamMarks + 4 * a.k) == At<uint32_t>(a.team + kTeamSpecial))  // place 0 for one who is no player, as PES
    room = n.across_special;
  float near_line = Fall(ball_depth, a.f * line + n.line_near, a.f * line + n.line_far);
  if (a.Told(kInstructionMarkTight, kNoMan)) {
    const float depth = a.f * a.Ball().x, deep = a.f * line;
    near_line = Fall(depth, deep + n.tight_line_near, deep + n.line_near);
  }
  const float in = n.wide_margin_by_line * near_line, half = At<float>(a.field + kBoxHalf);
  wide = Ramp(std::fabs(a.his_z), half - in, half + n.wide_margin_by_line - in);
  const float far = 1.0f - near_line;
  wide += far * n.percent * (1.0f - wide) / n.percent;
  if (!danger) {
    if (a.Told(kInstructionMan, a.target)) room += upfield * n.told_room * n.told_room_share;
  } else if (!a.ball_to_be_played) {
    room += far * n.danger_room * near_ball * wide;
  }
  return room;
}

// Our last man, the ball past him: the farther the next man is from him, the more he may step across.
void RoomForTheLastMan(Across& a, uint32_t deepest, float near_ball, float& room) {
  if (deepest != a.man || !(a.f * a.Ball().x > a.f * a.mine.x)) return;
  const uint32_t next = a.NthDeepest(kSecondDeepest);
  if (!IsPlayer(next)) return;
  const float gap = std::fabs(a.mine.x - At<Vec3>(a.Body(next) + kMotionPosition).x);
  room += Ramp(gap, n.cover_near, n.cover_far) * n.cover_room * near_ball;
}

}  // namespace

void BlendAcross(PesState& s, Marking& marking, const Side& side, uint64_t team, uint32_t man, uint64_t target_cell, float rate, float z,
                 float& x_cell, float& z_cell, bool danger) {
  Across a{.s = s, .side = side, .team = team};
  a.man = man;
  a.k = IsPlayer(man) ? int(man % kTeamSize) : 0;
  const int line = At<int32_t>(team + kTeamLines + 8 * a.k);
  a.mine = At<Vec3>(a.Body(man) + kMotionPosition);
  a.forward = At<uint8_t>(team + kTeamForward);
  a.f = float(int8_t(a.forward));
  a.teams = side.teams;
  a.analysis = At<uint64_t>(a.teams + kTeamsAnalysis);
  const float frames = float(uint32_t(int64_t(pes::CallFromPesFrame<float>(s, pes_fn_141E532D0) * n.look_across_ahead + 0.5f)));
  a.target = At<uint32_t>(target_cell);
  const uint64_t his = a.Body(a.target);
  const Vec3 &at = At<Vec3>(his + kMotionPosition), &runs = At<Vec3>(his + kMotionVelocity);
  a.his_x = frames * runs.x + at.x;
  a.his_z = frames * runs.z + at.z;
  a.field = At<uint64_t>(Main() + kMainField);
  const uint32_t deepest = a.NthDeepest(kDeepest);
  a.opponents = side.side <= 1 ? side.side == 0 : 0;
  a.CallTeam(side.side);
  a.events = At<uint64_t>(a.teams + kTeamsBallEvents);
  bool free = FreeToStepAcross(a);
  a.match = At<uint64_t>(Main() + kMainMatch);
  bool follows = At<int32_t>(a.match + kMatchPlay) == kInPlay && free;
  if (pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A74EC0, a.events, At<uint64_t>(Main() + kMainMatch)) <
          uint32_t(pes::CallFromPesFrame<int>(s, pes_fn_141E532E0)) << 2 &&
      line == kFrontLine)
    follows = false;

  // A man whose place in the sheet faces his man's needs none of this.
  const int place = pes::CallFromPesFrame<int>(s, pes_fn_1408C50A0, a.CallTeam(side.side) + kTeamSheet, uint32_t(a.k), 3);
  if (uint32_t(a.opponents * kTeamSize + place) != At<uint32_t>(target_cell) && follows) {
    const float x_was = x_cell;
    const float own_line = At<float>(a.analysis + kOwnLine + kOwnLineBytes * side.side);
    const float box = At<float>(a.field + kBoxLine), ball_depth = a.Ball().x * a.f;
    const float upfield = Ramp(ball_depth, n.ball_out_of_box - box, n.ball_well_out - box);
    const float dz = a.Ball().z - a.his_z, dx = a.Ball().x - a.his_x;
    const float near_ball = Fall(std::sqrt(dz * dz + dx * dx), n.ball_near, n.ball_far_off);
    const float gap = std::fabs(z - z_cell);
    float wide;
    float room = RoomAcross(a, upfield, near_ball, own_line, ball_depth, danger, wide);
    RoomForTheLastMan(a, deepest, near_ball, room);

    // Deep by our goal with the ball wide: more across.
    if (n.deep_margin - At<float>(a.field + kBoxLine) > a.f * a.mine.x && upfield == 0.0f) {
      const float wide_ball = Ramp(std::fabs(a.Ball().z), At<float>(a.field + kGoalAreaHalf), At<float>(a.field + kBoxHalf));
      room += (1.0f - wide) * (wide_ball * n.wide_ball_room);
    }
    const float beyond = Ramp(a.f * a.his_x - a.f * x_cell, n.beyond_from, n.beyond_full);
    room += (n.across_least - room) * (beyond * n.percent) / n.percent;
    if (pes::CallFromPesFrame<bool>(s, pes_fn_14062C400, a.teams, At<uint32_t>(target_cell))) room = n.restart_room;
    const float toward = Sign(z - z_cell);
    const float level = Fall(a.f * a.his_x, a.f * a.mine.x + n.level_near, a.f * a.mine.x + n.level_far);
    room = std::min(gap, room);  // here and for of_him the operands stand as in PES's minss and maxss, which hand back the second for a NaN
    const bool told = a.Told(kInstructionMan, At<uint32_t>(target_cell));
    const bool special = (uint32_t(a.k) < uint32_t(kTeamSize) && IsPlayer(man) ? At<uint32_t>(team + kTeamMarks + 4 * a.k)
                                                                              : At<uint32_t>(team + kTeamMarks)) ==
                         At<uint32_t>(team + kTeamSpecial);
    const float of_him = told || special ? std::max(level, upfield) : level;
    const float across = (toward * room + z_cell - z_cell) * (of_him * n.percent) / n.percent + z_cell;

    // The place across having moved far from where he was sent, he drops goal side by how far upfield the ball is.
    const float moved = Ramp(std::fabs(across - z), n.moved_from, n.moved_full);
    const float out = Ramp(a.f * a.Ball().x, -At<float>(a.field + kSpotLine), n.ball_upfield - At<float>(a.field + kBoxLine));
    const float level_again = Fall(a.f * a.his_x, a.f * a.mine.x + n.level_near, a.f * a.mine.x + n.level_far);
    x_cell = x_was - moved * n.drop_goal_side * out * level_again * a.f;
    z = across;

    uint32_t man_cell = man;
    const float formation = pes::CallFromPesFrame<float>(s, pes_fn_140622A80, AddressOf(marking), AddressOf(side), team, AddressOf(man_cell),
                                                         marking.back_line_x);
    if (a.f * formation > a.f * x_cell) x_cell = formation;
  }

  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  if (At<int32_t>(match + kMatchPlay) == kInPlay) {
    const uint64_t player = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), man);
    const float ability = float(At<uint8_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, player) + kGiftsAcross));
    const float weak = Fall(ability, n.across_ability_low, n.across_ability_high);
    const float moved = (1.0f - weak * n.across_weak_share) * rate * (z - z_cell) / n.percent + z_cell;
    z_cell = moved;
    if (danger) {  // in danger, and far from the place across: goal side by up to 3 m
      const float away = Ramp(std::fabs(a.mine.z - moved), n.away_from, n.away_full);
      x_cell = x_cell - a.f * away * n.away_drop;
    }
  } else {
    z_cell = (z - z_cell) * rate / n.percent + z_cell;
  }
}

}  // namespace pes::mark_place
