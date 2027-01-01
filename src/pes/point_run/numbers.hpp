#pragma once
namespace pes::point_run {

struct Numbers {
  float near_across_m = 7.5f;          // metres: behind the ball and this near it across, nothing else is asked
  float carrier_turned_deg = 120;      // degrees: the man with the ball turned farther from him: no
  float look_near_m = 15, look_far_m = 32;  // metres of him from the ball: between them the cone narrows
  float look_narrow_deg = 90, look_extra_deg = 25;  // degrees off the way to the point he may face; near adds the second
  float look_straight_deg = 25;        // degrees: facing this close to the way there is enough
  float carrier_upfield_deg = 20;      // degrees off his side's attack: the carrier goes straight
  float other_side_across_m = 24;      // metres across, when carrier and point are on different sides of the attack
  float point_from_ball_squared = 144;  // m^2: the point is at least 12 m from the ball
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::point_run
