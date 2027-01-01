#include <cmath>

#include "list.hpp"

namespace pes::goal_men {

void ListGoalMen(Match& m, uint32_t side, GoalMen& out) {
  constexpr float kFarthest_m2 = 2500.0f;
  const int8_t forward = m.Forward();
  float x = m.HalfLength();
  if (forward != -1) x = -x;  // the goal behind the side's attack
  out.goal = {x, 0.0f, 0.0f};
  out.post_1 = out.goal;
  out.post_1.z = float(forward) * m.GoalHalfWidth();
  out.post_2 = out.goal;
  out.post_2.z = float(-forward) * m.GoalHalfWidth();
  out.angle_1 = m.Angle(out.goal, out.post_1);
  out.angle_2 = m.Angle(out.goal, out.post_2);

  for (uint32_t k = 0; k < 11; ++k) {
    const uint32_t man = side * 11 + k;
    const Vec3* at = m.Place(man);
    if (man >= 22 || !m.OnPitch(man) || m.LeftOut175E(man)) continue;
    const float squared = m.Squared(out.goal, *at);
    const float angle = m.Angle(out.goal, *at);
    if (squared > kFarthest_m2) continue;
    const uint8_t value = m.Value638C0(man);
    const Vec3 place = *at;
    Man& entry = out.men[out.count++];
    entry.here = 1;
    entry.man = int32_t(man);
    entry.value_638C0 = value;
    entry.at = place;
    entry.distance_m = std::sqrt(squared);
    entry.angle = angle;
  }
  if (out.count >= 2) m.SortByDistance(out.men, out.count);
}

}  // namespace pes::goal_men
