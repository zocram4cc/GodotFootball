#include "spot.hpp"

#include <cmath>

namespace pes::spot_in_zone {

bool Fit(const Zone& zone, float direction, float his_up, float ball_across, float box_line, float goal_area, float& up, float& across, const Numbers& n) {
  const float limit = (box_line - n.beyond_box_line) * direction;
  if (limit > zone.up * direction) {
    if (float(std::abs(double(zone.up - limit))) > zone.long_up * 0.5f) return false;
    up = limit;
  }
  const float spot = up;
  if (his_up * direction > spot * direction && float(std::abs(double(spot - his_up))) > n.past_him) {
    const float behind = his_up - direction * n.past_him;
    if (float(std::abs(double(zone.up - behind))) > zone.long_up * 0.5f) return false;
    up = behind;
  }
  const auto sign = [](float value) { return 0.0f > value ? -1.0f : 1.0f; };
  float widest = goal_area;
  if (sign(across) == sign(ball_across)) widest -= n.near_post_side;
  if (float(std::abs(double(across))) > widest) {
    if (widest - float(std::abs(double(zone.across))) > zone.wide_across * 0.5f) return false;
    across = sign(across) * widest;
  }
  return true;
}

}  // namespace pes::spot_in_zone
