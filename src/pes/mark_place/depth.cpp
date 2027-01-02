// 0x140622A80: the depth the formation lets him have, which the blends hold him to; 0x140625A70: the depth of our last line as it stands;
// 0x140625B60: a corner or free kick just taken; 0x1406228E0: where a marker stands when his man takes a corner. The numbers are in numbers.hpp.
// UNPROVEN: not built, not compared.
#include <algorithm>
#include <cmath>

#include "numbers.hpp"
#include "place.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(140A48910) X(141E532D0) X(140A71500) X(140A63950) X(140A627E0) X(140439E50) X(140A6E320) X(140A6E050)       \
  X(140479470) X(1405A4830) X(140510A70) X(140A533A0) X(140A3E190) X(140A57800) X(140A4F720)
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

constexpr uint64_t kBallAhead = 0x2482C, kOwnLine = 0x44, kOwnLineBytes = 0x14, kBallSideLine = 0x40;  // of the analysis
constexpr uint64_t kDepthListBytes = 0x58, kDeepest = 8, kNearestOfMan = 0x22E4C, kNearestBytesOfMan = 200;
constexpr uint64_t kTeamShape = 0xC48, kTeamLineDepth = 0x875C, kTeamNoRetreat = 0xC12A, kTeamMainMan = 0x78, kTeamHeadingDeg = 0x250;
constexpr uint64_t kShapeDeepLine = 0x7B14, kShapeLines = 0x7B88;
constexpr uint64_t kMatchRestartSide = 0x1558, kMainPads = 0x180;
constexpr uint64_t kHalfWidth = 0x04, kGoalLineDepth = 0x10, kGoalAreaHalf = 0x14, kBoxLine = 0x18, kBoxHalf = 0x1C, kSpotLine = 0x20;  // field
constexpr uint64_t kMotionVelocity = 0x574, kMotionFramesIn = 0x1A, kMotionContactFrame = 0x1C, kMotionEnd = 0x22;
constexpr uint64_t kEventFrame = 0x10, kEventRestart = 0x1C;
constexpr int kActionOfDelivery = 7;                               // OPEN
constexpr int kThrowIn = 2, kCorner = 4, kFreeKick = 5, kEventOfARestart = 3;
constexpr int kInstructionOwnLine = 11, kInstructionMarkTight = 12, kInstructionMan = 14;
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
float Wrap360(float a) {
  if (0.0f > a) return a + 360.0f;
  return a >= 360.0f ? a - 360.0f : a;
}
uint32_t FramesIn(PesState& s, float seconds) {
  return uint32_t(int64_t(pes::CallFromPesFrame<float>(s, pes_fn_141E532D0) * seconds + 0.5f));
}
uint64_t Body(PesState& s, uint32_t man) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man); }
// Where a man will be `seconds` on, as he runs now.
Vec3 Ahead(PesState& s, uint32_t man, float seconds) {
  const float frames = float(FramesIn(s, seconds));
  const uint64_t body = Body(s, man);
  const Vec3 &at = At<Vec3>(body + kMotionPosition), &runs = At<Vec3>(body + kMotionVelocity);
  return {frames * runs.x + at.x, frames * runs.y + at.y, frames * runs.z + at.z};
}
uint32_t Deepest(PesState& s, const Side& side, uint8_t forward) {  // our man nearest our goal, as the analysis lists them
  const uint64_t list =
      pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A71500, At<uint64_t>(side.teams + kTeamsAnalysis), int(forward));
  return At<uint32_t>(list + (side.side < 2 ? kDepthListBytes * uint64_t(side.side) + kDeepest : 0));
}
uint32_t Carrier(PesState& s, const Side& side) {
  uint32_t carrier = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, side.teams, 0);
  if (!IsPlayer(carrier)) {
    const int opponents = side.side <= 1 ? side.side == 0 : 0;
    carrier = At<uint32_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), opponents) + kTeamMainMan);
  }
  return carrier;
}
// The man on the ball is about to play it.
bool PlayingIt(PesState& s, uint32_t carrier) {
  bool playing = At<int32_t>(Body(s, carrier) + kMotionAction) == kActionOfDelivery;
  const uint64_t does = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), carrier);
  if (pes::CallFromPesFrame<bool>(s, pes_fn_140A6E320, int(At<int8_t>(does + 1))) &&
      At<uint16_t>(does + kMotionFramesIn) < At<uint16_t>(does + kMotionContactFrame))
    playing = true;
  return playing;
}
// Nobody of theirs near the man on the ball stands within 60 degrees of the way they attack.
bool NobodyAheadOfTheCarrier(PesState& s, const Side& side, uint32_t carrier, const Vec3& carrier_ahead) {
  const int opponents = side.side <= 1 ? side.side == 0 : 0;
  const float heading = At<float>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), opponents) + kTeamHeadingDeg);
  const uint64_t list = At<uint64_t>(side.teams + kTeamsAnalysis) + kNearestOfMan + kNearestBytesOfMan * uint64_t(carrier);
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  for (int i = 0; i < kTeamSize; ++i) {
    const uint64_t entry = side.side < 2 ? list + 8 * uint64_t(side.side * kTeamSize + i) : list;
    const uint32_t man = At<uint32_t>(entry);
    if (!IsPlayer(man) || At<uint8_t>(match + kMatchOnThePitch + man) == 0) continue;
    if (At<float>(entry + 4) > n.depth_near_squared) break;
    float him[4] = {}, from[4] = {carrier_ahead.x, carrier_ahead.y, carrier_ahead.z, 0}, way[4] = {};
    *reinterpret_cast<Vec3*>(him) = Ahead(s, man, n.depth_ahead);
    pes::CallFromPesFrame(s, pes_fn_140439E50, AddressOf(way), AddressOf(from), AddressOf(him));
    float off = Wrap360(heading) - way[0];
    if (std::fabs(off) > 180.0f) off -= (0.0f > off ? -1.0f : 1.0f) * 360.0f;
    if (n.depth_cone > std::fabs(off)) return false;
  }
  return true;
}
// A man whose motion with the ball is ending soon does not hold the line back.
bool LineMayMove(PesState& s, uint32_t deepest) {
  const uint64_t does = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), deepest);
  const float in = float(At<uint16_t>(does + kMotionFramesIn));
  const int kind = At<int8_t>(does + 1);
  bool may = true;
  const auto ends_late = [&] {
    if (const uint16_t end = At<uint16_t>(does + kMotionEnd); end != 0 && float(end) > float(FramesIn(s, n.depth_ahead)) + in) may = false;
  };
  if (kind == 0x11 || kind == 0x50 || kind == 0x52 || kind == 0x57) ends_late();
  if (pes::CallFromPesFrame<bool>(s, pes_fn_140A6E050, kind) && in > float(At<uint16_t>(does + kMotionContactFrame))) ends_late();
  return may;
}

}  // namespace

float BackLineNow(PesState& s, const Side& side) {
  const uint8_t forward = At<uint8_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side.side) + kTeamForward);
  const uint32_t deepest = Deepest(s, side, forward);
  const float line = At<float>(At<uint64_t>(side.teams + kTeamsAnalysis) + kOwnLine + kOwnLineBytes * side.side);
  if (!IsPlayer(deepest)) return line;
  const float x = Ahead(s, deepest, n.look_ahead).x, f = float(int8_t(forward));
  return f * line > f * x ? x : line;
}

bool SetKickJustTaken(PesState& s, const Side& side) {
  if (!pes::CallFromPesFrame<bool>(s, pes_fn_140A533A0, side.teams, 1)) return false;
  const uint64_t event =
      pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(side.teams + kTeamsBallEvents), 0);
  if (uint32_t(At<int32_t>(event + kEventRestart) - kCorner) > 1 || At<int32_t>(event) != kEventOfARestart) return false;
  const int since = int(std::fabs(float(At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchFrame) - At<int32_t>(event + kEventFrame))));
  return since <= int(FramesIn(s, 1.0f));
}

void PlaceForTheirCornerTaker(PesState& s, const Side& side, uint32_t man, float& x, float& z) {
  const Vec3& ball = At<Vec3>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall)));
  const float f = float(At<int8_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side.side) + kTeamForward));
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  float point[4] = {f * n.corner_near_ahead + ball.x, 0,
                    (At<float>(field + kBoxHalf) + n.corner_near_wide) * (0.0f > ball.z ? -1.0f : 1.0f), 0};
  const uint16_t bits = uint16_t(1u << (IsPlayer(man) ? man % kTeamSize : 0));
  // Taken if a man of the side stands within this of the point.
  if (pes::CallFromPesFrame<bool>(s, pes_fn_140A4F720, side.teams, AddressOf(point), side.side, n.corner_taken_within, 0, uint32_t(bits))) {
    const float deeper = f * n.corner_far_ahead + ball.x;
    x = deeper;
    z = (At<float>(At<uint64_t>(Main() + kMainField) + kHalfWidth) - n.corner_far_inside) * (0.0f > ball.z ? -1.0f : 1.0f);
    return;
  }
  x = point[0];
  z = point[2];
}

float FormationDepth(PesState& s, const Side& side, uint64_t team, uint64_t man_cell, float back_line_x) {
  const int ours = side.side;
  const uint64_t teams = side.teams;
  const uint8_t forward = At<uint8_t>(team + kTeamForward);
  const float f = float(int8_t(forward));
  const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
  const Vec3 ball = At<Vec3>(analysis + kBallAhead);
  const auto call_team = [&](int which) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), which); };
  const auto told = [&](int instruction, uint32_t about) {
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, teams, ours, instruction, about);
  };
  const auto marked_man = [&] {
    const uint32_t man = At<uint32_t>(man_cell);
    const uint64_t k = IsPlayer(man) ? man % kTeamSize : 0;
    return At<uint32_t>(team + kTeamMarks + 4 * k);
  };

  float depth = At<float>(call_team(ours) + kTeamLineDepth);
  const uint64_t shape = call_team(ours) + kTeamShape;
  float last = At<float>(analysis + kBallSideLine + kOwnLineBytes * side.side);
  if (const uint32_t deepest = Deepest(s, side, forward); IsPlayer(deepest)) last = Ahead(s, deepest, n.depth_ahead).x;
  const int k = IsPlayer(At<uint32_t>(man_cell)) ? int(At<uint32_t>(man_cell) % kTeamSize) : 0;
  const int restart = At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchRestart);
  const float drop = restart == kFreeKick ? 0.0f : n.depth_drop;
  const bool no_retreat = At<uint8_t>(call_team(ours) + kTeamNoRetreat) != 0;
  const bool own_line = told(kInstructionOwnLine, kNoMan);
  const bool told_man = told(kInstructionMan, marked_man());
  if (!own_line && !no_retreat) depth = std::min(depth, f * last);  // PES's minss: depth when `last` is no number
  float less = drop;
  if (told(kInstructionMarkTight, kNoMan) || own_line || told_man) less += n.depth_told_drop;
  float x = (depth - less) * f;  // the depth as a place along the pitch

  // The man on the ball clear of their line, with nobody of theirs ahead of him: the line is drawn back.
  bool deep = false;
  const uint32_t carrier = Carrier(s, side);
  if (IsPlayer(carrier)) {
    const Vec3 ahead = Ahead(s, carrier, n.depth_ahead);
    if (f * ahead.x > f * At<float>(analysis + kOwnLine + kOwnLineBytes * side.side) - n.depth_carrier_room)
      deep = NobodyAheadOfTheCarrier(s, side, carrier, ahead);
  }

  const uint32_t marked = marked_man();
  bool may_move = true;
  const uint32_t deepest = Deepest(s, side, forward);
  if (IsPlayer(deepest) &&
      -At<float>(At<uint64_t>(Main() + kMainField) + kBoxLine) > f * At<float>(analysis + kOwnLine + kOwnLineBytes * side.side))
    may_move = LineMayMove(s, deepest);

  const float ball_depth = f * ball.x, held = f * back_line_x;
  const float before_the_ball = ball_depth - n.depth_behind_ball;
  if (before_the_ball > held && may_move) {
    const float line_depth = f * x;
    if (-At<float>(At<uint64_t>(Main() + kMainField) + kBoxLine) > line_depth) {
      float back = 0;  // how far below the held line the formation may go
      if (IsPlayer(carrier)) {
        const bool coming = !no_retreat && PlayingIt(s, carrier);
        if (pes::CallFromPesFrame<bool>(s, pes_fn_140479470, At<uint64_t>(Main() + kMainPads), marked) && restart == kThrowIn)
          back = n.depth_human_throw;
        else if (own_line)
          back = !coming ? n.depth_own_line : !deep ? n.depth_own_line_coming : n.depth_own_line_deep;
        else if (coming)
          back = !deep ? n.depth_coming : n.depth_coming_deep;
        if (told(kInstructionMarkTight, kNoMan)) back += n.depth_tight_more;
      }
      const float deep_line = At<float>(shape + kShapeDeepLine);
      pes::CallFromPesFrame(s, pes_fn_1405A4830, teams, marked, 0, 1);  // asked, the answer not read
      float low = deep_line - back;
      if (low > line_depth) {  // lower than where he stands now
        const float box = -At<float>(At<uint64_t>(Main() + kMainField) + kBoxLine) - back;
        const float far = BackLineNow(s, side) * f + n.depth_ball_far + back;
        const float near = BackLineNow(s, side) * f + n.depth_ball_near + back;
        const float share = near >= ball_depth ? 1.0f : ball_depth >= far ? 0.0f : (ball_depth - far) / (near - far);
        low -= box;
        low *= box > deep_line ? share * n.percent : n.percent - share * n.percent;
        low = low / n.percent + box;
        bool raise = BackLineNow(s, side) * f > low || no_retreat;
        if (!raise) {
          const float marked_x = f * At<Vec3>(Body(s, marked) + kMotionPosition).x;
          if (BackLineNow(s, side) * f > marked_x) x = f * low;
          raise = low > f * At<Vec3>(Body(s, At<uint32_t>(man_cell)) + kMotionPosition).x;
        }
        if (raise) x = f * low;
      }
    }
  }

  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  bool kicked = false;  // a free kick of theirs under way: nothing below moves him but the last step
  if (At<int32_t>(match + kMatchRestartSide) != ours && restart == kFreeKick) {
    if (IsPlayer(carrier)) {
      const uint64_t does = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), carrier);
      kicked = pes::CallFromPesFrame<bool>(s, pes_fn_140A6E320, int(At<int8_t>(does + 1))) &&
               pes::CallFromPesFrame<bool>(s, pes_fn_140510A70, teams, FramesIn(s, n.taker_seconds));
    }
    if (!kicked) {  // till the kick comes the line holds
      const float line = At<float>(shape + kShapeDeepLine);
      if (line > f * x) x = f * line;
    }
  }

  // The ball wide and far back: he may stand farther toward our goal line.
  if (!kicked && (before_the_ball > held || (!deep && -At<float>(At<uint64_t>(Main() + kMainField) + kSpotLine) > ball_depth))) {
    const uint64_t field = At<uint64_t>(Main() + kMainField);
    const float wide = Fall(std::fabs(ball.z), At<float>(field + kGoalAreaHalf) + n.depth_wide_margin,
                            At<float>(field + kBoxHalf) + n.depth_wide_margin);
    const float goal_side = -At<float>(field + kSpotLine);
    const float low = goal_side - (goal_side + At<float>(field + kGoalLineDepth)) * (wide * n.percent) / n.percent;
    if ((BackLineNow(s, side) * f > low || no_retreat) && low > f * x) x = f * low;
  }

  // Of the last line, or the ball behind it: not farther from the ball than a few metres goal side.
  const int line = At<int32_t>(shape + kShapeLines + 8 * k);
  if (!(BackLineNow(s, side) * f > ball_depth) && line != 0) return x;
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  const float back = Ramp(ball_depth, -At<float>(field + kSpotLine), n.depth_box_near - At<float>(field + kBoxLine)) * n.depth_wide_margin;
  return f * x > ball_depth - back ? ball.x - f * back : x;
}

}  // namespace pes::mark_place
