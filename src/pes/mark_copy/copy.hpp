// A side's marks written out anew (0x140535190): every place cleared, then each man who takes part gets the man the team notes for his place.
// No numbers but the side's eleven.
#pragma once
#include <cstdint>

namespace pes::mark_copy {

// World: LooksUpTheTeam(), IsInPlay(man), NotedFor(k), Writes(place, man).
template <typename World>
void WriteOut(World& he, int side) {
  constexpr int kMen = 11;
  constexpr uint32_t kNobody = 255;
  he.LooksUpTheTeam();
  for (int place = 0; place < kMen; ++place) he.Writes(place, kNobody);
  for (int k = 0; k < kMen; ++k) {
    const uint32_t man = uint32_t(side * kMen + k);
    if (man > 21 || !he.IsInPlay(man)) continue;
    const uint32_t other = he.NotedFor(k);
    if (other > 21) continue;
    he.Writes(int(man % kMen), other);
  }
}

}  // namespace pes::mark_copy
