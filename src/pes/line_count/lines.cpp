#include "lines.hpp"

namespace pes::line_count {

Line LineOf(int role, const Numbers& numbers) {
  if (role >= numbers.first_midfield && role <= numbers.last_midfield) return Line::kMidfield;
  if (role >= numbers.first_forward && role <= numbers.last_forward) return Line::kForward;
  return Line::kBack;
}

}  // namespace pes::line_count
