// The order of the sums and of the questions is PES's (0x1404A7D60, 0x1404A93A0, 0x1404A8AD0, 0x140A621F0).
#include "takers.hpp"

#include <cmath>
#include <optional>

#include "numbers.hpp"

namespace pes::set_pieces {
namespace {

float SquaredDistance(const Spot& a, const Spot& b) {
  const float z = a.z - b.z, x = a.x - b.x;
  return z * z + x * x;
}

// The first of the men with the least `distance`, less than `within`; a man without a distance does not count.
template <typename Distance>
int Nearest(std::span<const Man> men, float within, Distance distance) {
  int nearest = kNobody;
  for (const Man& man : men) {
    const std::optional<float> his = distance(man);
    if (his && *his < within) within = *his, nearest = man.player;
  }
  return nearest;
}

// The two nearest, and how many came into question.
struct TwoNearest {
  int first = kNobody, second = kNobody, count = 0;
};
template <typename Distance>
TwoNearest NearestTwo(std::span<const Man> men, Distance distance) {
  TwoNearest nearest;
  float to_first = 0, to_second = 0;
  for (const Man& man : men) {
    const std::optional<float> his = distance(man);
    if (!his) continue;
    ++nearest.count;
    if (nearest.first == kNobody || *his < to_first) {
      nearest.second = nearest.first, to_second = to_first;
      nearest.first = man.player, to_first = *his;
    } else if (nearest.second == kNobody || *his < to_second) {
      nearest.second = man.player, to_second = *his;
    }
  }
  return nearest;
}

float FromTheOtherGoal(const Man& man, float half_length) {
  constexpr KickOffNumbers n;
  float distance = Distance(man.plan_place, {.x = half_length});
  if (man.role == Role::kWinger || man.role == Role::kSideMidfielder) distance += n.side_men_farther_m;
  if (std::abs(man.plan_place.z) < n.middle_half_width_m) distance += -n.middle_men_nearer_m;
  return distance;
}

}  // namespace

float Distance(const Spot& a, const Spot& b) { return std::sqrt(SquaredDistance(a, b)); }

Takers KickOffTakers(Takers now, Wanted wanted, std::span<const Man> men, float half_length, bool two_at_the_ball, bool is_training) {
  const auto keeps_out = [&](const Man& man) { return is_training && man.role == Role::kGoalkeeper; };
  const TwoNearest usual = NearestTwo(men, [&](const Man& man) -> std::optional<float> {
    if (!man.takes_part || keeps_out(man)) return {};
    return FromTheOtherGoal(man, half_length);
  });
  int second = usual.second;
  if (usual.count >= 2) {
    if (wanted.first) now.first = usual.first;
  } else {  // hardly anybody is left: any of the eleven, on the pitch or not
    if (usual.count == 1) now.first = usual.first;
    const TwoNearest any = NearestTwo(men, [&](const Man& man) -> std::optional<float> {
      if (man.player == now.first || keeps_out(man)) return {};
      return SquaredDistance(man.plan_place, {.x = half_length});
    });
    second = any.first;
    if (!IsPlayer(now.first)) {
      if (wanted.first) now.first = any.first;
      second = any.second;
    }
  }
  if (wanted.second) now.second = two_at_the_ball ? second : kNobody;
  return now;
}

int Thrower(const Side& side, const Spot& spot) {
  constexpr ThrowInNumbers n;
  const bool at_right_side = 0 < side.attacks * spot.z;  // INF: right
  return Nearest(side.man, n.farthest_m, [&](const Man& man) -> std::optional<float> {
    const bool is_side_man = man.role == Role::kFullBack || man.role == Role::kSideMidfielder;
    if (!man.takes_part || man.role < Role::kFullBack || man.role > Role::kAttackingMidfielder) return {};
    if (is_side_man && (0 < man.plan_place.z) != at_right_side) return {};
    const float distance = Distance(man.stands, spot);
    if (man.role == Role::kAttackingMidfielder || man.role == Role::kDefensiveMidfielder) return distance + n.middle_men_farther_m;
    return man.role == Role::kFullBack ? distance + -n.full_back_nearer_m : distance;
  });
}

int NearestMan(const Side& side, const Spot& spot) {
  return Nearest(side.man, ThrowInNumbers().farthest_m, [&](const Man& man) -> std::optional<float> {
    if (!man.takes_part) return {};
    return Distance(man.stands, spot);
  });
}

int BestFor(Task task, std::span<const Man> men, int not_this_place) {
  const bool is_corner = task == Task::kLeftCorner || task == Task::kRightCorner;
  int best = kNobody, his_ability = 0;
  for (int place = 0; place < int(men.size()); ++place) {
    const Man& man = men[place];
    if (!man.may_be_chosen || place == not_this_place) continue;
    // PES keeps the goalkeeper out of tasks 1 to 5 only, and has no ability for a number of no task: 0 for every man.
    if (man.role_now == Role::kGoalkeeper && task != Task::kLongFreeKick && uint32_t(task) < kTasks) continue;
    if (man.role_now == Role::kStriker && is_corner) continue;
    const int ability = uint32_t(task) < kTasks ? man.ability[int(task)] : 0;
    if (best == kNobody || ability > his_ability) best = place, his_ability = ability;
  }
  return best;
}

int NamedOrBest(const Side& side, Task task) {
  const int named = side.NamedFor(task);
  return named != kNobody ? named : side.FirstPlayer() + BestFor(task, side.man, kNobody);
}

Task CornerOf(const Side& side, const Spot& spot) { return 0 < side.attacks * spot.z ? Task::kRightCorner : Task::kLeftCorner; }

int FreeKickTaker(const Side& side, const Spot& spot, const Pitch& pitch, int at_the_ball, int first) {
  constexpr FreeKickNumbers n;
  const bool is_second = IsPlayer(first);
  const float to_other_goal = Distance(spot, {.x = side.attacks * pitch.half_length}), to_own_goal = Distance(spot, {.x = -side.attacks * pitch.half_length});
  const float up_the_pitch = side.attacks * spot.x;

  std::optional<Task> task;
  if (is_second) task = Task::kSecondAtFreeKick;
  else if (to_other_goal < n.short_below_m) task = Task::kShortFreeKick;
  else if (to_other_goal < n.long_below_m) task = Task::kLongFreeKick;

  if (task && side.NamedFor(*task) != kNobody && side.NamedFor(*task) != first) return side.NamedFor(*task);
  if (!is_second && at_the_ball != kNobody) return at_the_ball;

  const bool is_before_own_goal = std::abs(spot.z) < pitch.penalty_area_half_width && (to_own_goal < n.keepers_below_m || up_the_pitch < -pitch.penalty_area_line);
  if (is_before_own_goal && side.goalkeeper != kNobody) return side.goalkeeper;

  const auto nearest = [&](auto may_take_it) {
    return Nearest(side.man, n.own_men_within_m, [&](const Man& man) -> std::optional<float> {
      if (!man.takes_part || !may_take_it(man)) return {};
      return Distance(man.team_place, spot);
    });
  };
  if (up_the_pitch < 0) {
    const int defender = nearest([&](const Man& man) { return (man.role == Role::kCentreBack || man.role == Role::kFullBack) && man.player != side.stays_up_front; });
    if (defender != kNobody) return defender;
  }
  if (to_other_goal > n.long_below_m) {
    const int anybody_behind = nearest([](const Man& man) { return man.role < Role::kSecondStriker; });
    if (anybody_behind != kNobody) return anybody_behind;
  }
  const int best = BestFor(task.value_or(Task::kLongFreeKick), side.man, is_second ? first % kTeamSize : kNobody);
  return best == kNobody ? kNobody : side.FirstPlayer() + best;
}

}  // namespace pes::set_pieces
