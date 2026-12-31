// Who may run without the ball, and how many at once: PES's numbers and the rules of its run manager that need no look at the match. No address of
// PES's here.
#pragma once
#include <cstdint>

namespace pes::runs {

// The runs that have a limit, by PES's numbers of the actions.
enum Run : int {
  kSecondLine = 0x1D, kChance = 0x1E, kCounter = 0x1F, kLineBreak = 0x20, kDiagonal = 0x21, kOverlap = 0x27, kPostPlay = 0x2B, kPullAway = 0x2F
};
inline constexpr int kRuns = 0x7E;  // the limits are kept by action number, for this many

inline constexpr float kNoRunAgain_s = 2.0f;        // a man who sets off may not be picked for a second-line run so long after it ends
inline constexpr float kAfterPullingAway_s = 0.3f;  // the second timer, of a man who has pulled away
inline constexpr float kRounding = 0.5f;            // of seconds into frames
inline constexpr float kKeptAtLeast_s = 0.2f;       // the chance and counter runs' own rule does not end them so long after they began
inline int Frames(float per_second, float seconds) { return int(int64_t(per_second * seconds + kRounding)); }

// Positions, PES's numbers: 0 goalkeeper, 1 centre-back, 2 and 3 the full backs, 4 defensive midfielder.
inline constexpr int kLeftBack = 2, kDefensiveMidfielder = 4;
// Kinds of chance run that the run's object notes one man each for (0x140608AC0 says which of the three).
inline constexpr int kFirstWideKind = 0x14, kSecondWideKind = 0x15, kThirdWideKind = 0x16;

inline constexpr int kPostPlayAtOnce = 1;  // not in the file
inline constexpr int kCounterWithFlag = 5;  // the team's flag +0xB6EA (OPEN what sets it)
inline constexpr int kHighestLevel = 4;     // attack levels 0 to 4
inline constexpr int kOverlapGrade = 2;     // a grade of the man on the ball (0x140A50250, record +0xE0, OPEN which): below it one man overlaps

struct Overlapping {
  uint8_t level;  // above 0: with everybody back nobody overlaps
  bool attacking_full_backs;
  bool low_grade;
};
inline int Overlaps(const Overlapping& at) {
  if (!at.attacking_full_backs && at.low_grade) return 1;
  return at.level > 1 ? 2 : 1;
}

// Where each run's five limits stand in selectorVision.o as PES holds it, one byte read for each level.
inline constexpr uint64_t kVisionDiagonal = 0x08, kVisionLineBreak = 0x1C, kVisionPullAway = 0x30, kVisionChance = 0x44, kVisionCounter = 0x58,
                          kVisionSecondLine = 0x6C, kVisionLevelBytes = 4;

}  // namespace pes::runs
