// May an action of a man still change? (0x140509E50). No address of PES's here.
#pragma once

namespace pes::think {

// An action and the motion of his body it belongs to (PES's numbers; what each is: OPEN).
struct ActionOfAMotion {
  int action, motion;
};
inline constexpr ActionOfAMotion kActionsOfAMotion[] = {{67, 56}, {68, 57}, {70, 58}, {71, 61}, {72, 58}, {74, 60}, {75, 59}};

// For one of those actions: only while its own motion is the one given. For any other action: `otherwise`.
inline bool IsActionOfTheMotion(int action, int motion, bool otherwise) {
  for (const ActionOfAMotion& pair : kActionsOfAMotion)
    if (pair.action == action) return pair.motion == motion;
  return otherwise;
}

}  // namespace pes::think
