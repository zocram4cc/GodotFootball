// Who scored, whether it is an own goal, and who assisted: PES's rules, from the last touches of the ball, newest first.
// Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <cstdint>
#include <span>

namespace pes::goal {

// What a touch was, PES's numbers. 1 to 7 are played on purpose; 10 to 13 are the ball striking a man.
enum class Kind : int {
  kNothing = 0, kPass = 1, kShot = 5, kLastOnPurpose = 7, kHands = 10, kBody = 13,
  kNoMan = 14,   // it struck something that is no man
  kPlaced = 17,  // it lay ready for a restart
};
struct Man {
  int side = 0, number = 0;
  bool operator==(const Man&) const = default;
};
struct Touch {
  Kind kind = Kind::kNothing;
  bool by_a_man = false;
  Man man;
  Man listed;  // him as PES's teams list him: nobody (side 2, number 255) when he is not on them
  int listed_side = 0;  // of his place in that list, 0 for nobody
  uint32_t frame = 0;
  float x = 0, z = 0;  // where the ball was, metres
  bool is_marked = false;  // INF: PES sets it on a shot that will go in
};
struct Situation {
  std::span<const Touch> touches;  // PES remembers eight
  float forward[3] = {};  // each side's attacking direction along the pitch; the third is what PES reads for any other side
  float Forward(int side) const { return forward[uint32_t(side) < 2 ? side : 2]; }
  float half_length = 0, goal_half_width = 0;  // metres
  float ball_x = 0, frames_per_second = 0;
  uint32_t now = 0;
};

inline constexpr int kLastTouch = -1;
// The touch that counts as the goal: its place among the touches, or kLastTouch for the one handed in.
int WhoScored(const Situation& at, const Touch& last);
// The assist's place among the touches, or kNoAssist.
inline constexpr int kNoAssist = -1;
int WhoAssisted(std::span<const Touch> touches, Man scorer, uint32_t frames_per_second);

}  // namespace pes::goal
