// The order of the sums is PES's (0x1404A9920, 0x1404A9CE0).
#include "wall.hpp"

#include <algorithm>
#include <cmath>

#include "numbers.hpp"

namespace pes::set_pieces {
namespace {

constexpr WallNumbers kWall;

int MenAtAnAngle(const WallSize& size, float angle) {
  float share = 1;
  if (angle > size.full_until_deg) share = angle < size.none_from_deg ? (angle - size.none_from_deg) / (size.full_until_deg - size.none_from_deg) : 0;
  return size.men + int(share * float(size.extra));
}

int MenByPlace(const Spot& ball, float attacks, float distance, float angle, const Pitch& pitch) {
  const float along = std::abs(ball.x), across = std::abs(ball.z);
  const bool is_at_this_end = (ball.x < 0) == (attacks < 0);
  if (along > pitch.half_length - kWall.at_the_goal_line_m && is_at_this_end) return 1;
  if (distance <= kWall.beside_area_below_m && along > pitch.penalty_area_line && across >= pitch.penalty_area_half_width)
    return along <= pitch.penalty_area_line + kWall.areas_corner_m ? kWall.men_at_areas_corner : kWall.men_beside_area;
  if (attacks * ball.x > pitch.penalty_area_line - kWall.before_area_m && across < kWall.middle_half_width_m) return kWall.men_in_the_middle;
  if (distance <= kWall.near_m) return MenAtAnAngle(kNearWall, angle);
  if (distance <= kWall.middling_m) return MenAtAnAngle(kMiddlingWall, angle);
  if (distance < kWall.far_m) return MenAtAnAngle(kFarWall, angle);
  if (distance < kWall.very_far_m) return MenAtAnAngle(kVeryFarWall, angle);
  return distance < kWall.no_wall_from_m ? 1 : 0;
}

bool IsAroundTheArea(const Spot& ball, float attacks, const Pitch& pitch) {
  const float up_the_pitch = attacks * ball.x;
  return up_the_pitch > pitch.penalty_area_line && up_the_pitch < pitch.half_length - kWall.off_the_line_m &&
         std::abs(ball.z) < pitch.penalty_area_half_width + kWall.around_area_m;
}

}  // namespace

int MenInTheWall(const Spot& ball, float attacks, float distance, float angle, const Pitch& pitch, int more) {
  int men = MenByPlace(ball, attacks, distance, angle, pitch) + more;
  if (IsAroundTheArea(ball, attacks, pitch)) men = std::max(men, kWall.fewest_near_area);
  return std::clamp(men, 0, kWall.most_men);
}

int ChooseWall(std::span<const Defender, kTeamSize> men, int wanted, bool everybody_helps, Defender (&wall)[kMostInTheWall]) {
  int available = int(std::ranges::count_if(men.subspan(1), [](const Defender& man) { return man.is_on_the_pitch && !man.is_goalkeeper; }));
  int chosen = 0;
  for (int place = kTeamSize - 1; place > 0 && chosen < wanted; --place) {
    const Defender& man = men[place];
    if (man.is_goalkeeper || !man.takes_part) continue;
    if (man.is_needed_elsewhere && !everybody_helps && available > wanted) {
      --available;
      continue;
    }
    wall[chosen++] = man;
  }
  return chosen;
}

}  // namespace pes::set_pieces
