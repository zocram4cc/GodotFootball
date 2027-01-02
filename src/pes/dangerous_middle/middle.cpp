#include "middle.hpp"

#include <cmath>

namespace pes::dangerous_middle {

float After(float at, float per_frame, unsigned frames) { return float(frames) * per_frame + at; }
unsigned Frames(float fps, const Numbers& n) { return unsigned(long(fps * n.ahead_seconds + 0.5f)); }
bool IsDeep(float up, float direction, float box_line, const Numbers& n) { return n.up_to - box_line > up * direction; }
bool IsCentral(float across, float box_half_width, const Numbers& n) { return box_half_width - n.inside_box_side > float(std::abs(double(across))); }

}  // namespace pes::dangerous_middle
