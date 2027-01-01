#include "weight.hpp"

namespace pes::forward_weight {

float Along(float up, float from, float to) {
  if (from >= up) return 0;
  return up >= to ? 1.0f : (up - from) / (to - from);
}

float From(float start, float direction, float half_length, const Numbers& n) {
  const float at = direction * start, latest = half_length / n.start_part;
  return at < latest ? at : latest;
}

float To(float full, float direction, float box_line, const Numbers& n) {
  const float at = full * direction, latest = box_line - n.short_of_box;
  return at < latest ? at : latest;
}

}  // namespace pes::forward_weight
