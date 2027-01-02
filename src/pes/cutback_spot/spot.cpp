#include "spot.hpp"

#include <cmath>

namespace pes::cutback_spot {

namespace {

constexpr uint64_t kWide = 0x04, kCentre = 0x14, kBoxLine = 0x18, kBoxHalf = 0x1C;

bool MateInTheWay(Questions& q, const Numbers& n, Point spot, bool near_post_run) {
  q.Excused();
  for (int i = 0; i < 11; ++i) {
    uint32_t number;
    Point at;
    if (!q.Mate(i, number, at)) continue;
    const float dz = at.z - spot.z, dx = at.x - spot.x;
    if (n.mate_m2 > dz * dz + dx * dx) return true;
    if (near_post_run && std::fabs(at.z) > q.Field(kBoxHalf) && q.Asks4C9A0(number, n.mate_margin_m)) return true;
  }
  return false;
}

bool LanesFree(Questions& q, const Numbers& n) {
  const int at = q.SpotLane();
  for (int k = 1; k <= n.lanes_each_side; ++k) {
    if (at >= k && q.Lane(at - k) < n.lane_free) return false;
    if (at + k <= n.last_lane && q.Lane(at + k) < n.lane_free) return false;
  }
  return true;
}

}  // namespace

bool HasSpot(Questions& q, const Numbers& n) {
  if (q.MotionRefuses()) return false;
  q.ReadHim();
  if (q.Beyond(n.not_ahead_m)) return false;
  if (!q.Beyond(n.not_behind_m)) return false;
  if (std::fabs(q.Him().z - q.Ball().z) > n.across_m) return false;
  if (q.Beyond(0.0f) && std::fabs(q.Him().z - q.Ball().z) > n.level_across_m) return false;
  // A man already going the side's way may not be too fast.
  if (n.running_degrees > q.Turned() && q.Faster(n.running_speed)) return false;

  const int32_t kind = q.Kind();
  const float centre = q.Field(kCentre), wing = centre + n.wing_extra_m;
  const float ball_off = std::fabs(q.Ball().z);
  if (ball_off > wing && ball_off > std::fabs(q.Him().z)) {
    if (q.Asks643F50()) return false;
    if (kind == n.kind_wing) return false;
    if (std::fabs(q.Him().z - q.Ball().z) > n.wide_across_m) return false;
    if (q.Asks4C9A0(q.Man(), n.wide_margin_m)) return false;
  }
  const Point spot = q.FindSpot(0.0f <= q.Ball().z - q.Him().z ? 1.0f : -1.0f);

  bool held_narrow = kind == n.kind_wing;
  if (kind == n.kind_mid) {
    const uint8_t b = q.TeamByte87CC();
    held_narrow = b <= 1 || (b == 3 && !q.Asks6405C0());
  }
  if (held_narrow && std::fabs(spot.z) > n.spot_wide_m) return false;

  const Point ball = q.Ball();
  const float wide = q.Field(kWide);
  if (std::fabs(ball.z) > wide - n.ball_inside_m) return false;
  const float line = q.Field(kBoxLine), way = q.Forward(), ball_on = way * ball.x;
  if (ball_on > line) return false;
  if (line - n.ball_short_m > ball_on) return false;
  const Point him = q.Him();
  const float sx = him.x - spot.x, sz = him.z - spot.z;
  if (sz * sz + sx * sx > n.spot_m2) return false;
  const float bz = him.z - ball.z, bx = him.x - ball.x;
  if (bz * bz + bx * bx > n.ball_m2) return false;

  if (way * him.x > line || q.Asks4C9A0(q.Man(), n.ahead_margin_m)) {
    const float off = std::fabs(q.Him().z);
    if (centre > off && std::fabs(spot.z) > off) return false;
  }
  if (wing > std::fabs(q.Him().z) && !q.Faces(n.face_degrees, n.face_other)) return false;
  if (q.Asks5A3080()) return false;

  const bool far_out = std::fabs(spot.z) > q.Field(kBoxHalf) - n.edge_m && std::fabs(spot.z) > std::fabs(q.Him().z);
  if (MateInTheWay(q, n, spot, far_out)) return false;
  return LanesFree(q, n);
}

}  // namespace pes::cutback_spot
