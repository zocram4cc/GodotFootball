// How many of the match's frames a motion of PES's takes to reach one of its keys, played at a speed. 0x1406B1F00.
#pragma once
#include <cstdint>

namespace pes::key_frames {

struct Numbers {
  int bias = 517;               // a key's time is kept plus this, in 10 bits
  float key_ticks = 2.0f;       // a stored step is this many sixtieths of a second
  float sixtieths = 60.0f;
};

inline constexpr Numbers kNumbers{};

class Match {
 public:
  virtual uint32_t KeyWord() = 0;   // the second word of the key's record
  virtual float FpsAsFloat() = 0;
};

inline int32_t FramesToKey(Match& match, float speed) {
  const int16_t time = int16_t(uint16_t(((match.KeyWord() >> 10) & 1023) - kNumbers.bias));
  float fps = match.FpsAsFloat();
  if (!(0.0f < speed)) speed = 1.0f;
  if (!(0.0f < fps)) fps = match.FpsAsFloat();
  const float per_sixtieth = fps / kNumbers.sixtieths;
  return int32_t(float(time) * kNumbers.key_ticks / speed * per_sixtieth + 0.5f);
}

}  // namespace pes::key_frames
