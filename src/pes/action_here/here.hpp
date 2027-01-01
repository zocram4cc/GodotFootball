// What a man's wanted action becomes where he stands (PES 0x140A6D420).
#pragma once

#include "numbers.hpp"

namespace pes::action_here {

// After the event 8, when 0x140A60300 finds it his, a flagged action is played as a plain one.
template <class Man>
int AfterTheEvent(Man& he, int action) {
  if (!he.IsTheEventKind(kNumbers.event_kind) || !he.IsTheEventHis()) return action;
  if (he.Clip() == kNumbers.clip_left_alone) return action;
  if (action == kNumbers.action_9) return kNumbers.action_for_9;
  if (action >= kNumbers.actions_flagged) return action;
  const uint32_t flags = he.FlagsOf(action);
  if ((flags & kNumbers.flags_that_count) && !(flags & kNumbers.flag_that_keeps)) return kNumbers.action_plain;
  return action;
}

template <class Man>
int ActionHere(Man& he, int wanted) {
  int action = he.Listed(wanted);
  if (!he.IsSomebody()) return action;
  he.LookAtHisClip();
  if (!he.IsMatchAtOne()) return he.ChangedByTheMatch(action);
  if (he.Clip() == kNumbers.clip_kicking_off && action == kNumbers.action_4) action = kNumbers.action_6;
  return AfterTheEvent(he, action);
}

}  // namespace pes::action_here
