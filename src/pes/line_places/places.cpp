// The order of the sums is PES's (0x140682770): another one rounds differently.
#include "places.hpp"

#include <algorithm>
#include <cmath>

#include "../bands.hpp"
#include "../part_of_the_way.hpp"

namespace pes::line_places {
namespace {

float Middle(const Edges& line) { return PercentOfTheWay(line.front, line.rear, kMiddlePercent); }
float ByLevel(const Team& team) { return Rise(float(team.attack_level), {0, kAllForwardLevel}); }

// How far a midfielder inside the line drops to its rear edge with the ball out wide: the nearest to the ball by half, each next one more.
float DropsForWideBall(const Man& man, const Ball& ball) {
  const float step = kNearMidfielderDrops / float(man.men - 2);
  const int from_ball = ball.z >= 0 ? man.men - 1 - man.index : man.index;
  return Rise(std::abs(ball.z), {kWideFrom_m, kWideTo_m}) * (float(from_ball) * step + kNearMidfielderDrops);
}

float DefenderDepth(const Man& man, const Edges& line, const Team& team, const Ball& ball) {
  float x = PercentOfTheWay(line.front, line.rear, kRearPercent);
  if (man.counter_target) x += kCounterTarget_m;
  if (man.is_full_back && (team.attack_level == kAttackingLevel || team.attack_level == kAllForwardLevel))
    x += Rise(ball.x - team.offside_line, {kFullBackBallNear_m, kFullBackBallFar_m}) * kFullBackUp_m;
  return x;
}

float MidfielderDepth(const Man& man, const Edges& line, const Ball& ball) {
  if (!man.IsInside()) return Middle(line);
  const float x = PartOfTheWay(Middle(line), line.rear, std::max(0.0f, DropsForWideBall(man, ball)));  // PES's maxss: a NaN ball, no drop
  return man.counter_target ? x + kCounterTarget_m : x;
}

float ForwardDepth(const Man& man, const Edges& line, const Team& team) {
  float up = ByLevel(team);
  if (man.men >= kMenWithWings && !man.leads_the_line && man.is_outermost && team.attack_level < kAllForwardLevel)
    up = (man.is_outermost_near_ball ? kWingerNearBall : kWingerFarFromBall) * up;
  if (man.counter_target) up = 1;
  const float x = PartOfTheWay(line.rear, line.front, up);
  return man.leads_the_line && team.attack_level != 0 ? std::max(x, -team.circle_radius) : x;
}

float DepthInLine(const Man& man, const Edges& line, const Team& team, const Ball& ball) {
  switch (man.line) {
    case kDefenders: return DefenderDepth(man, line, team, ball);
    case kMidfielders: return MidfielderDepth(man, line, ball);
    default: return ForwardDepth(man, line, team);
  }
}

// A fluid formation: as deep between the rear edge and the foremost place as the coach drew the man of this number.
std::optional<float> DepthAsDrawn(const Man& man, const Edges& line, const Foremost& foremost, const Team& team) {
  const Drawn& drawn = team.drawn[man.line];
  const float depth = std::abs(drawn.front - drawn.rear);
  if (!man.drawn_at_his_index || man.line == kDefenders || man.counter_target || !(depth > kDrawnDepthCounts_m)) return {};
  const float share = drawn.rear < drawn.front ? Rise(man.drawn_at_his_index->x, {drawn.rear, drawn.front}) : 0;
  float front = man.line == kForwards ? foremost.forwards : foremost.midfielders;
  if (man.line == kMidfielders && depth > kLeastDrawnDepth_m && std::abs(line.rear - front) < kLeastDrawnDepth_m) front = line.rear + kLeastDrawnDepth_m;
  const float x = PartOfTheWay(line.rear, front, share);
  return man.leads_the_line && team.attack_level != 0 ? std::max(x, -team.circle_radius) : x;
}

float AcrossAtEqualDistances(const Man& man, const Ball& ball) {
  if (man.men < 2) return (man.right - man.left) * (ball.reference_z >= 0 ? kLoneManFromLeft : kLoneManFromLeftBallLeft) + man.left;
  return (man.right - man.left) / float(man.men - 1) * float(man.index) + man.left;
}

float AcrossAsDrawn(const Man& man, const Drawn& drawn) {
  const float from_left = man.men < 2 ? 0 : (man.right - man.left) / (drawn.right - drawn.left) * (man.drawn.z - drawn.left);
  return from_left + man.left;
}

// Towards the ball, across the pitch.
float MovedOver(float z, float x, const Team& team, const Ball& ball, const Tuning& tuning) {
  float beyond = std::abs(ball.reference_z - z);
  if (beyond < tuning.moves_over_from) return z;
  beyond -= tuning.moves_over_from;
  constexpr float kPercent = 100;
  const float near = Fall(beyond, {0, tuning.moves_over_to});
  const float by_width = near * (ball.reference_z < z ? -beyond : beyond) * (tuning.moves_over_percent / kPercent);
  const float by_depth = Fall(std::abs(ball.reference_x - x), {tuning.moves_over_depth_full, tuning.moves_over_depth_none});
  return by_depth * Rise(std::abs(ball.z), {kMovesOverBallFrom_m, team.touch_line - kMovesOverInsideTouchLine_m}) * by_width + z;
}

// A fluid formation: as far from the middle of the line, for its width, as the coach drew the man of this number.
float AcrossAsDrawnAtHisIndex(float z, const Man& man, const Drawn& drawn) {
  constexpr float kHalf = 0.5f;
  const float drawn_width = drawn.right - drawn.left, drawn_half = drawn_width * kHalf, width = man.right - man.left, half = width * kHalf;
  if (!(drawn_half > 0) || !(half > 0)) return z;
  const float should = (man.drawn_at_his_index->z - (drawn_width * kMiddlePercent / 100.0f + drawn.left)) / drawn_half;
  const float is = (z - (width * kMiddlePercent / 100.0f + man.left)) / half;
  return (should - is) * half + z;
}

}  // namespace

Foremost ForemostOf(std::span<const Man> men, const Lines& lines, const Team& team, const Ball& ball) {
  constexpr float kNowhere = -100000;
  Foremost foremost{kNowhere, kNowhere};
  for (const Man& man : men) {
    const Edges& line = lines.line[man.line];
    if (man.line == kForwards) {
      const bool is_winger = man.men >= kMenWithWings && man.is_outermost && team.attack_level < kAllForwardLevel;
      foremost.forwards = std::max(foremost.forwards, PartOfTheWay(line.rear, line.front, is_winger ? ByLevel(team) * kFluidWinger : ByLevel(team)));
    } else if (man.line == kMidfielders && man.IsInside()) {
      const float middle = Middle(line);
      const float behind_ball = ball.x < middle ? Rise(std::abs(middle - ball.x), {0, std::abs(middle - line.rear)}) * kFluidBehindBall : 0;
      foremost.midfielders = std::max(foremost.midfielders, PartOfTheWay(middle, line.rear, std::max(behind_ball, DropsForWideBall(man, ball))));
    }
  }
  return foremost;
}

Place PlaceOf(const Man& man, const Lines& lines, const Foremost& foremost, const Team& team, const Ball& ball, const Tuning& tuning) {
  const Edges& line = lines.line[man.line];
  const Drawn& drawn = team.drawn[man.line];
  Place to;
  if (tuning.stretches_the_drawing) to.x = lines.line[kDefenders].rear - (team.drawn_rear - man.drawn.x) * team.stretch;
  else to.x = DepthAsDrawn(man, line, foremost, team).value_or(DepthInLine(man, line, team, ball));

  to.z = tuning.equal_distances && !tuning.stretches_the_drawing ? AcrossAtEqualDistances(man, ball) : AcrossAsDrawn(man, drawn);
  if (tuning.moves_over && man.line != kForwards && man.IsInside()) to.z = MovedOver(to.z, to.x, team, ball, tuning);
  if (man.drawn_at_his_index && !team.back_line_made_anew) to.z = AcrossAsDrawnAtHisIndex(to.z, man, drawn);
  return to;
}

}  // namespace pes::line_places
