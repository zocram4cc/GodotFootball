// 0x140A79640: the two teams' lists of ranked men (by team side): holes closed, sorted, and each man's rank noted.
#pragma once
#include <cstdint>

namespace pes::ranked_men {

inline constexpr int kTeamSize = 11, kTeams = 2, kPlayers = 22;
inline constexpr uint32_t kNobody = 255;
inline constexpr uint8_t kUnranked = 10;

struct Ranked {
  uint32_t man, key;  // key: what PES's comparers read, OPEN
};

struct Lists {
  Ranked team[kTeams][kTeamSize];
  uint8_t count[kTeams];
  uint8_t rank[kPlayers];  // by man
};
static_assert(sizeof(Lists) == 0xC8);

// Takes the named men out of the list, in order, into `out`; the list is left empty. How many.
inline int TakeOut(Ranked (&list)[kTeamSize], Ranked (&out)[kTeamSize]) {
  int taken = 0;
  for (Ranked& entry : list) {
    if (entry.man < kPlayers) out[taken++] = entry;
    entry = {kNobody, 0};
  }
  return taken;
}

inline void NoteRanks(Lists& lists) {
  for (uint8_t& rank : lists.rank) rank = kUnranked;
  for (int t = 0; t < kTeams; ++t)
    for (int k = 0; k < lists.count[t]; ++k) lists.rank[int32_t((&lists.team[0][0])[t * kTeamSize + k].man)] = uint8_t(k);
}

}  // namespace pes::ranked_men
