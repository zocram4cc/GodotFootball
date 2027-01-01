// Whether a man may be taken off the opponent he has for a new one at all (0x14052EAB0).
#pragma once
#include <cstdint>

#include "may_leave.hpp"

namespace pes::marking_needs {

// "cur" is the opponent he has, "him" the new one. Positions are metres.
struct SwapQuestions {
  virtual bool PlanKeepsHim() = 0;  // the sheet's man mark of him (duty 3) is an opponent on the pitch
  virtual bool HeldElsewhere() = 0;  // the marking's float at +0x1D34 of his place is not 0
  virtual bool Asks13() = 0;
  virtual int32_t Level() = 0;
  virtual bool MarkedHimBefore() = 0;  // he is the man who had the new one last time
  virtual bool NoMarkerBefore() = 0;  // the new one's last marker is no man
  virtual bool Threat(uint32_t opponent) = 0;
  virtual bool JustTakenOffThisMan() = 0;  // the cooldown runs and the marking's stolen_by of his place is him
  virtual bool Asks14(uint32_t opponent) = 0;
  virtual void BeforeTheTurns() = 0;  // 0x140A4F210, its answer not used
  virtual bool TeamNames(uint32_t opponent) = 0;  // the team's man at +0xB8D0; OPEN
  virtual bool PlaceHeldBack() = 0;
  virtual bool Says52E310(uint32_t first, uint32_t second) = 0;  // OPEN what 0x14052E310 weighs
  virtual bool Says52DD90(uint32_t first, uint32_t second) = 0;  // OPEN what 0x14052DD90 weighs
  virtual bool BehindTheLine(float margin_m) = 0;  // 0x140A4C720 of the new one and the analysis' line at +0x40
  virtual bool TeamSettingEarly(float seconds) = 0;  // the team's byte +0xA53C is set and its count +0xA544 is above these seconds
  virtual bool Says52C2A0(uint32_t opponent) = 0;  // OPEN what 0x14052C2A0 says of the man and him
  virtual bool Says622490(uint32_t opponent) = 0;    // 0x140622490
  virtual int32_t LineOfMan() = 0;                      // 0: INF the back line
  virtual void TurnsTo(float& to_cur, float& to_him) = 0;  // how far the other side's heading is off each (0x140439F90, 0x14043A0A0)
  virtual float Forward() = 0;
  virtual Body Old() = 0;  // where cur and him were when the turns were taken
  virtual Body New() = 0;
  virtual float CurrentXNow() = 0;
  virtual float CurrentZNow() = 0;
  virtual float BallAcross() = 0;
  virtual float BoxLine() = 0;        // the field's +0x18
  virtual float BoxHalfWidth() = 0;   // the field's +0x1C
  virtual float MiddleHalfWidth() = 0;  // the field's +0x14
  virtual uint32_t OtherForCurrent() = 0;  // OtherMarker for cur
  virtual bool IsMarkerBefore(uint32_t other) = 0;
  virtual bool MayTakeFrom(uint32_t other) = 0;  // 0x14052A080 of the new one
  virtual void Taken() = 0;  // the counter and who took whom are noted
};

bool MaySwap(SwapQuestions& q, const Numbers& n, uint32_t cur, uint32_t him);

}  // namespace pes::marking_needs
