// The goalkeeper's thought of a long pass (PES's rules). No address of PES's here; `Keeper` is the man as pes_adapter.cpp shows him.
#pragma once

namespace pes::carrier_keeper_pass {

struct Numbers {
  float opponent_near_m = 15;     // an opponent this near him, both placed a quarter second on, makes it urgent
  float held_urgent_s = 3;        // as does holding the ball this long
  float searches_after_s = 2.5f;  // else he looks for a man after this, or at once when a flag of what he sees says so
};

inline constexpr Numbers kPes;

template <class Keeper>
void ThinkOfALongPass(Keeper& he, const Numbers& n = kPes) {
  he.NoteTheThought();
  const bool urgent = he.IsUrgent(n);
  if (!he.HasAMateInMind()) {
    if (!urgent && !he.HasHeldTheBallASecond()) return;
    if (!urgent && !he.IsTimeToLook(n)) return;
    if (!he.FindsAMate(urgent)) return;
  }
  he.PassHigh();
}

}  // namespace pes::carrier_keeper_pass
