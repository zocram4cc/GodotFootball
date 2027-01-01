// The numbers of 0x140670B80 (metres).
#pragma once

namespace pes::point_near_play {

struct Numbers {
  float before_deep = 5.f;                   // short of field +0x18
  float inside_box = 2.f, outside_box = 5.f;  // of field +0x14: the width narrows from +5 to -2 as the spot goes up
  float across = 14.f;                       // from the analysis' spot
  float hundred = 100.f;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::point_near_play
