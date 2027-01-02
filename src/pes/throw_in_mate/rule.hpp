// To whom he throws in (0x142135700): the first mate, in PES's order, within the throw's reach with a clear way to him.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::throw_in_mate {

inline constexpr uint32_t kNobody = 255, kEveryone = 22;

template <class He>
uint32_t Mate(He& he, const Numbers& n) {
  he.LookAtThem(n.note);
  for (uint32_t i = 0; i < 11; ++i) {
    const uint32_t mate = he.Listed(i);
    if (mate >= kEveryone || mate == he.Me()) continue;
    if (!he.CanGetIt(mate) || !he.TeamAllows(mate)) continue;
    he.LookAt(mate);
    const float length = he.DistanceTo(mate);
    const float nearest = he.NearestThrow(), farthest = he.FarthestThrow();
    if (nearest > length || length >= farthest) continue;
    const bool backwards = he.End() * he.HisX() - n.behind_m > he.End() * he.MateX();
    if (backwards && he.IsMarked(mate, n.marked_squared)) continue;

    float part = 0.f;  // of the way from the nearest throw to the farthest
    if (nearest < length) part = length < farthest ? (length - nearest) / (farthest - nearest) : 1.f;
    float room = part * n.room_more_m + n.room_m;
    if (backwards) room *= n.back_room;
    if (he.IsTheWayClear(mate, room, n)) return mate;
  }
  return kNobody;
}

}  // namespace pes::throw_in_mate
