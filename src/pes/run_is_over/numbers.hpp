// Every number of "is this man's run over" (PES's 0x140632E70). Values are PES2021.exe's.
#pragma once
#include <cstdint>

namespace pes::run_is_over {

struct Numbers {
  int32_t running = 52;                   // what the record holds for a man whose run lasts (+0xA2A0)
  float ball_high_m = 1.5f;
  float carrier_near_squared_m2 = 9;      // 3 m
  float same_line_deg = 45;
  int patience_s = 2;
  float far_unknown = 25;                 // of 0x1404C8EA0's answer
};

inline constexpr Numbers kPes{};

// The kinds of run (the record's +0xB88C) the rules tell apart; what each is is OPEN.
inline constexpr uint16_t kKindThree = 3, kKindFour = 4, kKindFive = 5, kKindSeven = 7;

}  // namespace pes::run_is_over
