// The thought of playing to a man who asks for the ball (PES's rules). No address of PES's here; `Man` is the man on the ball as
// pes_adapter.cpp shows him, and the answer is written through him.
#pragma once
#include <cstdint>

namespace pes::carrier_asked_for {

inline constexpr int kCallers = 11;  // PES's side keeps so many men who may be asking, in its order

// The first of them who asks and could have it. While a restart waits, a man no human steers counts even if he could not get it yet.
template <class Man>
void ThinkOfWhoAsksForIt(Man& he) {
  if (he.ARestartWaits() && !he.MayAnswerAtThisRestart()) return;
  if (he.DoesNotAnswer()) return;
  for (int i = 0; i < kCallers; ++i) {
    const uint32_t mate = he.Caller(i);
    if (!he.IsAnotherMan(mate)) continue;
    const auto reach = he.Reach(mate);
    if (!(he.CanGetIt(reach) || (he.ARestartWaits() && (!he.IsSteeredByAHuman(mate) || he.IsOnlyHeldBack(reach))))) continue;
    if (!he.IsAsking(mate)) continue;
    he.PlayToHim(mate);
    return;
  }
}

}  // namespace pes::carrier_asked_for
