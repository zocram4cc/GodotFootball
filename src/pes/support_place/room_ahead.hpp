// Has the man of 0x140A63020 (INF: the one who would play on) room ahead? (0x1405988F0 asks.) Nobody found by 0x140A4E250 within 2 m, nobody within 7 m in
// a cone of 70 degrees along his team's heading, and no opponent in the box 7 m long and 4 m wide towards the goal he attacks.
#pragma once
#include <cmath>

namespace pes::support_place {

inline constexpr float kRoomAroundMetres = 2.0f, kRoomMetres = 7.0f, kRoomConeDegrees = 70.0f, kRoomHalfWidthMetres = 2.0f;

struct RoomBox {
  float centre_x, centre_z, length_x, width_z;
};
inline RoomBox BoxAhead(float x, float z, float direction) {
  const float far_x = direction * kRoomMetres + x, right = z + kRoomHalfWidthMetres, left = z - kRoomHalfWidthMetres;
  return {(far_x - x) * 0.5f + x, (left - right) * 0.5f + right, std::fabs(x - far_x), std::fabs(right - left)};
}
inline bool InBox(const RoomBox& box, float x, float z) {  // the edges are outside
  const float half_x = box.length_x * 0.5f, half_z = box.width_z * 0.5f;
  return x > box.centre_x - half_x && half_x + box.centre_x > x && z > box.centre_z - half_z && half_z + box.centre_z > z;
}

}  // namespace pes::support_place
