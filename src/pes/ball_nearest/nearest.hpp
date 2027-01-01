// At which tick does the ball pass nearest a place (0x140A54910)? Its way is searched piece by piece: up to the next of three ticks PES names
// (0x140A6CF10), then the rest after it. No numbers but those three.
#pragma once

namespace pes::ball_nearest {

// World: BreakTick(k), NearestInPiece(from, to), NearestAfter(from, to), IsFartherThan(tick, other).
template <typename World>
int NearestTick(World& he, int from, int to) {
  constexpr int kBreaks = 3;
  if (from >= to) return from;
  int end = to;
  for (int k = 0; k < kBreaks; ++k) {
    const int at = he.BreakTick(k);
    if (at > from) {
      end = at;
      break;
    }
  }
  const int here = he.NearestInPiece(from, end);
  if (end == to) return here;
  const int later = he.NearestAfter(end + 1, to);
  return he.IsFartherThan(here, later) ? later : here;
}

}  // namespace pes::ball_nearest
