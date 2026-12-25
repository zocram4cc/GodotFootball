#include "save.hpp"

#include "../angles.hpp"

namespace pes::keeper_save {
namespace {

constexpr float kPercent = 100;

float Turn(float from, float to) {  // with its sign
  constexpr float kFullTurn = 360, kHalfTurn = 180;
  const float turn = Wrapped(to) - Wrapped(from);
  return std::abs(turn) > kHalfTurn ? turn - (turn < 0 ? -kFullTurn : kFullTurn) : turn;
}

}  // namespace

Hands HandsFor(const Ball& ball, const Numbers& numbers) {
  const auto& n = numbers.hands;
  const float far = ball.from_the_kick > 0 ? ball.from_the_kick < n.far ? ball.from_the_kick / n.far : 1 : 0, catching = ball.catching * kPercent;
  const float holds = (far * kPercent * n.far_adds / kPercent + (n.catches_all_below + n.better_adds) - n.catches_all_below) * catching / kPercent;
  if (ball.speed < ball.easier * (holds + n.catches_all_below)) return Hands::kCatch;
  return ball.speed < catching * n.punches_better_adds / kPercent + n.punches_below ? Hands::kPunch : Hands::kPushAway;
}

float Easier(float from_the_kick, float off_his_front, const Numbers& numbers) {
  const auto& n = numbers.hands;
  if (from_the_kick > n.from_far && off_his_front < n.faces_from_far) return n.high_straight;
  return off_his_front < n.faces ? n.straight : 1;
}

bool RunsTheWrongWay(float facing, float runs, float to_the_ball, const Numbers& numbers) {
  const auto& n = numbers.hands;
  const float he = Turn(facing, runs), ball = Turn(facing, to_the_ball);
  return ball * he < 0 && std::abs(he) > n.wrong_way_from && std::abs(he) < n.wrong_way_to && std::abs(Turn(runs, to_the_ball)) > n.wrong_way;
}

int ThinksFor(float catching, float fps, const Numbers& numbers) {
  const auto& n = numbers.hands;
  const float half = fps * n.thinks_seconds;
  return int((fps * n.thinks_seconds_best - half) * (catching * kPercent) / kPercent + half);
}

}  // namespace pes::keeper_save
