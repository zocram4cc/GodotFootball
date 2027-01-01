// 0x140A62850: which opponent on the pitch has this man as the one he marks.
#pragma once
#include <cstdint>

namespace pes::his_marker {

inline constexpr int kTeamSize = 11, kPlayers = 22;
inline constexpr uint32_t kNobody = 255;

inline int TeamOf(int32_t man) { return man >= kTeamSize && man < kPlayers ? 1 : 0; }

// `marked` is the other team's list, whom each of its men marks; the first in the order of that team wins.
template <class OnPitch>
uint32_t WhoMarks(int32_t man, int other_team, const int32_t* marked, OnPitch on_pitch) {
  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t opponent = uint32_t(other_team * kTeamSize + k);
    if (on_pitch(opponent) && marked[k] == man) return opponent;
  }
  return kNobody;
}

}  // namespace pes::his_marker
