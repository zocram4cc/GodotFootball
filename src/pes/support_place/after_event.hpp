// A man of the side without the ball, in the 3 s after an event of kind 12 (OPEN which): does he do what 0x140928710 and 0x14092A010 ask about? A matter of
// chance, up to 60 percent; the better his ability 0x15 (OPEN; 99 for one special man) and the less his number of 0x140A58550 (OPEN), the rarer.
#pragma once

namespace pes::support_place {

// 1 up to `low`, 0 from `high`, evenly between.
inline float FallingShare(float value, float low, float high) { return value < high ? (value - high) / (low - high) : 0.0f; }
inline constexpr float kSecondsAfter = 3.0f;
inline float ChanceAfterTheEvent(float ability, float other) {
  const float score = ability + (20.0f < other ? FallingShare(other, 20.0f, 80.0f) : 1.0f) * 40.0f;
  return (45.0f >= score ? 1.0f : FallingShare(score, 45.0f, 70.0f)) * 100.0f * 0.6000000238418579f / 100.0f + 0.0f;
}

}  // namespace pes::support_place
