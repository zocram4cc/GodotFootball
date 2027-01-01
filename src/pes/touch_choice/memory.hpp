// What 0x1421139A0 reads and writes, as it lies in PES.
#pragma once
#include <cstddef>
#include <cstdint>

#include "../ball_flight/pes_memory.hpp"
#include "../vectors.hpp"

namespace pes::touch_choice {

using ball_flight::Vec3;

// What the choice is (+8 of what is handed in). The names are what the code does to get there (INF).
enum Kind : int32_t {
  kNone = 0,
  kKind21 = 21, kKind67 = 67, kKind68 = 68, kKind70 = 70, kKind71 = 71, kKind72 = 72, kKind73 = 73, kKind74 = 74, kKind75 = 75,
  kKind76 = 76, kKind77 = 77, kKind80 = 80, kKind87 = 87,
};

#pragma pack(push, 1)
struct Choice {
  uint8_t unknown_00[8];
  int32_t kind;
};

struct Detail {  // what goes with the choice
  uint8_t unknown_000[0x8D4];
  int32_t cue;  // OPEN; 25 here
  uint8_t unknown_8D8[0xFD9 - 0x8D8];
  uint8_t reached_first;  // 0xFD9, INF
  uint8_t unknown_FDA[0x1995 - 0xFDA];
  uint8_t frames;  // 0x1995
  uint8_t b1996, b1997, b1998, b1999, b199A, b199B, b199C;
  uint8_t unknown_199D[0x19A0 - 0x199D];
  Vec3 point;  // 0x19A0
  uint8_t held;  // 0x19AC, OPEN
};

struct Mind {  // the big record handed in last
  uint8_t unknown_0000[0x1304];
  uint32_t tick;  // 0x1304
  int32_t age;    // 0x1308
  uint8_t unknown_130C[0x1312 - 0x130C];
  uint8_t b1312;
  uint8_t unknown_1313[0x1322 - 0x1313];
  uint8_t b1322;
  uint8_t unknown_1323[0x1329 - 0x1323];
  uint8_t b1329;
  uint8_t unknown_132A[2];
  uint8_t b132C;
  uint8_t unknown_132D[0x133A - 0x132D];
  int16_t w133A;
  uint8_t unknown_133C[0x1390 - 0x133C];
  uint8_t b1390;
  uint8_t unknown_1391[0x139B - 0x1391];
  uint8_t b139B;
};
#pragma pack(pop)
static_assert(offsetof(Detail, cue) == 0x8D4 && offsetof(Detail, reached_first) == 0xFD9 && offsetof(Detail, frames) == 0x1995 &&
              offsetof(Detail, b199C) == 0x199C && offsetof(Detail, point) == 0x19A0 && offsetof(Detail, held) == 0x19AC);
static_assert(offsetof(Mind, w133A) == 0x133A && offsetof(Mind, b139B) == 0x139B);

// The locals PES hands to its own rules by address. They lie on the PES stack.
struct Locals {
  int32_t frames;            // in and out of most of the rules: how many frames from now
  int32_t waited_58;         // of 0x140586A10
  int32_t v50, v68, delay, order, kind_80;
  uint8_t a, b;              // what 0x14058BCF0 and 0x14058BD90 say besides
  uint8_t b74, b75, b76, b77, b78;
  uint64_t aim;
  Vec3 ahead, velocity, point;
  alignas(16) uint8_t work_a[0x70];   // OPEN: two records 0x1406B4580 is handed
  alignas(16) uint8_t work_b[0x150];
};

}  // namespace pes::touch_choice
