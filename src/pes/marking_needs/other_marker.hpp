// Whether another of the side's men may have an opponent in a man's place (0x140527140).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::marking_needs {

inline constexpr uint32_t kNobody = 0xFF;

// A man of the marking side as the opponent sees him: nearest first, the distance squared.
struct Near {
  uint32_t man;  // 0 to 21
  float squared_m2;
};

// What the rule asks of the match, in the order it asks. "He" is the opponent; men are 0 to 21, places 0 to 10 in their own team.
struct Questions {
  virtual bool NobodyNeedsHim() = 0;  // 0x14062C400 answers yes for him; OPEN what that says (the caller's restart code reads it as "who it goes to")
  virtual float SquaredFromManToHim() = 0;
  virtual bool ExcludedAreRead() = 0;  // 0x140510C10; OPEN: when it says yes, the places in the team's bit set (+0x890C) are left out
  virtual Near Nearest(int rank) = 0;
  virtual bool OnThePitch(uint32_t other) = 0;
  virtual int32_t TaskOf(uint32_t place) = 0;                  // the team's action of that man
  virtual bool TaskLetsHimMark(int32_t task, uint32_t other) = 0;  // 0x140A40000 with 0x36
  virtual bool MayBeGiven(uint32_t place) = 0;                  // the marking's `available`
  virtual bool Excluded(uint32_t place) = 0;
  virtual bool ZoneAllows(uint32_t other) = 0;  // 0x140533BC0 then 0x140528380: may `other` take him where he is
  // The verdict already reached this frame for (man, him, other): 255 none yet, 0 no, else yes (0x140529CF0).
  virtual uint8_t Verdict(uint32_t man_place, uint32_t his_place, uint32_t other_place) = 0;
  virtual void Judge(uint32_t man_place, uint32_t his_place, uint32_t other_place, bool may) = 0;
  // The team shape's line of that man is 0. INF: the back line.
  virtual bool OfTheBackLine(uint32_t place) = 0;
  // Enough back men give the back line a depth, and the man stands behind it (or less than the side's allowance ahead of it).
  virtual bool ManIsDownAtTheBackLine() = 0;
  virtual bool HeIsAThreat() = 0;        // 0x14052C440; the caller's other code reads it as "he has the ball or is about to"
  virtual bool MayTakeFrom(uint32_t other) = 0;  // 0x14052A080
  virtual bool Swap(uint32_t other) = 0;         // 0x1405276C0
};

// The first of the side's men, nearest the opponent first, who may have him in `man`'s place; kNobody if there is none.
uint32_t OtherMarker(Questions& q, const Numbers& n, uint32_t man, uint32_t his, bool ask_zone);

}  // namespace pes::marking_needs
