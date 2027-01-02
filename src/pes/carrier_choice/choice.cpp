#include "choice.hpp"

namespace pes::carrier_choice {

bool IsPass(int kind) { return (kind >= 2 && kind <= 13) || kind == 15 || kind == kKeeperPassesShort || kind == kKeeperPasses; }
bool IsShotOrClearance(Act act) { return act == Act::kShot || act == Act::kClearance; }

bool MayPlayFirstTime(Act act, const FirstTime& ball) {
  if (act == Act::kPass) return ball.has_pass_skill;
  if (ball.above_his_head) return true;
  return act != Act::kClearance && (act != Act::kShot || ball.has_shot_skill);
}

int RoomWith(const Opponent& opponent, const Pressure& pressure, int room, bool in_own_box, const Numbers& numbers) {
  const auto& n = numbers.clear;
  if (opponent.counts_only_near && opponent.distance > n.near_opponent) return room;
  if (!(opponent.off_the_way < n.opponent_side) || room <= pressure.room) return room;
  if (opponent.distance < pressure.rings[0]) return in_own_box ? 0 : 1;
  if (opponent.distance < pressure.rings[1]) return in_own_box ? 1 : 2;
  if (opponent.distance < pressure.rings[2] && in_own_box) return 2;
  return room;
}

int MostOpen(int so_far, const Mate& mate, bool in_own_box, const Numbers& numbers) {
  const float angle = in_own_box ? numbers.clear.pass_angle_in_own_box : numbers.clear.pass_angle;
  return mate.openness > so_far && (mate.from_his_facing < angle || mate.from_the_opponent > angle) ? mate.openness : so_far;
}

bool ClearsAHighBall(const ClearOrPass& at, const Numbers& n) {
  return at.ball_in_the_air && !at.came_from_a_mate && at.room < kEnoughRoom && at.open_mate < n.clear.but_not_with_open_mate;
}
bool IsInTrouble(const ClearOrPass& at, const Numbers& n) { return at.open_mate < n.clear.no_need_with_open_mate && at.room < kEnoughRoom; }

bool GivesUpThroughBall(const BackPassAt& pass, const Numbers& numbers) {
  const auto& n = numbers.back_pass;  // the `!`s are PES's sides for a NaN
  if (!(pass.from_attack < n.is_back) && (!pass.can_dribble || !(pass.dribble_from_course > n.dribble_has_turned))) return true;
  return !(pass.he_from_course > n.he_has_turned);
}

bool PrefersACross(int kind, Act act) {
  return kind != kCross && kind != kEarlyCross && kind != kPattern && (act == Act::kPass || act == Act::kDribble);
}

}  // namespace pes::carrier_choice
