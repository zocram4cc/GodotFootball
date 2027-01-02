// The object follows a point that belongs to one man (the man with the ball, or whom the teams name). It keeps the last two of what it
// sees, how soon he can be there, and drops it all when somebody else has just done something with the ball. PES's 0x14092FF60.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::tracked_point {

// the man looked for: in the team looked at, and in one of the states that count
template <typename He>
bool IsHeTheOne(He& he, const Numbers& n, int man) {
  const int state = he.StateOf(man);
  if (he.RecordEvent(man) == n.event) return true;
  if (he.RecordKind(man) != n.record_kind) return false;
  return static_cast<uint32_t>(state) <= n.last_state && (n.states >> (state & 63) & 1);
}

template <typename He>
void FollowTheMan(He& he, const Numbers& n, int team, int man) {
  he.TakeHisPoint(man);
  if (!(he.PointHeight() >= 0.f)) {  // here and below: a height that is not a number counts as under the ground, as in PES
    if (!he.Changed() && man != he.Own()) he.Drop();
    return;
  }
  if (team == he.OwnTeam()) {
    if (he.HisPointIsMeantFor(man) != he.Own()) return;
    const int ticks = he.TicksTo(he.HisPoint());
    const int left = ticks - he.TicksOfMan(man);
    he.KeepTheTime(left >= 0 ? left : 0);
    he.KeepThePoint();
    return;
  }
  he.AngleFromTheBall();  // PES works it out and does not use it
  const int ticks = he.TicksTo(he.HisPoint());
  const int left = ticks - he.TicksOfMan(man);
  he.KeepTheTime(left >= 0 ? left : 0);
  he.KeepThePoint();
  if (!(he.SecondPointHeight(he.HisPoint()) >= 0.f)) {
    he.KeepTheSecondTime(-1);
    return;
  }
  const int second = he.TicksToTheSecond();
  he.KeepTheSecondTime(second - he.TicksOfMan(man));
}

template <typename He>
void Track(He& he, const Numbers& n) {
  he.Begin();
  if (he.Happening(n.event)) {
    if (!he.IsOver(n.event_over)) he.TakeOverWhatIsNew(n.last_player);
    he.SetChanged();
  }
  const int team = he.TeamLookedAt();
  const uint32_t man = he.WhoItIsAbout(n.last_player, team);
  bool found = false;
  if (man <= n.last_player) {
    for (int k = 0; k < 11 && !found; ++k) {
      const int at = team * 11 + k;
      if (static_cast<uint32_t>(at) > n.last_player || !he.Playing(at) || man != static_cast<uint32_t>(at)) continue;
      if (!IsHeTheOne(he, n, at)) continue;
      found = true;
      FollowTheMan(he, n, team, at);
    }
  }
  if (!found && !he.Changed() && he.Own() != 255) he.Drop();
  if (he.DeedWithin(n.first_deed, n.deeds, n.deed_age)) he.Drop();
}

}  // namespace pes::tracked_point
