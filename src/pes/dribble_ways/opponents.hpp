// Where will the opponents near him be, and which one stands in his way? Every opponent near enough is led by his own velocity, more the
// farther he is. Among those in front, the one whose circle the next 10 m enter first is kept, with a point to pass him on either side.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "angle.hpp"
#include "numbers.hpp"

namespace pes::dribble_ways {

using carrier::Vec3;

// PES's list, as 0x14212DC80 fills it
struct Opponent {
  uint32_t player;
  float moves;     // metres he covers in the frames he is led by
  float distance;  // from the dribbler, now
  float bearing;   // degrees, from the dribbler to him
  uint32_t frames;  // he is led by
  Vec3 place, later;
  float reach;     // metres beyond 10 that he was looked at for
};
struct Opponents {
  Vec3 from;
  float from_bearing;  // from the dribbler himself to `from`
  uint32_t count;
  Opponent man[11];
  uint32_t in_the_way;  // 255: nobody
  float circle, distance, bearing;
  Vec3 later;
  Vec3 pass_side[2];  // where to go past him
};
static_assert(sizeof(Opponent) == 0x30 && offsetof(Opponents, man) == 0x14 && offsetof(Opponents, in_the_way) == 0x224 &&
              offsetof(Opponents, pass_side) == 0x240 && sizeof(Opponents) == 0x258);

inline constexpr uint32_t kNobodyInTheWay = 255;

// How alert he is to men at a distance, 1 to 3: by the level, at levels 1 and 2 by an ability of his.
template <typename He>
float Alertness(He& he, const Numbers& n) {
  const int level = he.Level();
  if (level == 0) return n.notice_easy;
  if (level < 0 || level > 3) return n.notice_full;
  if (level == 3) return n.notice_level_three;
  const float low = he.RangeCentre() - he.RangeWidth() * n.half;
  const float high = he.RangeWidth() * n.half + he.RangeCentre();
  const float value = he.Ability();
  const float span = n.notice_full - n.notice_easy;
  if (low >= value) return n.notice_full - span;  // one that is not a number is weighed on, as PES does
  if (value >= high) return n.notice_full;
  const float share = (value - high) / (low - high);
  return n.notice_full - (share + share);
}

template <typename He>
void ListTheOpponents(He& he, const Numbers& n, Opponents& list, const Vec3& from, uint32_t frames) {
  if (&list.from != &from) list.from = from;
  list.from_bearing = he.BearingFromHim(from);
  list.count = 0;
  list.in_the_way = kNobodyInTheWay;
  list.circle = list.distance = list.bearing = 0.f;
  list.later = list.pass_side[0] = list.pass_side[1] = Vec3{0.f, 0.f, 0.f};

  const float usual = n.notice_length / Alertness(he, n);
  float first = 1.f;  // the share of the way at which the first circle begins
  for (uint32_t i = 0; i < he.NearCount(); ++i) {
    he.TakeNear(i);
    float bearing = he.Bearing(list.from, he.Place());
    float reach = usual;
    if (he.OutOfIt()) reach = n.sleepy;  // what the two flags are: OPEN
    if (he.Watched()) reach = n.watched;  // what 0x140A638C0 asks: OPEN
    if (he.NearDistance() > reach + n.notice_length) break;  // the near ones are sorted by distance

    Opponent man{};
    man.player = he.NearPlayer();
    man.place = he.Place();
    man.distance = he.Distance(list.from, man.place);
    float share = 0.f;
    if (!(man.distance <= 0.f)) share = !(man.distance >= n.lead_length) ? (man.distance - 0.f) / n.lead_length : 1.f;
    man.frames = uint32_t(int64_t(float(frames) * share));
    const float ticks = float(man.frames);
    const Vec3 by = he.Velocity();
    man.later = {ticks * by.x + man.place.x, ticks * by.y + man.place.y, ticks * by.z + man.place.z};
    man.moves = he.Distance(man.place, man.later);
    man.bearing = bearing;
    man.reach = reach;
    list.man[list.count++] = man;

    float off = bearing - he.AttackingDirection();
    if (std::fabs(off) > n.half_circle) off = off - (0.f <= off ? 1.f : -1.f) * n.full_circle;
    if (!(n.in_front > std::fabs(off))) continue;

    Vec3 ahead = from;
    he.Move(ahead, he.AttackingDirection(), n.way_length);
    const float grown = man.distance * n.circle_per_metre;
    const float circle = grown > n.circle_least ? grown : n.circle_least;
    float enters = 0.f, leaves = 0.f;
    if (he.CircleHits(enters, leaves, from, ahead, man.later, circle) <= 0) continue;
    if (!(enters > n.behind_allowed) || !(first > enters)) continue;
    // PES: a circle begun behind him and not ending on the way still counts as the first found, without filling anything
    if (!(enters >= 0.f) && (!(1.f > leaves) || !(leaves > 0.f))) {
      first = enters;
      continue;
    }
    list.in_the_way = man.player;
    list.later = man.later;
    list.distance = man.distance;
    list.bearing = man.bearing;
    list.circle = circle;
    list.pass_side[0] = list.pass_side[1] = Vec3{0.f, 0.f, 0.f};
    Vec3 tangent[2] = {};
    if (he.Tangents(tangent, from, list.later, circle)) {
      list.pass_side[0] = tangent[0];
      list.pass_side[1] = tangent[1];
    } else {
      const float way = he.Bearing(from, ahead);
      list.pass_side[0] = list.pass_side[1] = from;
      float angle = OneTurnOf(n, way + n.quarter_circle);
      he.Move(list.pass_side[0], angle, n.beside);
      angle = OneTurnOf(n, way - n.quarter_circle);
      he.Move(list.pass_side[1], angle, n.beside);
    }
    first = enters;
  }
}

}  // namespace pes::dribble_ways
