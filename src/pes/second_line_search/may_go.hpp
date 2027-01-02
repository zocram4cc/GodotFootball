// May the second-line run go to this spot (0x14060CB50)? Two of the three men the searches picked always may; the one picked with a partner may
// if no mate but that partner has the spot.
#pragma once

#include "may_go_numbers.hpp"
#include "spot.hpp"

namespace pes::second_line_search {

class MayGo {
 public:
  virtual bool SpotIsAllowed() = 0;       // 0x140593D10
  virtual bool WasPickedAlone() = 0;      // the run's +0x28C or +0x298 is the man
  virtual bool WasPickedWithAPartner() = 0;  // the run's +0x290 is
  virtual bool IsHisPartner(int man) = 0;    // the run's +0x294
  virtual bool IsHolePlayer() = 0;
  virtual int Passer() = 0;               // 0x1405969B0
  virtual bool IsAMateOnThePitch(int number, int& man) = 0;  // not the man himself
  virtual Spot MatePlace(int man) = 0;
  virtual bool MatesOrderIsARun(int number, int man) = 0;    // 0x1405A4790
  virtual Spot MatesTarget(int man) = 0;                     // 0x140A76240
  virtual Spot Wanted() = 0;
  virtual bool RefusedWithoutTheStyle() = 0;                 // 0x1405A2590
  virtual bool AMateTakesTheSpot() = 0;                      // 0x1405A3080
  virtual bool PathIsOpen() = 0;                             // 0x140591B70, then 0x140596010 and 0x140593E30
  virtual Spot Mine() = 0;
  virtual float PitchLine1C() = 0;
  virtual float TurnFromTheBall_deg() = 0;  // between the bearing ball to him and the bearing him to the spot
  virtual int SideKind1() = 0;              // 0x140A62180
  virtual Spot Ball() = 0;
  virtual bool AnOpponentIsInTheWay(const MayGoNumbers& numbers) = 0;  // 0x140A62850 and 0x140A53DA0
  virtual bool ConeToTheBallIsTaken(const MayGoNumbers& numbers) = 0;  // 0x140A4FEA0
};

bool MayRunToTheSpot(MayGo& ask, const MayGoNumbers& numbers);

}  // namespace pes::second_line_search
