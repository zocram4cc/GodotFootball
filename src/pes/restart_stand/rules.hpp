// Where a man stands and which way he faces at a dead ball (0x14092E7E0). Out of play only. The one whose run kind is 109 takes a fixed place by the spot:
// the man the team names (+0x88D8) half a metre inside the end line, 0.7 m inside the post; anyone else on the corner of the area of 0x2AA8 (+0, +8) on
// the spot's side.
#pragma once

namespace pes::restart_stand {

inline constexpr int kKindWithAPlace = 109;

inline float Circle(float degrees) {
  if (!(0 <= degrees) && degrees == degrees) return degrees + 360.0f;
  return degrees < 360.0f || degrees != degrees ? degrees : degrees - 360.0f;
}

struct GroundPoint {
  float x, y, z;
};
inline GroundPoint PlaceByTheSpot(bool the_named_man, float spot_x, float spot_z, float half_length, float half_width) {
  if (!the_named_man) return {spot_x > 0 ? half_length : -half_length, 0, spot_z > 0 ? half_width : -half_width};
  const float x = !(spot_x > 0) ? 0.5f - half_length : half_length - 0.5f;
  const float z = !(spot_z > 0) ? half_width - 0.699999988079071f : 0.699999988079071f - half_width;
  return {x, 0, z};
}

// A pad's man (kinds 2 to 5 of 0x140A60F00) is not turned by the pad while it is him it holds; with any other kind he is.
inline bool PadKindAsksWhom(int kind) { return kind >= 2 && kind <= 5; }

}  // namespace pes::restart_stand
