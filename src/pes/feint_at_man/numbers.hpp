// The numbers of 0x14212C670: a move past an opponent who is close, decided against a number from 0 to 255.
#pragma once

#include <cstdint>

namespace pes::feint_at_man {

struct Numbers {
  float least_of_body = 10.0f;        // 0x140477130 of his body at least this
  int team_bytes_clear = 48;          // the team's bytes from +0xB6E8, all 0
  uint8_t least_of_match = 7;         // 0x140A3BFC0 must give more than this
  float opponent_within = 4.0f;       // the analysis' distance of the nearest opponent
  float move_within = 2.0f;           // 0x140A8F860 from the opponent's record to me
  float opponent_still_s = 0.2f;      // his record's word +0x1A: at least these frames
  float near_full = 1.0f;             // full weight up to here, none from move_within
  float chance_base = 15.0f, chance_near = 15.0f;  // of 255
  int late_from = 30;                 // 0x140A6BD60: in mode 1 nothing before this
  float late_share = 0.6000000238418579f;
  int twice_from = 35, thrice_over = 45;  // mode 3
  float twice = 2.0f, thrice = 3.0f;
  int answer_kind = 9;
};

}  // namespace pes::feint_at_man
