// Our own changes to how the computer plays, on the branch BetterPlay: PES's rules leave its best teams at about three goals a match. Each step can be
// switched on by itself (the setting better-play, a bit a step); with none the match is PES's.
#pragma once
#include <cstdint>

namespace pes::better_play {

enum Step : uint32_t {
  kCalmBuildUp = 1u << 0,  // pressed outside his own box, a man looks for a pass before he clears the ball
};

inline uint32_t g_steps = 0;
inline bool Has(Step step) { return (g_steps & step) != 0; }

}  // namespace pes::better_play
