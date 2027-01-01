// May a run go to this spot out wide (0x140593E30)? Inside the width it always may; out wide, not when a mate already holds that flank.
#pragma once

#include "spot.hpp"
#include "wide_spot_numbers.hpp"

namespace pes::second_line_search {

class WideSpotAsks {
 public:
  virtual int MyOrder() = 0;        // -1 where he has no number in the team
  virtual int MyWord290() = 0;
  virtual Spot Wanted() = 0;
  virtual float PitchLine14() = 0;
  virtual float PitchLine1C() = 0;
  virtual float MyZ() = 0;
  virtual float PathAngle4_deg() = 0;
  virtual float PathAngle8_deg() = 0;
  virtual float Difference_deg(float one, float other) = 0;
  virtual Spot Ball() = 0;
  virtual bool Past(float line, float along, float slack) = 0;
  virtual void ReadSideDirection() = 0;  // 0x140A4F210
  virtual float PaceOf(float value) = 0;  // 0x14043C430
  virtual bool NextMate(int place, int& man) = 0;  // the place in the side's list from the goal; false where nobody to ask
  virtual Spot MatePlace(int man) = 0;
  virtual float TheirLine() = 0;
  virtual bool IsRunning(int man) = 0;
  virtual int MatesOrder(int man) = 0;
  virtual float FramesASecond() = 0;
  virtual float MateOffHeading_deg(float step) = 0;  // 0x140458740 then 0x140481B00, of the mate last placed
  virtual float MateSpeed(float step) = 0;           // 0x140A6C6D0, its length
  virtual float EndAlong() = 0;                      // forward * pitch +0x18
};

bool MayRunOutWide(WideSpotAsks& ask, const WideSpotNumbers& numbers);

}  // namespace pes::second_line_search
