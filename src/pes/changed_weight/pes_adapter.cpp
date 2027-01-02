// A setting taken over when it changed (0x140A5C4B0). See README.md.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

namespace {

using pes::At;

enum { RCX = 1 };

struct Setting {
  float value[4];  // 0x0: three and one
  float weight;    // 0x10, held within 0 and 1
  float last_value[3];
  float last_fourth;  // 0x20
  float last_weight;  // 0x24
  uint8_t changed;    // 0x28
};

void TakeOverWhenChanged(PesState& s) {
  Setting& t = At<Setting>(s.gpr[RCX]);
  if (t.last_weight == 0.0f && t.weight == 0.0f) return;
  if (t.value[0] == t.last_value[0] && t.value[1] == t.last_value[1] && t.value[2] == t.last_value[2] && t.value[3] == t.last_fourth &&
      t.weight == t.last_weight)
    return;
  const float weight = t.weight;
  t.weight = weight > 1.0f ? 1.0f : (0.0f > weight ? 0.0f : weight);
  t.changed = 1;
  for (int k = 0; k < 3; ++k) At<uint32_t>(s.gpr[RCX] + 0x14 + 4 * k) = At<uint32_t>(s.gpr[RCX] + 4 * k);
  At<uint32_t>(s.gpr[RCX] + 0x20) = At<uint32_t>(s.gpr[RCX] + 0xC);
  At<uint32_t>(s.gpr[RCX] + 0x24) = At<uint32_t>(s.gpr[RCX] + 0x10);
}

}  // namespace

PES_REPLACE(140A5C4B0, TakeOverWhenChanged, {s.gpr[RCX], 0x29})
