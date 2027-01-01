// How long a man waits at a restart before he moves (0x140927AB0's rules), in seconds. No address of PES's here.
#pragma once

namespace pes::restart_walk {

inline constexpr float kNever = 3.4028234663852886e38f;  // the largest number: he stays
inline constexpr float kLonger = 1.5f;                   // for the two men the team names
// At the restarts 3 and 5 (OPEN their names), by his role on the side that takes it, else by the kind of his line.
inline float AtDeadBall(bool takers_side, int role, int line_kind) {
  if (!takers_side) return line_kind == 2 ? 8.0f : 12.0f;
  return role < 3 ? 7.0f : role < 6 ? 10.0f : 13.0f;
}
// At restart 2.
inline float AtRestartTwo(bool takers_side, bool told_to, int line_kind) {
  if (takers_side) return told_to ? 3.0f : 2.0f;
  return line_kind == 2 ? 2.0f : 3.0f;
}
inline float AtRestartFour(bool told_to) { return told_to ? 300.0f : 20.0f; }

}  // namespace pes::restart_walk
