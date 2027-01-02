// The computer coach's change to get forward when his side is not ahead (PES's rules; what a few of PES's numbers count is INF).
// No address of PES's here. `Bench` answers about the match, the bench and the men.
#pragma once
#include <cmath>
#include <cstdint>

namespace pes::coach_attack {

enum Period : int { kFirstHalf = 1, kHalfTime = 2, kSecondHalf = 3 };  // match +0x1168 (INF)

struct Numbers {
  int from_minute_two = 15, from_minute_three = 25;  // second half: so many changes of this kind from these minutes
  int changes_for_good = 4;                          // what PES's "want this change" is told
  int places_on_the_pitch = 11;
  uint32_t least_role_to_leave = 5;                  // PES's role of a place on the pitch; lower ones are never taken off
  int least_aptitude = 2;                            // of the man coming on for that role
  int flagged_bonus = 6;                             // a man with the flag (card +0x48 bit 26, OPEN) is rated so much higher
  int tired_base = 10;                               // the man going off: (rating + this) * (0.8 + 0.2 * stamina)
  float stamina_floor = 0.8f, stamina_share = 0.2f;
  int forward_bonus = 4, attacking_bonus = 2;        // taken off his worth when the man coming on plays further forward
  int backward_cost = 4, far_backward_cost = 8;      // added when he does not
  int better_by = 5;                                 // a later candidate must gain so much more
};
inline constexpr Numbers kPes;

// How many such changes he may have made before this one; 0: none may be made now.
inline int Allowed(int period, int minute, const Numbers& n = kPes) {
  if (period == kHalfTime) return 1;
  if (period != kSecondHalf) return 0;
  return minute >= n.from_minute_two ? (minute >= n.from_minute_three ? 3 : 2) : 1;
}

// What the man going off is worth against one coming on. Positions are PES's; higher is further forward, `foremost` the side's noted one.
inline uint16_t WorthOfLeaving(int rating, int stamina, int his_position, int incoming_position, int foremost, const Numbers& n = kPes) {
  const float share = float(stamina) / 100.0f * n.stamina_share + n.stamina_floor;
  int worth = int(share * float(rating + n.tired_base));
  if (incoming_position > his_position) {
    if (incoming_position == foremost) worth -= n.forward_bonus;
    else if (incoming_position >= his_position + 2) worth -= n.attacking_bonus;
  } else {
    worth += his_position >= foremost - 2 ? n.backward_cost : n.far_backward_cost;
  }
  return uint16_t(worth);
}

// The best change one man of the bench makes: the highest he is rated over a man he may replace.
struct Change {
  int bench_place = 255, off_place = 255, rating = 0, gain = 0, position = 0;
  bool flagged = false;
};

// Whether `now` replaces `best`.
inline bool IsBetter(const Change& now, const Change& best, const Numbers& n = kPes) {
  if (best.bench_place == 255 || best.position < now.position) return true;
  if (std::fabs(float(best.position - now.position)) > 1.0f) return false;
  if (best.gain + n.better_by < now.gain) return true;
  if (!best.flagged && now.flagged) return true;
  if (best.flagged && !now.flagged) return false;
  return best.rating < now.rating;
}

// Makes at most one change.
template <class Bench>
void TryToAttack(Bench& bench, const Numbers& n = kPes) {
  if (!bench.MayAct()) return;
  const int period = bench.PeriodNow();
  if (period == kFirstHalf) return;
  bench.ReadTheMatch();
  if (bench.Goals(bench.Mine()) > bench.Goals(bench.Theirs())) return;
  const int minute = bench.Minute();
  if (uint32_t(bench.ChangesMade()) >= uint32_t(Allowed(bench.PeriodNow(), minute, n))) return;  // unsigned, as PES compares
  if (bench.Goals(bench.Mine()) != 0 || bench.PeriodNow() <= kHalfTime) {
    if (bench.Goals(bench.Mine()) == bench.Goals(bench.Theirs())) {
      const uint32_t mine = bench.Stat6(bench.Mine());  // OPEN which statistic
      if (mine > bench.Stat6(bench.Theirs()) / 2) return;
    } else if (bench.Goals(bench.Mine()) >= bench.Goals(bench.Theirs())) {
      return;
    }
  }
  if (bench.IsAPlayersMatchThatForbids()) return;
  if (bench.Places() <= n.places_on_the_pitch) return;

  Change best;
  for (int place = n.places_on_the_pitch; place < bench.Places(); ++place) {
    if (!bench.CanComeOn(place)) continue;
    Change now;
    now.flagged = bench.IsFlagged(place);
    if (now.flagged && bench.PeriodNow() < kSecondHalf) continue;
    now.bench_place = place;
    now.position = bench.Position(place);
    for (int on = 0; on < n.places_on_the_pitch; ++on) {
      const uint32_t role = bench.RoleOfPlace(on);
      if (role < n.least_role_to_leave || !bench.CanBeTakenOff(on)) continue;
      if (bench.Aptitude(place, role) < n.least_aptitude) continue;
      const int rating = bench.Rating(place, role) + (now.flagged ? n.flagged_bonus : 0);
      const int his = bench.RatingOfPlace(on, role), stamina = bench.Stamina();
      const int position = bench.Position(on), foremost = bench.Foremost();
      if (position == foremost) continue;
      const uint16_t worth = WorthOfLeaving(his, stamina, position, now.position, foremost, n);
      if (uint32_t(rating) < uint32_t(worth) || uint32_t(now.rating) >= uint32_t(rating)) continue;
      now.rating = rating, now.gain = rating - worth, now.off_place = on;
    }
    if (now.off_place != 255 && IsBetter(now, best, n)) best = now;
  }
  if (best.bench_place != 255) bench.WantChange(best.bench_place, best.off_place, n.changes_for_good);
}

}  // namespace pes::coach_attack
