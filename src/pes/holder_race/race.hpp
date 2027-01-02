// Does their man on the ball get to where he and this man's way to a place cross, no later than this man (0x1405A1310)?
//
// The holder's way is 100 m along where he heads, the man's 25 m towards the place. They must cross, the holder must be within 5 m of the
// crossing (15 if the man has to turn more than 60 degrees), each plus a margin that grows with the holder's speed. Then the times are
// compared: the holder at a running pace, the man slower unless of the running body kind, and later by his reaction.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::holder_race {

// World: see pes_adapter.cpp.
template <typename World>
bool HolderGetsThereFirst(World& he, float extra_margin_m, const Numbers& n = {}) {
  const int holder = he.Holder();
  if (uint32_t(holder) > 21) return false;
  if (uint32_t(he.Him()) <= 21 && he.SquaredFromHolder(holder) > n.near_holder_m2) return false;
  he.StretchesTheHoldersWay(holder, n.look_along_m);
  const float speed = he.HolderSpeed(n.kmh_share);
  const float walking = n.hundred_m / (he.TicksPerSecond() * n.walking_s);
  const float running = n.hundred_m / (he.TicksPerSecond() * n.running_s);
  const float full = running * n.full_run_share;
  float share = 0.0f;
  if (!(walking >= speed)) share = !(speed >= full) ? (speed - walking) / (full - walking) : 1.0f;  // PES's sides for a speed that is not a number
  const float margin = share * n.margin_fast_m + n.margin_m + extra_margin_m;
  const float his_heading = he.HisHeading(n.kmh_share);
  const float to_place = he.StretchesHisWay(n.his_way_m);
  if (!he.TheWaysCross()) return false;
  const bool turns = std::fabs(he.Difference(his_heading, to_place)) > n.turned_over_deg;
  const float near = he.SquaredFromCrossingToHolder();
  const float reach = (turns ? n.reach_turned_m : n.reach_m) + margin;
  if (near > reach * reach) return false;
  const float holder_ticks = std::sqrt(near) / running;
  const int body = he.HisBodyKind();
  float his_pace = n.hundred_m / (he.TicksPerSecond() * n.his_s);
  if (body == n.running_body) his_pace = running;
  const float his_run = std::sqrt(he.SquaredFromCrossingToHim()) / his_pace;
  const float second = he.TicksPerSecond();
  const uint32_t delay = uint32_t(int64_t(second * (turns ? n.delay_turned_s : n.delay_s) + n.round));
  return !(holder_ticks > float(uint64_t(delay)) + his_run);
}

}  // namespace pes::holder_race
