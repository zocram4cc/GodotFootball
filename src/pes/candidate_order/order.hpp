// 0x140520390: which of two entries comes first (a sort's "greater than").
#pragma once
#include <climits>
#include <cstdint>
#include <cstdlib>

namespace pes::candidate_order {

// The bytes are ranks, higher first; what each ranks is OPEN.
struct Entry {
  uint8_t unknown_0[4];
  uint8_t fourth, fifth, first, second, third;
  uint8_t unknown_9[3];
  float score;
};

inline bool Before(const Entry& a, const Entry& b) {
  // The two first ranks decide only when two or more apart.
  if (a.first > b.first + 1) return true;
  if (std::abs(a.first - b.first) > 1) return false;
  if (a.second > b.second + 1) return true;
  if (std::abs(a.second - b.second) > 1) return false;
  // Having a fifth rank at all.
  if ((a.fifth != 0) != (b.fifth != 0)) return a.fifth != 0;

  const float difference = a.score - b.score;
  const int whole = difference > -2147483648.0f && difference < 2147483648.0f ? int(difference) : INT_MIN;
  const float apart = whole == INT_MIN ? 2147483648.0f : float(std::abs(whole));
  if (whole > 15) return true;
  if (apart > 15.0f) return false;
  if (a.third > b.third) return true;  // a lower third decides nothing here (PES)
  if (a.second != b.second) return a.second > b.second;
  if (whole > 8) return true;
  if (apart > 8.0f) return false;
  if (a.fourth != b.fourth) return a.fourth > b.fourth;
  if (a.fifth != b.fifth) return a.fifth > b.fifth;
  return a.score > b.score;
}

}  // namespace pes::candidate_order
