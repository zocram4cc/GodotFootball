// One step of an object of PES's that the match keeps: outside four play states it does its work, then shows its numbers elsewhere. What the
// object is: OPEN. No address of PES's here (pes_adapter.cpp).
#pragma once
#include <cstddef>
#include <cstdint>

namespace pes::object_tick {

#pragma pack(push, 1)
struct Shown {  // where the numbers are put
  uint8_t unknown_00[0x6C];
  uint32_t u6C, u70, u74, u78;
};

struct Object {
  uint8_t unknown_000[0x0C];
  uint32_t u0C, u10;
  uint8_t unknown_014[0x28 - 0x14];
  uint32_t u28;
  uint8_t unknown_02C[0x40 - 0x2C];
  uint32_t u40;
  uint8_t unknown_044[0x6C - 0x44];
  uint32_t u6C;
  uint8_t unknown_070[0x9C - 0x70];
  uint8_t u9C;
  uint8_t unknown_09D[0xD0 - 0x9D];
  uint64_t uD0;
  uint32_t uD8;
  uint32_t uDC;  // read before it is cleared with the one beside it
  uint8_t unknown_0E0[0x3C0 - 0xE0];
  Shown* shown;
};
#pragma pack(pop)
static_assert(offsetof(Object, u9C) == 0x9C && offsetof(Object, uD0) == 0xD0 && offsetof(Object, uDC) == 0xDC &&
              offsetof(Object, shown) == 0x3C0 && offsetof(Shown, u78) == 0x78);

class Match {
 public:
  virtual void First() = 0;       // 0x14050D610
  virtual int PlayState() = 0;    // match +0x1168
  virtual void Rule50B490() = 0;
  virtual bool Rule50B9B0() = 0;
  virtual void Rule50EEE0() = 0;
};

void Step(Match& match, Object& object);

}  // namespace pes::object_tick
