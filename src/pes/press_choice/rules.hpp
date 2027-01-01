// Which of five answers PES gives for a team (0x140632AE0), a part of 0x140634470. No address of PES's here.
#pragma once
#include <cstdint>

namespace pes::press_choice {

// PES's codes; what each makes the team do is OPEN.
enum Answer : int32_t { kOne = 1, kFour = 4, kFive = 5, kSix = 6, kSeven = 7 };

inline constexpr int kTacticOfSeven = 13;  // of 0x140A63950

// Asked in this order; the first that holds decides.
template <class Team>
Answer Choose(Team& team) {
  if (team.HasAMan()) return kFive;
  if (team.HasTactic(kTacticOfSeven)) return kSeven;
  if (team.SecondQuestion()) return kFour;
  if (team.IsFlagged()) return kSix;
  return team.ThirdQuestion() ? kOne : kSeven;
}

}  // namespace pes::press_choice
