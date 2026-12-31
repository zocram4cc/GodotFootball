// What a man does while his side has the ball and he is not the man at it: PES's numbers and the rules that need no look at the match. A man of the
// field decides nothing himself; almost all of it is the goalkeeper's: where he waits, and how he gets rid of a ball he has. No address of PES's here.
#pragma once
#include <cstdint>

#include "../pes_names.hpp"

namespace pes::side_has_ball {

using namespace pes::defence;  // PES's names of actions and motions

inline int FieldMan(int order) { return order != kNothing ? order : kBasePosition; }

// With the ball in his hands.
inline constexpr uint32_t kHeldAtMost_s = 5;       // in play: then he punts it
inline constexpr uint32_t kWaitsWhileOut_s = 2;    // with play stopped: so long before he picks a man
inline constexpr float kNobodyNear_m = 20.0f;      // the nearest opponent farther: he may put it at his feet instead
inline constexpr float kFacingItAway_deg = 30.0f;  // out for a goal kick's sake (stop reason 5): turned less than this from it, he throws at once
// Looking for a man to give it to.
inline constexpr float kTurnedForward_deg = 15.0f;  // he first turns that near to the way his side attacks
inline constexpr float kFacingHim_deg = 45.0f;      // a man farther off the way he faces is not thrown to
inline constexpr float kNearHisPlace_m = 15.0f;     // nor one farther than this from the place he is making for
inline constexpr float kFreeAhead_s = 0.1f;         // free of opponents looked this far ahead,
inline constexpr float kFreeToThrow_m = 10.0f;      // by this much for a throw,
inline constexpr float kFreeToKick_m = 5.0f;        // and by this much for a low punt
inline constexpr uint32_t kWaitsForTheNear_s = 4;   // a near man is not thrown through to before he has held it so long
inline constexpr float kNearThrow_squared = 1024.0f;  // 32 m
// The man who is shown for it (the side's own asking).
inline constexpr float kThrowReach_m = 30.0f, kLongThrowReach_m = 40.0f;  // the second with the skill GK Long Throw
inline constexpr int kForwardPositions = 7;                              // from left wing... of the positions, the ones a punt is aimed at
inline constexpr float kHigherThanThis_loses = 180.0f;  // of the best forward's ability: below it the Low Punt's kick is taken (OPEN which ability)

// Skills, by PES's number of them.
inline constexpr uint32_t kGkLowPunt = 1u << 18, kGkLongThrow = 1u << 20;

}  // namespace pes::side_has_ball
