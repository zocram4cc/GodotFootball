// 0x140625E00: how far along the pitch he follows the place against his man. The answer is that place's x, held between two depths the formation
// allows: one by what the side is doing (`bound`), one from 0x140622A80 (still translated) blended by the rate (`other`). The numbers are in
// numbers.hpp. The arithmetic keeps PES's order of operations, so the results are the same bit for bit.
#include <algorithm>
#include <cmath>

#include "numbers.hpp"
#include "place.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(140A64260) X(1423E7FD0) X(140A43180) X(14234E8E0) X(140A3E190) X(140A63950) X(140622A80) X(140625A70)        \
  X(140A62180) X(140439EF0) X(140A62780) X(140A92D40) X(14043A0A0) X(1408C50A0) X(141E532D0) X(140A40BD0) X(140A60340) X(140A71500)       \
  X(140A72E70) X(140A51D50) X(140A533A0)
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

constexpr uint64_t kBallAhead = 0x2482C;  // of the analysis
constexpr uint64_t kTeamRoles = 0x4C00, kTeamLines = 0x87D0, kTeamSheet = 0x8E08, kTeamStaysUp = 0x4B48;  // of the match's team
constexpr uint64_t kTeamLineDepth = 0x875C, kTeamAttackLevel = 0xB8A4, kTeamNoRetreat = 0xC12A;
constexpr uint64_t kTeamPressTimerOn = 0xA53C, kTeamPressTimer = 0xA544, kTeamCushion = 0xB8C4, kTeamSpecial = 0xB8D0;  // as ordered
constexpr uint64_t kMatchRestartSide = 0x1558, kMatchSpot = 0x155C, kMatchRestartStep = 0x11D4, kMatchGoalKickStep = 0x14C4;
constexpr uint64_t kMainMode = 0x3B0;
constexpr uint64_t kHalfLength = 0x00, kGoalAreaLine = 0x10, kBoxLine = 0x18, kBoxHalf = 0x1C, kSpotLine = 0x20;  // of the field
constexpr uint64_t kEventRestart = 0x1C;
constexpr int kInstructionOwnLine = 11, kInstructionMarkTight = 12, kInstructionHold = 13, kInstructionMan = 14;
constexpr int kTeamPressuring = 6;
constexpr int kModeNamingHim = 2;
constexpr int kThrowIn = 2, kGoalKick = 3, kCorner = 4, kFreeKick = 5;
constexpr int kBackLine = 0, kMiddleLine = 1, kFrontLine = 2;  // of the shape's lines
constexpr int kCentreBack = 1, kFullBack = 2, kFirstMidfielder = 3, kFirstForward = 7;  // role.hpp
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

struct Blend {
  PesState& s;
  const Side& side;
  uint64_t team, our_team, teams, match, events, analysis, body_pos;
  uint32_t man;
  int k, role, line, restart;
  int8_t forward_cell;  // PES hands its address to 0x140A72E70
  Vec3 ball;            // where the ball will be; read again where PES reads it again

  float F() const { return float(forward_cell); }
  const Vec3& Ball() const { return At<Vec3>(analysis + kBallAhead); }
  const Vec3& Body() const { return At<Vec3>(body_pos); }
  uint32_t Mark() const { return uint32_t(k) < uint32_t(kTeamSize) ? At<uint32_t>(team + kTeamMarks + 4 * k) : kNoMan; }
  bool MarksTheSpecialMan() const { return Mark() == At<uint32_t>(team + kTeamSpecial); }
  int TeamIndex() const { return int(man >= uint32_t(kTeamSize) && man < 22); }
  bool Pressuring() const {
    return pes::CallFromPesFrame<int>(s, pes_fn_140A62180, teams, TeamIndex(), kTeamPressuring) != 0;
  }
  bool Told(int instruction, uint32_t about) const {
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, teams, side.side, instruction, about);
  }
  float BackLine() const { return pes::CallFromPesFrame<float>(s, pes_fn_140625A70, AddressOf(side)); }
  uint32_t Frames(float seconds) const {
    return uint32_t(int64_t(pes::CallFromPesFrame<float>(s, pes_fn_141E532D0) * seconds + 0.5f));
  }
  // How far the way from the ball to `to` is turned from the way to our goal.
  float TurnedFromOurGoal(uint64_t to) const {
    const uint64_t from = analysis + kBallAhead;
    const float toward = pes::CallFromPesFrame<float>(s, pes_fn_140439EF0, from, to);
    float goal[4] = {};
    pes::CallFromPesFrame(s, pes_fn_140A62780, AddressOf(goal), teams, side.side);
    const Vec3& ball_now = At<Vec3>(from);
    float degrees = 0;
    if (!(goal[2] == ball_now.z && goal[0] == ball_now.x)) {
      degrees = pes::CallFromPesFrame<float>(s, pes_fn_140A92D40, goal[0] - ball_now.x, goal[2] - ball_now.z);
      if (0.0f > degrees) degrees += 6.2831854820251465f;
      degrees *= 57.2957763671875f;
    }
    return std::fabs(pes::CallFromPesFrame<float>(s, pes_fn_14043A0A0, toward, degrees));
  }
};

// How far goal side of the ball's side of him a back may be drawn, metres: by his role, and where the ball is.
float Reach(Blend& b, uint64_t ahead, float far_ball, bool mark_tight, float place_z) {
  const float upfield = far_ball * n.reach_upfield;
  float by_role = upfield;
  if (b.role == kCentreBack) {
    float most;
    if (b.Pressuring()) {
      most = n.centre_pressing;
    } else {
      const float open = Fall(b.TurnedFromOurGoal(ahead), n.turned_little, n.turned_much);
      const float depth = b.F() * b.Ball().x - b.BackLine() * b.F();
      most = Ramp(depth, n.centre_ball_near, n.centre_ball_far) * open;
      most = most + most + n.centre_pressing;
    }
    const Vec3 &mine = b.Body(), &his = At<Vec3>(ahead);
    const float dz = mine.z - his.z, dx = mine.x - his.x;
    const float near = Fall(std::sqrt(dz * dz + dx * dx), n.centre_man_near, n.centre_man_far);
    by_role = near * n.percent * most / n.percent;
  } else if (b.line == kBackLine || b.man == At<uint32_t>(b.our_team + kTeamStaysUp)) {
    const float box = At<float>(At<uint64_t>(Main() + kMainField) + kBoxHalf);
    if (Sign(b.Ball().z) == Sign(place_z) && std::fabs(place_z) > box) {  // wide on the ball's side
      by_role = std::min(upfield, n.wide_reach);
    } else if (b.Pressuring()) {
      by_role = n.full_pressing;
    } else {
      const float open = Fall(b.TurnedFromOurGoal(ahead), n.full_turned_little, n.full_turned_much);
      const float depth = b.F() * At<Vec3>(ahead).x - b.BackLine() * b.F();
      by_role = Fall(depth, n.full_man_near, n.full_man_far) * open + n.full_base;
    }
  }
  // Here and below the operands of min and max stand as in PES's minss and maxss: with a value that is no number the second one wins there.
  return std::min(by_role, mark_tight ? n.tight_reach : n.most_reach);
}

}  // namespace

float BlendAlong(PesState& s, Marking& marking, const Side& side, uint64_t team, uint32_t man, uint64_t ahead, float rate, bool flag,
                 uint64_t flag_cell, float spot, float place_x, float place_z) {
  Blend b{.s = s, .side = side, .team = team};
  b.man = man;
  b.teams = side.teams;
  b.forward_cell = At<int8_t>(team + kTeamForward);
  b.our_team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side.side);
  b.k = IsPlayer(man) ? int(man % kTeamSize) : 0;
  b.role = At<int32_t>(b.our_team + kTeamRoles + 4 * b.k);
  b.line = At<int32_t>(b.our_team + kTeamLines + 8 * b.k);
  b.analysis = At<uint64_t>(b.teams + kTeamsAnalysis);
  b.body_pos = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man) + kMotionPosition;
  b.match = At<uint64_t>(Main() + kMainMatch);
  b.restart = At<int32_t>(b.match + kMatchPlay) == kInPlay ? 0 : At<int32_t>(b.match + kMatchRestart);
  const bool humans_man = pes::CallFromPesFrame<bool>(s, pes_fn_140A64260, b.teams, b.Mark());  // a human plays him
  bool held_by_mode = false;
  if (const uint64_t mode = At<uint64_t>(Main() + kMainMode); mode != 0)
    held_by_mode = pes::CallFromPesFrame<bool>(s, pes_fn_1423E7FD0, mode) && pes::CallFromPesFrame<bool>(s, pes_fn_140A43180, mode, man) &&
                   pes::CallFromPesFrame<int>(s, pes_fn_14234E8E0, mode) == kModeNamingHim;
  b.events = At<uint64_t>(b.teams + kTeamsBallEvents);
  const uint64_t event = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, b.events, 0);
  const bool press = At<uint8_t>(team + kTeamPressTimerOn) != 0;
  const uint8_t attack = At<uint8_t>(team + kTeamAttackLevel);
  const bool told_man = b.Told(kInstructionMan, b.Mark());
  const bool own_line = b.Told(kInstructionOwnLine, kNoMan);
  const bool mark_tight = b.Told(kInstructionMarkTight, kNoMan);
  const bool hold = b.Told(kInstructionHold, kNoMan);
  const bool no_retreat = At<uint8_t>(b.our_team + kTeamNoRetreat) != 0;
  uint32_t man_cell = man;

  float bound = spot, other = spot;  // the two depths the place is held between
  const auto formation_depth = [&] {
    return pes::CallFromPesFrame<float>(s, pes_fn_140622A80, AddressOf(marking), AddressOf(side), team, AddressOf(man_cell),
                                        marking.back_line_x);
  };
  const auto by_rate = [&](float depth) { return (depth - place_x) * rate / n.percent + place_x; };
  const auto throw_in = [&] {  // behind the throw, not beyond the side's line
    const float f = b.F();
    const uint64_t field = At<uint64_t>(Main() + kMainField);
    float x = At<float>(b.match + kMatchSpot) - f * n.throw_in_behind;
    if (std::fabs(x) > At<float>(field + kHalfLength)) x = Sign(x) * At<float>(field + kHalfLength);
    const float deep = At<float>(b.our_team + kTeamLineDepth);
    if (x * f > deep) x = deep * f;
    if (f * x > f * other) other = x;
    bound = b.line == kBackLine ? f * n.throw_in_back + place_x : f * n.throw_in_other + place_x;
  };

  if (flag && b.restart != kGoalKick) {  // the ball past the line
    other = formation_depth();
    if (b.line == kFrontLine) {
      bound = by_rate(spot);
      other = by_rate(other);
      if (b.restart == kFreeKick) {
        if (b.F() * other > b.F() * bound) bound = other;
      } else if (b.restart == kThrowIn) {
        throw_in();
      }
    } else {
      b.BackLine();  // PES asks twice and reads neither
      b.BackLine();
      const float depth = b.F() * b.Ball().x - b.BackLine() * b.F();
      const float far_ball = Ramp(depth, n.reach_ball_near, n.reach_ball_far);
      bound = Reach(b, ahead, far_ball, mark_tight, place_z);
      const int opposite =
          pes::CallFromPesFrame<int>(s, pes_fn_1408C50A0, b.our_team + kTeamSheet, IsPlayer(man) ? man % kTeamSize : 0, 3);
      if (IsPlayer(uint32_t((side.side <= 1 ? side.side == 0 : 0) * kTeamSize + opposite))) bound = n.opposite_reach;

      if (press && b.line != kBackLine && b.F() * b.Ball().x > b.F() * b.Body().x + n.press_ball_ahead) {  // pressing pushes him up
        float far = Ramp(b.F() * b.Ball().x - b.BackLine() * b.F(), n.press_near, n.press_far);
        const uint32_t timer = At<uint32_t>(team + kTeamPressTimer);
        const float full = float(b.Frames(n.press_full)), from = float(b.Frames(n.press_from)), now = float(timer);
        float pressed = !(from < now) ? 0.0f : !(now < full) ? 1.0f : (now - from) / (full - from);
        if (attack == n.all_out_level) {
          pressed = 1;
          far = Ramp(b.F() * b.Ball().x - b.BackLine() * b.F(), n.all_out_near, n.all_out_far);
        }
        bound = std::max(bound, pressed * far * n.press_push);
      }
      if (At<int32_t>(b.our_team + kTeamAttackLevel) >= n.attack_level_high) {  // an attacking side leaves its men higher
        const float keen = Ramp(float(attack), n.keen_from, n.keen_full);
        if (b.line != kBackLine)
          bound += keen * far_ball * n.reach_upfield;
        else if (b.role == kFullBack)
          bound += far_ball * n.full_back_up;
      }
      if (hold) bound = b.line != kBackLine ? n.press_push : b.role == kCentreBack ? n.least_room : n.full_back_room;
      if (b.MarksTheSpecialMan()) {
        if (b.line != kBackLine)
          bound = n.press_push;
        else
          bound += b.role == kCentreBack ? n.special_centre_more : n.special_full_more;
      }
      if (told_man) {
        if (b.line != kBackLine)
          bound = n.man_reach;
        else
          bound += b.role == kCentreBack ? n.least_room : n.full_back_room;
      } else if (own_line) {
        bound = n.own_line_reach;
      }

      if (At<int32_t>(b.match + kMatchPlay) != kInPlay) {
        other = by_rate(other);
        if (b.restart == kFreeKick && At<int32_t>(b.match + kMatchRestartSide) != side.side && At<int32_t>(b.match + kMatchRestartStep) != 2)
          bound = std::min(n.own_line_reach, bound);
        bound = b.F() * bound + place_x;
        if (b.restart == kThrowIn) throw_in();
      } else {
        float near_limit = place_x;  // the depth nobody of the line goes beyond (the middle line: his place)
        const uint64_t field = At<uint64_t>(Main() + kMainField);
        if (b.line == kBackLine) {
          float line_x = b.BackLine();
          near_limit = line_x;  // the last line starts from the back line, not from his place
          const float f = b.F(), ball_x = b.Ball().x, box = -At<float>(field + kBoxLine), ball_depth = ball_x * f;
          const float behind_ball = std::min(box, ball_depth - n.behind_ball);
          if (no_retreat) {
            line_x *= f;
            if (behind_ball > line_x) near_limit = behind_ball * f;
          }
          const float mark = -At<float>(field + kSpotLine);
          const float deep = mark >= ball_depth ? 0.0f : ball_depth >= box ? 1.0f : (ball_depth - mark) / (box - mark);
          if (!no_retreat && near_limit * f > ball_depth - n.ball_margin - deep * n.goal_side_of_ball)
            near_limit = ball_x - n.ball_margin - deep * f * n.goal_side_of_ball;
        } else if (b.line == kMiddleLine) {
          const float line_depth = At<float>(b.our_team + kTeamLineDepth), f = b.F();
          const float line_x = b.BackLine() * f;
          float limit = std::min(line_x, f * b.Ball().x - n.goal_side_of_ball);
          if (no_retreat) {
            const float back_line = b.BackLine(), box = -At<float>(field + kBoxLine);
            if (box > back_line * b.F()) limit = box;
          }
          const uint64_t of_level = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A40BD0, b.our_team, flag_cell);
          if (pes::CallFromPesFrame<int>(s, pes_fn_140A60340, of_level) > 2) {
            const uint64_t list = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A71500, b.analysis, int(uint8_t(b.forward_cell)));
            if (At<uint32_t>(list + (b.man >= uint32_t(kTeamSize) && b.man < 22 ? 0x60 : 8)) != man && !no_retreat)
              near_limit = place_x - (line_depth - limit) * b.F();
          }
        }
        const float ball_x = b.Ball().x, f = b.F();
        float push = ball_x;  // the depth the line is drawn to
        bound = bound * f + near_limit;
        push -= f * n.goal_side_of_ball;
        if (b.line == kBackLine) push = ball_x - f * n.back_behind_ball;
        pes::CallFromPesFrame(s, pes_fn_140A72E70, field, ball_x, b.Ball().z, AddressOf(b.forward_cell));

        if (told_man) {  // toward the ball's depth by how far the ball is from him
          const Vec3 &at = b.Ball(), &mine = b.Body();
          float to = at.x;
          const float dz = at.z - mine.z, dx = to - mine.x, distance = std::sqrt(dz * dz + dx * dx);
          float share = n.told_near >= distance    ? 0.0f
                        : distance >= n.told_far ? 1.0f
                                                 : (distance - n.told_near) / n.told_span;
          const float f_now = b.F();
          if (b.line != kBackLine) {
            to -= f_now;
            share = Ramp(distance, n.told_line_near, n.told_span);
          } else {
            to -= f_now * n.told_back;
          }
          share *= n.percent;
          if (b.MarksTheSpecialMan()) share = n.percent;
          if (pes::CallFromPesFrame<bool>(s, pes_fn_140A51D50, b.teams, int(side.side <= 1 ? side.side == 0 : 0))) share = 0;
          if (to * b.F() > push * b.F()) push += (to - push) * share / n.percent;
        } else if (hold || b.MarksTheSpecialMan()) {
          const Vec3 &at = b.Ball(), &mine = b.Body();
          const float ball_now = at.x, dz = at.z - mine.z, dx = ball_now - mine.x, distance = std::sqrt(dz * dz + dx * dx);
          float share = Ramp(distance, n.held_near, n.held_far), to;
          const float f_now = b.F();
          if (b.line != kBackLine) {
            share = Ramp(distance, n.held_line_near, n.told_far);
            to = f_now + f_now + ball_now;
          } else {
            to = ball_now - (f_now + f_now);
          }
          share *= n.percent;
          if (b.MarksTheSpecialMan()) share = n.percent;
          if (pes::CallFromPesFrame<bool>(s, pes_fn_140A51D50, b.teams, int(side.side <= 1 ? side.side == 0 : 0))) share = 0;
          push += (to - push) * share / n.percent;
        } else if (press) {
          push = b.Ball().x;
        }

        if (own_line) {
          const Vec3& at = b.Ball();
          if (std::fabs(at.z) > At<float>(field + kBoxHalf) - n.wide_margin) {
            const float depth = push * b.F();
            if (-At<float>(field + kSpotLine) > depth && at.x * b.F() + n.ball_margin > depth) push = b.F() + b.F() + at.x;
          }
        }
        if (near_limit * b.F() > push * b.F()) push = near_limit;
        if (b.F() * bound > push * b.F()) bound = push;
        if (no_retreat && near_limit * b.F() > b.F() * other) {
          if (b.line == kBackLine || At<uint8_t>(b.our_team + kTeamCushion + (IsPlayer(man) ? man % kTeamSize : 0)) == 0) other = near_limit;
        }
        if (b.role == kCentreBack && b.F() * bound > n.behind_limit && (!hold || n.behind_limit > b.F() * b.Body().x))
          bound = b.F() * n.behind_limit;
        other = (other - near_limit) * rate / n.percent + near_limit;
        if (b.restart == kThrowIn) throw_in();
      }
    }
  } else if (!held_by_mode && !pes::CallFromPesFrame<bool>(s, pes_fn_140A533A0, b.teams, 0) && At<int32_t>(event + kEventRestart) != kCorner) {
    other = formation_depth();
    bound = b.F() * other > b.F() * spot ? other : spot;
    if (b.line == kBackLine) {
      float line = At<float>(b.our_team + kTeamLineDepth), depth = line * b.F();
      if (line > b.BackLine() * b.F()) depth = b.BackLine();
      const uint64_t field = At<uint64_t>(Main() + kMainField);
      const float deepest = (At<float>(field + kSpotLine) + At<float>(field + kGoalAreaLine)) * -0.5f, f = b.F();
      if (deepest > depth * f) depth = deepest * f;
      const float ahead_of_line = depth + (humans_man ? f * n.ahead_of_human : f * n.settled_ahead);
      if (humans_man && b.restart == kGoalKick) {
        bound = ahead_of_line;
      } else {
        const float ball_x = b.Ball().x;
        float low = ball_x - f * n.under_ball;
        if (told_man || At<int32_t>(b.our_team + kTeamAttackLevel) >= n.attack_level_high) low = ball_x - f * n.settled_ahead;
        if (depth * f > low * f) low = depth;
        bound = ahead_of_line * f > low * f ? low : ahead_of_line;
      }
    } else if (b.line != kFrontLine) {
      if (!humans_man) {
        const float f = b.F();
        if (f * bound > f * place_x + n.settled_ahead) bound = f * n.settled_ahead + place_x;
      }
    }
    if (!humans_man && b.restart == kGoalKick && b.role >= kFirstMidfielder) {  // at a goal kick he comes out to meet it
      const float out = b.F() * n.kick_out;
      bound = out + place_x;
      if (b.role >= kFirstForward || attack >= n.attack_level_high) {
        if (At<int32_t>(b.match + kMatchRestart) == kGoalKick && At<int32_t>(b.match + kMatchGoalKickStep) == 1 &&
            b.F() * spot > b.F() * bound)
          bound = spot;
        other = At<Vec3>(ahead).x - out;
      }
    }
  }

  if (At<int32_t>(b.match + kMatchPlay) != kInPlay) {
    if (b.restart == kGoalKick && -n.kick_line > b.F() * other) other = b.F() * -n.kick_line;
    const float f = b.F(), mark = At<float>(At<uint64_t>(Main() + kMainField) + kSpotLine);
    if (-mark > f * bound) bound = -(mark * f);
    if (f * other > f * bound) bound = other;
  }
  const float low = other > bound ? bound : other, high = other > bound ? other : bound;
  if (spot > high) return high;
  return std::max(spot, low);
}

}  // namespace pes::mark_place
