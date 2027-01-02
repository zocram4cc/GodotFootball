// The thought of a one-two (PES's rules). No address of PES's here; `Man` is the man as pes_adapter.cpp shows him. Every number is here.
#pragma once
#include <cstdint>

namespace pes::carrier_one_two_pass {

struct Numbers {
  float turned_from_the_attack_deg = 90;  // facing so far from the attack, he wants somebody ahead of him
  float look_ahead_m = 6;                 // how far ahead he looks for him
  float ahead_in_s = 0.3f;
};

inline constexpr Numbers kPes;

// Pass to feet and run on: to the mate PES picks, if he can run on to get it back.
template <class Man>
void ThinkOfAOneTwo(Man& he, const Numbers& n = kPes) {
  const bool somebody_ahead = he.IsSomebodyAhead(n);
  if (he.IsTurnedFromTheAttack(n.turned_from_the_attack_deg) && !somebody_ahead) return;
  if (!he.CanRunOn()) return;
  if (he.FindTheMate()) he.PassAndRun();
}

// The mate of a one-two (0x142126A80): of his side's men, the one farthest forward first, the first who can give the ball back; 255 if none can.
template <class Man>
uint32_t TheFirstWhoCanGiveItBack(Man& he) {
  constexpr uint32_t kNobody = 255;
  for (int rank = 0; rank < he.MenByForwardness(); ++rank) {
    const uint32_t mate = he.ManByForwardness(rank);
    if (he.CanGiveItBack(mate)) return mate;
  }
  return kNobody;
}

}  // namespace pes::carrier_one_two_pass
