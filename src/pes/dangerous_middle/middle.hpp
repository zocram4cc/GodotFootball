// PES's rule. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::dangerous_middle {

// A place so many frames on, moving so far each frame.
float After(float at, float per_frame, unsigned frames);
unsigned Frames(float fps, const Numbers& numbers = kPes);
bool IsDeep(float up, float direction, float box_line, const Numbers& numbers = kPes);
bool IsCentral(float across, float box_half_width, const Numbers& numbers = kPes);

}  // namespace pes::dangerous_middle
