// Is the spot the man's to run to (0x1405A3080)? Every mate on the pitch who is running, or will be, is compared: where he is going (0x140596C30), how
// far he still has to go and in whose favour the differences are. A mate who takes the spot ends it. The answer is TRUE when a mate takes it.
#pragma once

#include <cstdint>

#include "room_numbers.hpp"

namespace pes::second_line_search {

struct Place {
  float x, y, z;
};

// What is asked of PES. The man asking is "me", a mate goes by his number in the match.
class Room {
 public:
  // Me and my side.
  virtual Place Mine() = 0;
  virtual Place Spot() = 0;
  virtual int MyOrder() = 0;
  virtual float Forward() = 0;
  virtual float Heading_deg() = 0;
  virtual float PitchEnd() = 0;
  virtual float PitchLine14() = 0;
  virtual float PitchLine1C() = 0;
  virtual float BallZ() = 0;
  virtual bool SideAnswersKind0() = 0;           // 0x140A62180 != 0
  virtual bool TeamByteB6E0() = 0;
  virtual bool IsRunning(int man) = 0;           // 0x1405A4830
  virtual int PadState(int man) = 0;             // 0x140A580A0 of 0x140A489F0
  virtual float Bearing_deg(const Place& from, const Place& to) = 0;  // 0x140A92D40, 0 to 360; 0 where the two are one
  virtual float Difference_deg(float one, float other) = 0;          // 0x14043A0A0
  virtual bool BehindTheBall(int man, float slack) = 0;              // 0x140A4C9A0
  virtual bool HasTheByteFlag(int man) = 0;      // 0x140A6E320
  virtual int Passer() = 0;                      // 0x1405969B0
  virtual int RoleOf(int number) = 0;            // -1: of the man asking
  virtual void WayTarget(Place& out) = 0;        // 0x1405976D0 else the spot through 0x140596560
  virtual bool TargetAcrossFromSpot(float lane) = 0;  // of my own 0x140596C30
  virtual bool IsNamedAway(int man) = 0;         // off the pitch, me, or the man team +0xB8D4 names
  // A mate.
  virtual int OrderOf(int number) = 0;
  virtual bool Order1Flag(int number) = 0;       // team +0x29C
  virtual Place OtherTarget(int man) = 0;        // 0x140A76240
  virtual bool OrderIsYounger(int number, float seconds) = 0;
  virtual Place Of(int man) = 0;                 // where he is
  virtual bool PastTheLine(float along, float slack) = 0;  // 0x140A4C720 against 0x140599D90
  virtual bool Past(float line, float along, float slack) = 0;
  virtual bool SpotFitsMateToo(int man) = 0;     // 0x1405A2850
  virtual Place Target(int man) = 0;             // 0x140596C30
  virtual int ReachSideValue(int man) = 0;       // 0x140A4D2D0 of where he is
  virtual bool HasTask(int number) = 0;
  virtual bool IHaveNoTask() = 0;
  virtual bool TeamB824Is(int value) = 0;
  virtual float Apart(int man) = 0;              // 0x1404C8EA0
  virtual float BearingOfMate_deg(int man) = 0;  // 0x140439FE0
  virtual float Turn(float difference) = 0;      // 0x1404F6700
  virtual float WayBearing_deg(const Place& from, const Place& to) = 0;  // 0x140439EF0
  virtual int PasserAimsAt(int passer) = 0;      // -1, or whom the passer's pad is aimed at
  virtual float MateGain(int man) = 0;           // 0x140598350
};

bool AMateTakesTheSpot(Room& room, int man, bool watch_the_passer, bool even_if_old, const RoomNumbers& numbers);

}  // namespace pes::second_line_search
