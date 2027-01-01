// Who stands how high for each kind of run (0x140601110's rules), and what raises the limit of chance runs (0x140A63680's). No address of PES's
// in the rules.
#pragma once
#include <cstdint>

namespace pes::runs {

inline constexpr int kSkills = 41, kStyles = 21;        // each may speak about a man's priorities
inline constexpr int kSkillGroups = 3, kGroupRows = 6;  // a skill speaks in 18 places, three bunches of six runs
inline constexpr float kNobodySpoke = -1.0f, kOrdinary = 1.0f;

// A priority of 0 bars the man from that run, whoever else speaks; otherwise the highest word wins, and a 0 said bars him.
inline bool TakesOver(float said, float held) { return held != 0.0f && (said == 0.0f || said > held); }

// A chance run more when the analysis says so and the man on the ball is the middle of his line of men.
enum class Middle { kNo, kYes, kOneOfTwo };  // of an even line's middle pair it is the two of them that decide
inline Middle MiddleOf(uint8_t count, uint8_t place) {
  if (count == 0) return Middle::kNo;
  if (count == 1) return Middle::kYes;
  const uint8_t half = count >> 1;
  if (count & 1) return place == half ? Middle::kYes : Middle::kNo;
  return place == half || uint32_t(place) == uint32_t(half) - 1 ? Middle::kOneOfTwo : Middle::kNo;
}
// The one of the pair further along x is the middle; level, the one numbered half.
inline bool IsTheMiddleOfPair(float his_x, float other_x, uint8_t count, uint8_t place) {
  return other_x > his_x || (other_x == his_x && place == count >> 1);
}

}  // namespace pes::runs
