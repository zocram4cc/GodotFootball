// The numbers of the feint's first two questions, as PES has them in its program.
#pragma once

namespace pes::feint_choice {

struct Numbers {
  int move_act = 4;               // the act of an aimed move (INF); PES keeps it from being tried again for a second
  int barred_motion = 7;          // motion +0x5D0 (OPEN which motion)
  int barred_clip = 18, barred_clip_from = 15, barred_clip_to = 17;  // clip motion (OPEN), 15 to 17 and 18
  int event_asked_for = 6;        // OPEN which event
  int level_index = 4, level_at_least = 2;  // 141B92460(4) (OPEN what it answers)
  float opponent_within = 10.f;   // what 140A4DCC0 answers must not be above this (OPEN unit, INF metres)
  int attack_state_feinting = 3, attack_state_some = 4;  // what 141052E30 answers (OPEN)
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::feint_choice
