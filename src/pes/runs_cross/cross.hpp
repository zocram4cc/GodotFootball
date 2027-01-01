// Do two men's paths cross so that they are there at about one time (0x1405BB480, asked by 0x1405B98C0)? No address of PES's here: the match is
// asked through Match (pes_adapter.cpp), which keeps its own copy of each man's motion.
#pragma once
#include <cstdint>

#include "../vectors.hpp"
#include "numbers.hpp"

namespace pes::runs_cross {

enum Who : int { kOne = 0, kOther = 1 };
inline constexpr int kNoMotion = 3;  // a leg's first word that ends the asking (OPEN)

class Match {
 public:
  virtual void Copy(Who who) = 0;                       // his motion as it is now
  virtual int Points(Who who) = 0;                      // 0x140A6E6B0
  virtual int Legs(Who who) = 0;                        // the byte +0x2D4 of 0x140A760B0's record
  virtual int EndOfLeg(Who who, int leg) = 0;           // 0x140A760D0: the point it ends at
  virtual Vec3 Point(Who who, int point) = 0;           // 0x140A76210
  virtual int FirstWord(Who who, int leg) = 0;          // 0x140A75B00 (OPEN)
  virtual int SecondWord(Who who, int leg) = 0;         // 0x140A75B80 (OPEN)
  virtual float SpeedATick(int first, int second) = 0;  // 0x140A756F0, then per tick
  virtual bool Crossing(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, Vec3& at) = 0;  // 0x140A90D80; writes `at`
  virtual float Fps() = 0;
};

struct Found {
  bool crossed = false;  // the paths cross somewhere
  bool together = false;  // and they are there at about one time
  float ticks_one = 0, ticks_other = 0;
};

// `at` is where the last crossing asked of PES was written.
Found DoTheyMeet(Match& m, Vec3& at, const Numbers& n);

}  // namespace pes::runs_cross
