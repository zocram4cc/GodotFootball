// Every number is PES's (0x1405B83B0).
#include "dive.hpp"

namespace pes::dive {
namespace {

constexpr float kClose_m = 1.25f;
// How long after its contact a challenge can still bring a man down; PES counts in 54ths of a second.
constexpr float kTackleActs = 3.0f, kSlideActsLonger = 12.0f, kPerSecond = 54.0f;

}  // namespace

bool WasBroughtDown(const NearestOpponent& o) {
  // PES also throws a die for an opponent within a metre who does nothing of this, and for some ways to fall. It has the same seed every time and
  // always says no.
  if (o.challenge == Challenge::kNone) return false;
  // PES asks for what is too far: a NaN distance passes.
  if (o.challenge != Challenge::kKeeperSaves && (o.clip < o.clip_contact || o.foot_from_diver_m >= kClose_m)) return false;
  float until = float(o.clip_contact) + float(o.ticks_per_second) * kTackleActs / kPerSecond;
  if (o.challenge == Challenge::kSlide) until += float(o.ticks_per_second) * kSlideActsLonger / kPerSecond;
  return float(o.clip) <= until && !(o.from_diver_m >= kClose_m);
}

}  // namespace pes::dive
