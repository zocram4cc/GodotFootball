// May one of the 40 input slots be taken up? (0x140521930 asks.) No football in it: whose slot it is, and whether the man it would steer is free.
#pragma once
#include <cstdint>

namespace pes::support_place {

// The slot's handle: a tag in the low 16 bits, an owner in the high 32. `current` is PES's owner of the moment (0: none), `tag` the tag it goes with.
inline bool HandleAllows(uint64_t handle, uint32_t current, uint16_t tag) {
  const uint64_t owner = handle >> 32;
  if (current == 0) return owner != 0;
  return uint16_t(handle) != tag || owner != current;
}

}  // namespace pes::support_place
