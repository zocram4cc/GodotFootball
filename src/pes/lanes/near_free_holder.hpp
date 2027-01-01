// Whether a man of one of the later kinds (7 and up, OPEN) is near (within 10 m of) a ball held by somebody who faces his side's way
// forward and has nobody within 4.5 m in front of him, while the ball is not past 20 m into the half ahead.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::lanes {

// W answers from PES; see the adapter.
template <typename W>
bool NearFreeHolder(W& w, uint32_t man, const Numbers& n = kNumbers) {
  const uint32_t place = man <= n.last_man ? man % n.side_size : 0;
  if (w.kind(place) < n.first_late_kind) return false;
  const int8_t direction = w.direction();
  const float ball_x = w.ball()[0], along = float(direction) * ball_x;
  if (!(along <= n.ball_not_past_m || std::isunordered(along, n.ball_not_past_m))) return false;
  if (!w.behind(w.end_x(), ball_x, n.holder_margin_m)) return false;
  if (!w.room_ahead(man, n.holder_margin_m)) return false;
  const float* position = w.position(man);
  const float dz = position[2] - w.ball()[2], dx = position[0] - w.ball()[0];
  if (dz * dz + dx * dx > n.near_holder_m2) return false;
  const uint32_t holder = w.holder();
  if (holder > n.last_man || w.holder_excluded(holder)) return false;
  const float way = w.side_way();
  const float off = std::fabs(w.turn(way, w.facing(holder)));
  if (!(off <= n.holder_forward_degrees || std::isunordered(off, n.holder_forward_degrees))) return false;
  return !w.opponent_ahead(holder, way, n.holder_cone_degrees, n.holder_clear_m);
}

}  // namespace pes::lanes
