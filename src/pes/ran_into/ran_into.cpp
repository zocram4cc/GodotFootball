// 0x140A639A0: whether he ran into the other man, as the referee asks it.
#include "numbers.hpp"
#include "ran_into.hpp"

namespace pes::ran_into {
namespace {

// The two switches of PES (0x140A63CEC and 0x140A63D50), by motion.
bool HisMotionClearsHim(int motion) { return motion == 21 || motion == 72 || motion == 80 || motion == 82 || motion == 87; }

// Whether the motion is past its moment of contact by more than half a second.
bool IsLate(Match& match, const Doing& doing) {
  if (!match.IsATouch(doing.motion)) return false;
  const uint64_t half = uint64_t(match.FramesPerSecond() * kNumbers.late_seconds + kNumbers.late_seconds);
  return float(doing.frame) > float(int64_t(half)) + float(doing.contact_frame);
}

}  // namespace

bool RanInto(Match& match) {
  const float speed = match.HisSpeed();
  const float slow = kNumbers.slow_metres_per_hour / (match.FramesPerSecond() * 3600.0f);
  const Doing his = match.His(), theirs = match.Theirs();
  const int mine = his.motion, other = theirs.motion;

  if (mine == 16 || mine == 17) {
    if (his.next == 2 || his.next == 3 || his.next == 72) return false;
    if (match.IsATouch(his.next) && !his.flag_3c && slow > speed && other != 17) return false;
  }
  if (mine == 10) {
    if (!his.flag_3c) return false;
  } else if (mine == 2 || mine == 3 || mine == 83) {
    if (!(uint32_t(his.bits) >> 20 & 1)) return false;
  }
  bool one = false;
  if (!match.Asked63DA0(&one) && one) return false;

  if (HisMotionClearsHim(mine)) return false;
  if (mine >= 8 && mine <= 10 && !his.flag_3c && other == 16 && slow > speed) return false;

  if (other >= 8 && other <= 10) {
    if (!theirs.flag_3c && mine == 7) return false;
  } else if (other == 13) {
    return false;
  } else if (other == 16 || other == 17) {
    const int next = theirs.next;
    if (uint32_t(next) <= 20 && (1073164u >> next & 1)) return false;
    if (next == 72) return false;
    if (match.IsATouch(next) && !theirs.flag_3c && slow > match.HisSpeed()) return false;
  } else if (other == 72) {
    if (theirs.bits >> 34 & 1) return false;
  }
  if (IsLate(match, theirs)) return false;
  return !IsLate(match, his);
}

}  // namespace pes::ran_into
