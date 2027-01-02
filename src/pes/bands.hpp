// The straight ramps PES weighs everything with. The quotient is formed as PES forms it: another form is another last bit.
#pragma once

namespace pes {

struct Band {
  float from, to;
};

// 0 up to `from`, 1 from `to` on, straight between them. A NaN (of x or of the band) passes both tests, as in PES's inlined copies.
inline constexpr float Rise(float x, const Band& band) {
  if (band.from >= x) return 0;
  if (x >= band.to) return 1;
  return (x - band.from) / (band.to - band.from);
}
// 1 up to `from`, 0 from `to` on, straight between them.
inline constexpr float Fall(float x, const Band& band) {
  if (band.from >= x) return 1;
  if (x >= band.to) return 0;
  return (x - band.to) / (band.from - band.to);
}
inline constexpr float Clamped(float x, float low, float high) { return x > high ? high : low > x ? low : x; }

}  // namespace pes
