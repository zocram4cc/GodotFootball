// 0x140523390: the coach brings on the man the person plays. A forward comes on for the score; a defender too, but only when behind.
#include "numbers.hpp"
#include "own_man.hpp"

namespace pes::own_man {
namespace {

bool IsTheTime(Bench& bench, int role) {
  const bool forward = role > kNumbers.last_defensive_role;
  const int period = bench.Period();
  if (period == kNumbers.half_time) {
    const int other = bench.OtherGoals(), own = bench.Goals();
    const bool far_behind = other - own >= kNumbers.behind_at_half_time;
    if (forward && bench.NothingHappenedAtHalfTime()) return true;
    return far_behind;
  }
  if (period < kNumbers.half_time) return false;
  if (period != kNumbers.second_half) return true;
  const int minute = bench.Minute();
  bool score_asks = false;
  if (minute >= kNumbers.earliest_minute) {
    const int own = bench.Goals(), other = bench.OtherGoals();
    score_asks = forward ? own <= other : own < other;  // a forward also when level
  }
  return minute >= kNumbers.any_score_minute || score_asks;
}

}  // namespace

void BringOnTheOwnMan(Bench& bench) {
  if (!bench.ThereIsAnOwnMan()) return;
  const int number = bench.HisNumber();
  if (number < 0) return;
  const int role = bench.HisRole();
  if (role == 0 || role > kNumbers.last_role) return;
  if (!IsTheTime(bench, role)) return;
  int chosen = -1, least = 255;
  for (int place = 0; place < 11; ++place) {
    const int worth = bench.Worth(place);
    if (worth < 0) continue;
    if (chosen < 0 || worth < least) {
      least = worth;
      chosen = place;
    }
  }
  if (chosen >= 0) bench.Change(number, chosen);
}

}  // namespace pes::own_man
