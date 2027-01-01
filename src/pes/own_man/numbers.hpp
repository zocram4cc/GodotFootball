#pragma once
namespace pes::own_man {

struct Numbers {
  int bench_from = 11;           // sheet numbers from here are on the bench
  int sheet_slots = 40;
  int last_defensive_role = 4;   // positions 1..4: defenders and the holding midfielder; 0 is the keeper
  int last_role = 12;
  int half_time = 2, second_half = 3;  // INF: the period the match is in
  int behind_at_half_time = 2;   // goals behind that bring him on at half time
  int earliest_minute = 15;      // INF: of the half: before it, not for the score
  int any_score_minute = 25;     // from it, whatever the score
  int fresh_condition = 30;      // INF: under it a man's worth is lowered
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::own_man
