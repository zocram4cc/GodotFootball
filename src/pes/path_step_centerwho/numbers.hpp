// The numbers of 0x140A75C40, PES's own. Metres a frame and metres.
#pragma once

namespace pes::path_step {

inline constexpr float kSlowest = 0.07500000298023224f, kHeadingStep = 0.6944444179534912f, kNearEnd = 0.699999988079071f,
                       kOffGoal = 1.2000000476837158f, kArrived = 0.05000000074505806f, kOnSpot = 1.1920928955078125e-07f,
                       kSameAim = 0.10000000149011612f, kHalfStep = 0.5f;

enum Answer : int { kGoing = 0, kThere = 1, kNotThere = 2, kHeld = 3, kClose = 4 };

}  // namespace pes::path_step
