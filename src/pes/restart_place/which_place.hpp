// 0x140926C90. Free of PES's memory.
#pragma once

namespace pes::restart_place {

inline constexpr int kMatchKind = 13;    // OPEN: match +0x11B0: only then is his own place taken
inline constexpr int kMarksAMan = 54;    // OPEN: this duty takes the set piece's place of his number

enum class Place { kStayPut, kOwnNow, kOwn, kOfHisNumber, kNone };

// `Says`: State(), Step(), MatchKind(), Duty(), Excused() (0x140A3C9B0).
template <class Says>
Place Which(Says& says) {
  const int state = says.State();
  // A restart's first step: he goes to his own place without a way being laid to it.
  if ((state == 2 || state == 3) && says.Step() == 1) return Place::kOwnNow;
  const auto own_if_allowed = [&] { return says.MatchKind() == kMatchKind ? Place::kOwn : Place::kNone; };
  if (says.Duty() != kMarksAMan) return own_if_allowed();
  if (says.Step() != 5) return Place::kOfHisNumber;
  return says.Excused() ? own_if_allowed() : Place::kOfHisNumber;
}

}  // namespace pes::restart_place
