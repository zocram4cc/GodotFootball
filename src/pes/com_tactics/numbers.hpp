// Every number of the computer team's choice of a tactical change during a match (0x1406006D0).
#pragma once

namespace pes::com_tactics {

struct Numbers {
  int first_state = 3, states = 5;  // of the word at the match's clock + 0x1168
  int paused_question = 3;          // to 0x140A55D40
  int least_setting = 5;          // of what 0x140A60340 answers (INF: a difficulty level)
  int plans = 3;
  float wait_scale = 60.f;          // 0x140A6BCA0's minutes to seconds
  int last_choice = 9;              // the choices are 1..9
  int attacking_from = 5, attacking = 4, defending_from = 1, defending = 4;  // choices 5..8 and 1..4
  int keen_level = 3, keenest_level = 4, shy_level = 1, shyest_level = 0;    // of the team's word at +0x134
  float ninth_least = 0.5f, ninth_most = 0.2f;  // choice 9: +0x2F8 at least this and +0x2E4 at most that
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::com_tactics
