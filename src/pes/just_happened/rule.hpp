// Whether a request of kind 2 (or 1 with 2) holds now (0x14050DD10): something has just happened, or the man to heed is of a certain sort.
#pragma once

#include <cstdint>

namespace pes::just_happened {

inline constexpr uint32_t kFreshFrames = 5;
inline constexpr int32_t kTheEvent = 5, kSortInRecord = 25;
inline constexpr uint8_t kSortInSetup = 10;

class Match {
 public:
  virtual uint32_t EventAge() = 0;     // of the latest ball event, frames
  virtual bool Also() = 0;             // 0x14050D7F0, of the other side
  virtual int32_t EventKind() = 0;
  virtual uint32_t ManToHeed() = 0;    // the man on the ball, else the one the other side's orders name
  virtual bool OfTheSort(uint32_t man) = 0;
 protected:
  ~Match() = default;
};

inline bool Holds(Match& match) {
  if (match.EventAge() < kFreshFrames || match.Also() || match.EventKind() == kTheEvent) return true;
  const uint32_t man = match.ManToHeed();
  return man <= 21 && match.OfTheSort(man);
}

}  // namespace pes::just_happened
