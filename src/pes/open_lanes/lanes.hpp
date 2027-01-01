// The building of the table, in PES's order. No address of PES's in it.
#pragma once
#include <cstdint>

#include "numbers.hpp"
#include "table.hpp"

namespace pes::open_lanes {

// The opponents, deepest first in PES's sorting: a mark for each who is not already in another mark's shadow. Also the deepest man.
template <typename He>
void MarkTheOpponents(He& he, Table& table, const Numbers& n) {
  table.marks = 0;
  const float dir = he.Direction();
  float deep_x = -(dir * he.HalfLength()), deep_y = 0, deep_z = 0;
  for (int i = 0; i < he.OpponentCount(); ++i) {
    const uint32_t player = he.Opponent(i);
    if (he.IsLeftOut(player)) continue;
    const Vec3 at = he.BackOfHim(n.behind_him_m);
    bool covered = false;
    for (int m = 0; m < table.marks && !covered; ++m) covered = he.IsInShadowOf(table.mark[m], n);
    if (covered) continue;
    const int nth = table.marks;
    table.marks = nth + 1;
    table.mark[nth].player = int32_t(player);
    table.mark[nth].at = at;
    table.mark[nth].heading = he.BackHeading();
    if (at.x * dir > deep_x * dir) {
      deep_x = at.x;
      deep_y = at.y;
      deep_z = at.z;
    }
  }
  table.deepest = {deep_x, deep_y, deep_z};
}

// Each lane of a metre, from their end to his: where the furthest edge of a shadow crosses it.
template <typename He>
void FollowTheLanes(He& he, Table& table, const Numbers& n) {
  const float dir = he.Direction();
  table.best_gap = 0;
  table.lanes_filled = 0;
  table.direction = dir;
  he.MakeTheShadowEdges(n.shadow_side_deg);
  const float deepest_along = table.deepest.x * dir;
  for (int lane = 0; lane < kLanes; ++lane) {
    const float across = (float(lane) - n.half_lanes_m) * dir;
    const float end = dir * he.HalfLength();
    const Vec3 from{-end, 0, across}, to{end, 0, across};
    he.SetTheLane(from, to);
    Vec3 stops = from;
    for (int m = 0; m < table.marks; ++m) {
      he.CastTheShadow(table.mark[m], n.edge_m);
      for (int edge = 0; edge < 2; ++edge) {
        float along;
        if (!he.CrossesTheLane(table.mark[m], edge, along)) continue;
        const Vec3 hit{(to.x - from.x) * along + from.x, (to.y - from.y) * along + from.y, (to.z - from.z) * along + from.z};
        if (hit.x * dir > stops.x * dir) stops = hit;
      }
    }
    const float gap = deepest_along - stops.x * dir;
    if (!(gap <= table.best_gap)) {
      table.best_lane_end = stops;
      table.best_gap = gap;
    }
    const int nth = table.lanes_filled;
    table.lanes_filled = nth + 1;
    table.lane[nth] = stops;
  }
}

// The free end of the lane at `z`, between the two lanes beside it.
inline float LaneEndAt(const Table& table, float z, const Numbers& n) {
  const float v = table.direction * z + n.half_lanes_m;
  float lane = v > n.highest_lane ? n.highest_lane : (0.0f > v ? 0.0f : v);
  const float whole = float(int32_t(uint32_t(lane)));
  lane -= whole;
  lane += whole;
  const uint32_t nth = uint32_t(lane);
  if (nth == uint32_t(kLanes - 1)) return table.lane[kLanes - 1].x;
  const float part = (lane - float(int32_t(nth))) * n.metre_parts;
  return (table.lane[nth + 1].x - table.lane[nth].x) * part / n.metre_parts + table.lane[nth].x;
}

template <typename He>
void AddAStrip(He& he, Table& table, int nth_mark, int before, int after, float one, float other, const Numbers& n) {
  const float from = one > other ? other : one, to = one > other ? one : other;
  const Vec3 point = he.PointOfTheStrip(from, to);
  const float end = LaneEndAt(table, point.z, n);
  const float dir = table.direction;
  Strip& strip = table.strip[table.strips];
  ++table.strips;
  strip.nth = nth_mark;
  strip.mark_before = before;
  strip.mark_after = after;
  strip.from_z = from;
  strip.to_z = to;
  strip.widest_at = point;
  strip.free_to = dir * table.deepest.x - dir * end;
}

template <typename He>
void BuildTheTable(He& he, Table& table, const Numbers& n = kPes) {
  he.LookAtHisSide();
  he.ListTheOpponents();
  if (he.OpponentCount() == 0) return;  // nothing is written
  he.SortTheOpponents();
  MarkTheOpponents(he, table, n);
  FollowTheLanes(he, table, n);

  he.SortTheMarksAcross();
  table.strips = 0;
  const float dir = he.Direction();
  float last_z = -(dir * he.HalfWidth());
  int last = 255, count = 0;
  for (int m = 0; m < table.marks; ++m) {
    const int player = table.mark[m].player;
    AddAStrip(he, table, m, last, player, table.mark[m].at.z, last_z, n);
    last = table.mark[m].player;
    last_z = table.mark[m].at.z;
    count = m + 1;
  }
  AddAStrip(he, table, count, last, 255, dir * he.HalfWidth(), last_z, n);
}

}  // namespace pes::open_lanes
