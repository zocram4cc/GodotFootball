// Whether a man of the side may mark an opponent where he is (0x140528380).
#pragma once
#include <cstdint>

#include "may_leave.hpp"

namespace pes::marking_needs {

struct Spot {
  float x, y, z;
};

// "He" is the opponent, "man" ours. Restart kinds are PES's numbers.
struct ThereQuestions {
  virtual bool HeIsWideOutlet() = 0;  // 0x14062C400
  virtual uint32_t ManPlace() = 0;
  virtual uint32_t HisPlace() = 0;
  virtual int32_t Line() = 0;         // of the man: 0 INF the back line, 2 the forwards
  virtual int32_t Up() = 0;           // the team's word at +0x89A8 of the man; OPEN
  virtual int32_t Kind() = 0;         // his place's kind
  virtual bool IsNamed() = 0;         // the team's list at +0x558 names him for the man
  virtual float ZoneReach() = 0;
  virtual int32_t Asks62180() = 0;    // 0x140A62180 with 4
  virtual bool IsStaysUp() = 0;       // the man is the team's +0x4B40
  virtual bool Is4B48() = 0;          // the man is the team's +0x4B48; OPEN
  virtual int32_t Asks529430() = 0;
  virtual bool TeamCut() = 0;         // +0xB8A3
  virtual int32_t RestartRaw() = 0;
  virtual int32_t Restart() = 0;      // 0 in open play
  virtual float Forward() = 0;
  virtual void ReadHim() = 0;
  virtual bool Flag529E50() = 0;      // 0x140529E50 of the man; OPEN
  virtual float BallX() = 0;
  virtual float BallZ() = 0;
  virtual float BoxLine() = 0;        // field +0x18
  virtual float BoxHalfWidth() = 0;   // field +0x1C
  virtual float HalfWidth() = 0;      // field +0x14
  virtual float HalfLength() = 0;     // field +0x00
  virtual bool OtherDoes23() = 0;     // the other side's action of his place is 0x23
  virtual float OtherRunX() = 0;      // that action's place, x
  virtual float SpotX() = 0;
  virtual Spot Him() = 0;
  virtual Spot Man() = 0;
  virtual float PlaceX() = 0;         // of the man's place in the formation
  virtual float PlaceZ() = 0;
  virtual void ReadMan() = 0;
  virtual bool ManInRecord() = 0;     // one of the 24 records of data+0x180 names the man and its byte +0xD is 0
  virtual float TeamDepth8770() = 0;
  virtual float Line62ACF0() = 0;     // 0x14062ACF0
  virtual float BackLineX() = 0;      // the marking's
  virtual uint32_t BackMen() = 0;
  virtual float TeamDepth875C() = 0;
  virtual bool Threat() = 0;          // 0x14052C440 of him
  virtual bool Asks14() = 0;          // 0x140A63950 with 14, of him
  virtual bool Asks13() = 0;          // the same with 13, of nobody
  virtual bool IsTeamB8D0() = 0;      // he is the team's +0xB8D0
  virtual bool PastBoxBit() = 0;      // bit 23 of what 0x14124DAD0 holds of the man
  virtual bool Asks55D40() = 0;       // 0x140A55D40 with 3
  virtual bool Asks479470() = 0;      // 0x140479470 of the man
  virtual uint32_t FramesHeld() = 0;  // the match's +0x11A0
  virtual uint32_t FramesIn(float seconds) = 0;
  virtual uint32_t WholeFrames(uint32_t seconds) = 0;
  virtual bool IsMarkerBefore() = 0;  // the man had him last time
  virtual void AsksRate() = 0;        // 0x141E532D0, not used
  virtual uint32_t EventFrames() = 0;  // 0x140A74EC0
  virtual void HisRun(float& x, float& z) = 0;  // metres a frame, as 0x140A6C6D0 gives it
  virtual float WholeRate() = 0;      // 0x141E532E0
  virtual bool Refuses622490() = 0;   // 0x140622490(man, him)
  virtual bool TeamHoldsForward() = 0;  // +0xB8A2
  virtual void ReadTeam() = 0;
  virtual void Sorts() = 0;           // 0x140A71500 and 0x1405293E0, answers not used
  virtual float OwnLine() = 0;        // analysis +0x44
  virtual float Setting58() = 0;      // whole metres
};

bool MayMarkThere(ThereQuestions& q, const Numbers& n, bool lone);

}  // namespace pes::marking_needs
