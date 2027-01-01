// The x of the line a run is measured past (0x140599D90): the other side's line as the match's analysis holds it; with nobody on the ball, the
// place the ball is aimed at, and then the man of note's running aim, each if it lies further along (0x140A4C720 says which is further).
// No numbers of its own.
#pragma once
#include <cstdint>

namespace pes::side_line {

// World: OtherSidesLine(), Holder(), LooksUpHisTeam(), AimX(), IsFurther(line, x), ManOfNote(), MansAction(man), WhereHeHeadsX(man).
template <typename World>
float LineX(World& he) {
  constexpr int kRunning = 5;  // a man's action; OPEN: its name
  float line = he.OtherSidesLine();
  if (he.Holder() <= 21) return line;
  he.LooksUpHisTeam();
  const float aim = he.AimX();
  if (he.IsFurther(line, aim)) line = he.AimX();
  const uint32_t man = he.ManOfNote();
  if (man <= 21 && he.MansAction(man) == kRunning) {
    const float* heads = he.WhereHeHeadsX(man);
    if (he.IsFurther(line, *heads)) line = *heads;
  }
  return line;
}

}  // namespace pes::side_line
