#include "chaser.hpp"

namespace pes::ball_chaser {

namespace {

bool MayGoThoughKindZero(const Numbers& n, uint32_t doing) {
  for (const uint32_t allowed : n.kind_zero_may)
    if (doing == allowed) return true;
  return false;
}

bool PassedOver(Questions& q, const Numbers& n, uint32_t man, bool flag) {
  for (int set = 0; set < 4; ++set)
    if (q.InSet(set, man)) return set < n.flag_overrides_below && !flag;
  return false;
}

}  // namespace

uint32_t Chaser(Questions& q, const Numbers& n, bool flag) {
  const uint32_t kept = q.TeamChaser();
  if (kept <= 21) {
    int set = 0;
    while (set < 4 && !q.ChaserInSet(set, kept)) ++set;
    // Only a man in one of the first three sets is looked past, and not with the flag.
    if (set == 4 || set >= n.flag_overrides_below || flag) return kept;
  }
  for (int rank = 0; rank < 11; ++rank) {
    const uint32_t man = q.Ranked(rank);
    if (man > 21 || !q.OnThePitch(man) || PassedOver(q, n, man, flag)) continue;
    // A man of kind 0 goes only in some of what he may be doing; PES lets any other kind straight on.
    if (q.KindZero(man) && !MayGoThoughKindZero(n, q.Doing(man))) continue;
    const int32_t motion = q.Motion(man);
    if (motion == n.never_motion_a || motion == n.never_motion_b) continue;
    return man;
  }
  return 0xFF;
}

}  // namespace pes::ball_chaser
