// Whether an opponent at a restart is settled here: given a man at once, or listed to be picked up (0x14052C8B0).
#pragma once
#include <cstdint>

#include "../marking/marking.hpp"
#include "may_leave.hpp"

namespace pes::marking_needs {

// "He" is the opponent. Restart kinds 3, 4, 5 are PES's numbers; OPEN which kick each is.
struct RestartQuestions {
  virtual uint32_t HisPlace() = 0;
  virtual Body Ahead() = 0;                  // where he will be, restart_ahead_s on
  virtual bool ManGivenAtOnce(uint32_t marker_before) = 0;  // 0x14052C4E0
  virtual uint32_t NearHim(int rank) = 0;    // the side's men, nearest him first (0x140507740)
  virtual bool Unfit(uint32_t man) = 0;      // 0x140A3C9B0
  virtual int32_t PlaceKind(uint32_t place) = 0;
  virtual bool Does6D(uint32_t place) = 0;   // the team's action of the man is 0x6D
  virtual bool Asks62180() = 0;              // 0x140A62180 with 4; true ends restart kind 3
  virtual float DistanceToSpot() = 0;        // restart kind 3: the analysis' distance of him
  virtual float Reach() = 0;                 // the settings' float at +0xCC
  virtual float BoxLine() = 0;
  virtual float BoxHalfWidth() = 0;
  virtual float Forward() = 0;
  virtual float HisX() = 0;
  virtual bool NearestForwardTakesHim(uint32_t& man_place) = 0;  // kind 3: the free man of kind 4 or more nearest him
  virtual bool InSlots() = 0;                // one of the 24 records of the object at data+0x180 names him
  virtual bool Asks52A350(bool marked_before) = 0;
  virtual bool MatchPlayIs3() = 0;
  virtual bool Asks52F370() = 0;             // true: he goes to the bit set at +0x1EA4, not +0x1EA0
  virtual bool Asks14() = 0;                 // 0x140A63950 with 14
  virtual float SpotX() = 0;
  virtual float SpotZ() = 0;
};

// True: the caller has no more to do with him.
bool SettledAtRestart(RestartQuestions& q, const Numbers& n, marking::Marking& marking, int32_t restart, uint8_t& count);

}  // namespace pes::marking_needs
