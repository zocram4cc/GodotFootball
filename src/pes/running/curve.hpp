// How a running man bends his run and leans into the curve.
#pragma once
#include "numbers.hpp"

namespace pes::running {

// Of the turn he wants, what he makes in a sixtieth of a second. Degrees; to the left and to the right have different signs.
float BendsBy(float turn, float pace, float highest_pace, bool at_ease, float ticks_per_second, const Numbers& = kPes);

// Degrees.
struct Lean {
  float legs = 0, chest = 0;
};

// The owner's settings, freemove.runLoopBank.
struct LeanLimits {
  float legs, chest;      // when he leans fully
  float full_at_perS;     // the turn that takes
};

struct Bend {
  float pace;
  float step, steps_per_second;  // what BendsBy gave him
  float turn;                    // what is left to turn to his target
};
// The curve of a man who speeds up straight ahead: his motion has none of its own.
Bend BendWhileSpeedingUp(const Bend& bend, const Numbers& = kPes);

Lean LeanIntoTheCurve(const Lean& now, const Bend& bend, const LeanLimits& limits, int whole_ticks_per_second, const Numbers& = kPes);
// Between two runs he straightens up again.
Lean StraightenUp(const Lean& now, float ticks_per_second, const Numbers& = kPes);

}  // namespace pes::running
