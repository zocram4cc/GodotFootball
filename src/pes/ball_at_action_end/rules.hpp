// Whether the ball will be by a man when what his body does is over (0x140677580). No address of PES's here. Metres, ticks.
#pragma once
#include <cmath>
#include <cstdint>

namespace pes::ball_at_action_end {

struct Numbers {
  int never_kind = 14;   // of what his body does (OPEN)
  float reach = 2.5f;
};

inline constexpr Numbers kPes{};

struct Place {
  float x, y, z;
};
struct Found {
  int32_t ticks_left = 0;
  Place ball{};
};

// `Man` answers: Kind(), FramesDone(), Frames(), KindIsPickedOut(), KindIsLetThrough(), TicksSinceTheLastEvent(), BallMoves(),
// TicksPerSecond(), BallInTicks(n), Stands().
template <class Man>
bool IsBallByAtTheEnd(Man& man, Found& found, const Numbers& n = kPes) {
  if (man.Kind() == n.never_kind || man.Frames() == 0) return false;
  if (man.KindIsPickedOut() && !man.KindIsLetThrough()) return false;
  const int left = man.Frames() - man.FramesDone();
  const int since = man.TicksSinceTheLastEvent();
  if (man.FramesDone() < man.Frames() && since < man.FramesDone()) return false;
  const Place moves = man.BallMoves();
  if (std::sqrt(moves.z * moves.z + moves.x * moves.x) == 0.0f) return false;
  if (left > static_cast<int>(man.TicksPerSecond()) || left <= 0) return false;
  const Place ball = man.BallInTicks(left + 1);
  const Place stands = man.Stands();
  const float dz = stands.z - ball.z, dx = stands.x - ball.x;
  if (!(n.reach > std::sqrt(dz * dz + dx * dx))) return false;
  found = {left, man.BallInTicks(left + 1)};
  return true;
}

}  // namespace pes::ball_at_action_end
