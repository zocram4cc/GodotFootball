// Which asked-for action the goalkeeper acts on at once, without waiting out his reaction (0x140509D30).
#pragma once

namespace pes::keeper_shot {

struct AnsweredNumbers {
  int clears_from_72 = 72, clears_from_80 = 80;  // actions, by PES's number; OPEN: their names
  int always_71 = 71;                            // OPEN: its name
  int no_holder_side = 2;                        // the side of a ball nobody has
};

// World: OnGuard(), LooksUpHimself(), BallSequence(), SideInPossession(), AskedOfTheSide(), Me().
template <typename World>
bool ActsAtOnce(World& he, int action, const AnsweredNumbers& n = {}) {
  if (!he.OnGuard()) return false;
  if (action == n.clears_from_72 || action == n.clears_from_80) return true;
  he.LooksUpHimself();  // PES asks for his man here and does not read the answer
  if (action == n.always_71) return true;
  if (he.BallSequence() == 0) return false;
  if (he.SideInPossession() == n.no_holder_side) return false;
  return he.AskedOfTheSide() == he.Me();
}

}  // namespace pes::keeper_shot
