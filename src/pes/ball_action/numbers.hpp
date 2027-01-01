#pragma once
#include <cstdint>

namespace pes::ball_action {

struct Numbers {
  float ball_up_m = 0.5f;         // a ball higher than this is tried as a high one
  float answer_left_s = 0.4000000059604645f;  // seconds left of the other man's motion when it says no end
};

// What is chosen, PES's numbers; OPEN what each one is on the pitch.
enum Action : int32_t { kNone = 0, k21 = 21, k62 = 62, k67 = 67, k68 = 68, k70 = 70, k71 = 71, k72 = 72, k73 = 73, k74 = 74, k76 = 76, k77 = 77 };

}  // namespace pes::ball_action
