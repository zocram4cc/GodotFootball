// Two questions about the moment that the second-line run's mask asks.
#pragma once

#include "gates_numbers.hpp"
#include "spot.hpp"

namespace pes::second_line_search {

// 0x140611CE0: the run is set up when our man has just played the ball at a spot well away from where the pad object has the man team +0x78 names.
class SetUpGate {
 public:
  virtual bool OurManHasPlayedTheEvent() = 0;  // the latest event is of kind 3, by a man of the side
  virtual int FramesSinceTheEvent() = 0;
  virtual bool ThereIsANamedMan() = 0;         // team +0x78
  virtual int NamedMansAction() = 0;
  virtual Spot PlayedTo() = 0;
  virtual Spot NamedMansPadPlace() = 0;
  virtual float AngleOffHeading_deg(const Spot& from, const Spot& to) = 0;  // 0x140481B00 of the side's heading
  virtual bool PastTheirLine(float along, float slack) = 0;
};

// 0x14060C720. Their men are numbered 0 to 10.
class TheirSide {
 public:
  virtual bool IsOutfieldOnThePitch(int number) = 0;  // on the pitch, and his role now is not 0
  virtual Spot Place(int number) = 0;
  virtual float TheirLine() = 0;
  virtual float TeamLine() = 0;                       // their team +0x875C
  virtual float PitchLine14() = 0;
  virtual float PitchLine1C() = 0;
  virtual bool Past(float line, float along, float slack) = 0;
  virtual bool HasNoHold(int number) = 0;             // the word +0x87D0 + 8 * number is 0
  virtual int Order(int number) = 0;
};

bool IsRunSetUp(SetUpGate& gate, const GateNumbers& numbers);
bool TheirLineIsNotHeld(TheirSide& side, const GateNumbers& numbers);

}  // namespace pes::second_line_search
