#include "curve.hpp"

#include <cmath>

namespace pes::curve_best {
namespace {

// The entry, with its fraction, that a place falls on; rounded as PES's sum rounds it.
float EntryOf(const Table& t, float place, const Numbers& n) {
  const float at = place * t.scale + n.middle;
  const float held = at > n.last ? n.last : std::fmax(0.0f, at);
  const float whole = float(int(held));
  return held - whole + whole;
}

}  // namespace

float ValueAt(const Table& t, float place, const Numbers& n) {
  const float at = EntryOf(t, place, n);
  const int i = int(at);
  if (i == int(n.last)) return t.entry[i].value;
  return (t.entry[i + 1].value - t.entry[i].value) * ((at - float(i)) * n.parts) / n.parts + t.entry[i].value;
}

Best BestBetween(const Table& t, float from, float to, const Numbers& n) {
  const float first = EntryOf(t, from, n), second = EntryOf(t, to, n);
  const float level = t.level * t.scale;
  Best best{t.level, 0.0f, from};
  float highest = level - ValueAt(t, from, n) * t.scale;
  const float at_to = level - ValueAt(t, to, n) * t.scale;
  if (at_to > highest) best.place = to, highest = at_to;

  if (std::fabs(second - first) < 1.0f) return best;
  const float low = std::fmin(first, second), high = std::fmax(first, second);
  int i = int(low);
  if (low - float(i) > n.whole) ++i;
  for (const int end = int(high); i < end; ++i) {
    const float here = level - t.scale * t.entry[i].value;
    if (here > highest) highest = here, best.place = t.entry[i + 1].place;  // the next entry's place, as PES has it
  }
  return best;
}

}  // namespace pes::curve_best
