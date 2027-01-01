// One step of a figure towards another.
#pragma once

#include "numbers.hpp"

namespace pes::eased_step {

// 1 while `measure` is within `full`, falling to 0 at none_from.
float Share(float measure, float full);
// The step: the gap, whichever way it points, over `turns`, times the share. PES adds it upwards only.
float Step(float target, float current, float turns, float share);

}  // namespace pes::eased_step
