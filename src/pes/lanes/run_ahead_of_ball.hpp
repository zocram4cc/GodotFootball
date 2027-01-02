// Whether a man near the ball may go past a team mate who holds it a certain way (0x1406138B0 names that mate): he has to be close to the
// ball and about level with it, the mate has to be moving the right way with the space ahead of him free, and no opponent near the mate may
// be set to get in between. Some of this is not asked of a man marked in the record (`marked`), nor when 0x140615180 answers yes (`urged`).
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::lanes {

// W answers from PES; see the adapter for each. Places are {x, y, z}, m; bearings in degrees.
template <typename W>
bool RunAheadOfBall(W& w, uint32_t man, const Numbers& n = kNumbers) {
  const float* position = w.position(man);
  const float* ball = w.ball();
  if (std::fabs(position[2] - ball[2]) > n.run_across_m) return false;
  const bool marked = w.marked_man(man);
  if (std::fabs(position[0] - ball[0]) > (marked ? n.run_along_marked_m : n.run_along_m)) return false;
  w.read_side(man);
  const float end_x = w.end_x();
  if (!marked && !w.behind(end_x, ball[0], n.ball_behind_end_m)) return false;
  const float dx = position[0] - ball[0], dz = position[2] - ball[2];
  const float from_ball = dz * dz + dx * dx;
  if (from_ball > n.run_from_ball_m2) return false;

  const uint32_t mate = w.mate();
  const bool urged = w.urged(man);
  const float way = w.side_way();
  if (marked) {
    if (!w.behind(ball[0], position[0], 0.0f)) return false;
  } else {
    bool level = w.behind(ball[0], position[0], n.clearly_behind_m);
    if (!level) {
      if (!urged) {
        if (!w.behind(ball[0], position[0], n.barely_behind_m)) return false;
      } else if (std::fabs(w.turn(way, w.bearing(ball, position))) > n.same_way_degrees) {
        return false;
      }
      const float mate_to_man = w.mate_to_man(man, mate);
      const float* at_mate = w.position_of(mate);
      float to_end = 0.0f;  // PES takes the end's x with the mate's z
      if (!(at_mate[2] == position[2] && end_x == position[0])) {
        to_end = w.angle_of(end_x - position[0], at_mate[2] - position[2]);
        if (0.0f > to_end) to_end += 6.2831854820251465f;
        to_end *= 57.2957763671875f;
      }
      const float apart = std::fabs(w.turn(mate_to_man, to_end));
      if (!(n.between_degrees <= apart || std::isunordered(n.between_degrees, apart)) && !urged) return false;
    }
    if (!w.room_ahead(man, n.room_back_m)) return false;
  }

  const uint32_t opponent = w.opponent(man);
  if (!urged) {
    if (!w.held(opponent, position, way, n.held_cone_degrees, n.held_reach_m)) return false;
    if (w.another_question(man)) {
      const float* at = w.position_of(opponent);
      if (n.beside_m > std::fabs(position[0] - at[0])) return false;
      if (!w.held(opponent, position, way, n.beside_cone_degrees, n.beside_reach_m) && std::fabs(position[2] - at[2]) > n.beside_across_m)
        return false;
    }
  }
  w.take_mate(mate);
  if (!urged) {
    const float speed = w.mate_speed();
    if (w.speed_of_km_h(n.mate_least_km_h) > speed) return false;
    const float facing = w.mate_facing();
    if (std::fabs(w.turn(way, facing)) > n.same_way_degrees) return false;
    const float to_man = w.bearing(ball, position);
    const float* heading = w.mate_heading();
    if (std::fabs(w.turn(to_man, facing)) > n.mate_turned_degrees) return false;
    if (std::fabs(w.turn(to_man, *heading)) > n.mate_turned_degrees) return false;
    const float distance = std::sqrt(from_ball);
    if (w.opponents_in_way(man, to_man, n.way_cone_degrees, distance)) return false;
  }

  // The opponents listed for the mate, nearest first.
  const float* at_mate = w.position_of(mate);
  const float sign = 0.0f <= position[2] - at_mate[2] || std::isunordered(0.0f, position[2] - at_mate[2]) ? 1.0f : -1.0f;
  w.read_list(mate);
  for (uint32_t k = 0; k < n.side_size; ++k) {
    const uint32_t other = w.listed(k);
    if (other > n.last_man) break;
    if (w.listed_value(other) > n.listed_near) break;
    const float* at = w.position_of(other);
    const float across = at[2] - at_mate[2];
    if (std::fabs(across) > n.listed_across_m) continue;
    if ((0.0f <= across || std::isunordered(0.0f, across) ? 1.0f : -1.0f) != sign) continue;
    if (!w.behind(position[0], at[0], n.listed_behind_m)) continue;
    const float apart = std::fabs(w.turn(way, w.mate_to_man(mate, other)));
    if (n.blocks_degrees <= apart || std::isunordered(n.blocks_degrees, apart)) return false;
  }
  return true;
}

}  // namespace pes::lanes
