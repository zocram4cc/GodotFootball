// Our own changes to how the computer plays, on the branch BetterPlay: PES's rules leave its best teams at about three goals a match. Each step can be
// switched on by itself (the setting better-play, a bit a step); with none the match is PES's.
#pragma once
#include <cstdint>

namespace pes::better_play {

enum Step : uint32_t {
  // From his own half a man plays the long ball high only to a mate who is free; else he looks for a shorter pass. PES plays it to whomever he has in
  // mind: of 652 such balls in 44 stock matches 40 in 100 arrived, and nearly always another mate stood wide open.
  kLongOnlyToAFreeMan = 1u << 0,
  // In the other half a pass forward stands before the one-two on his list. PES has it behind, so that the one-two always wins: in 80 stock matches
  // a shot followed within five touches on 37 in 100 passes forward in the last third, on 19 in 100 one-twos.
  kForwardBeforeOneTwo = 1u << 2,
  // In the other half he looks wider for a pass forward to the feet than his own course. In six stock matches, of 32,407 men ahead of him 128 were right for
  // it, and 809 more were turned down for nothing but standing more than 30 degrees off his course.
  kLooksUp = 1u << 3,
  // In the other half, an opponent right on him and no plan of his own, the safe pass is his last resort. PES leaves it off his list then, and he runs on
  // into the tackle: in 80 stock matches 7.7 balls a match are lost at the feet in the last third, against 11.4 shots.
  kPassesBeforeTheTackle = 1u << 4,
  kCalmUnderPressure = 1u << 1,  // pressed outside his own box, a man looks for a pass before he clears the ball
};

inline constexpr float kFreeFor_m = 6;  // provisional: no opponent nearer to a mate who is free for a long ball

inline constexpr float kLooksUpWithin_deg = 60;  // provisional: of his course; PES 30

inline uint32_t g_steps = 0;
inline bool Has(Step step) { return (g_steps & step) != 0; }

}  // namespace pes::better_play
