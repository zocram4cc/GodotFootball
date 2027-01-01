// The two edges of three zones (0x140687FB0, asked by 0x140682770): copied from the table, and all moved back together when the first line has to
// be held. No address of PES's here: the match is asked through Match (pes_adapter.cpp).
#pragma once
#include "numbers.hpp"

namespace pes::zone_lines {

inline constexpr int kZones = 3;

struct Lines {
  float first[kZones], second[kZones];
};

class Match {
 public:
  virtual float TableFirst(int zone) = 0;
  virtual float TableSecond(int zone) = 0;
  virtual float Line(int which) = 0;       // 0x140687820 (OPEN); the table keeps both answers
  virtual bool InPlay() = 0;
  virtual bool TeamHolds() = 0;            // the team block's +0xB70D or +0xB70A (OPEN)
  virtual bool IsPushed() = 0;             // +0x138 (OPEN)
  virtual float Forward() = 0;             // 1 or -1
  virtual float PointUp() = 0;             // 0x14063FDC0's x (OPEN)
  virtual bool IsBeyond(float a, float b) = 0;  // 0x140A4C720 with no margin
};

void ZoneLines(Match& m, Lines& out, const Numbers& n);

}  // namespace pes::zone_lines
