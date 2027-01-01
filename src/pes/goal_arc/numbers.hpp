// What 0x14211C610 holds fixed: how far out from the middle of the goal line a man (it reads like the keeper) stands against a point.
#pragma once

namespace pes::goal_arc {

struct Numbers {
  float deep_share = 0.5f;          // the distance begins to grow with the point past this share of the half length (field +0x00)
  float deep_margin_m = 5.0f;       // and is full this far short of field +0x18
  float by_angle_m = 6.0f;          // m of the distance from how far the point is off the goal's front
  float by_width_m = 10.0f;         // m from how wide the point is
  float reach_share = 0.8f;         // never further than this share of the way to the point
};

inline constexpr Numbers kPes{};

}  // namespace pes::goal_arc
