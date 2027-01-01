// Whether this man may take one of the spots of a list. What the list is for: OPEN. No address of PES's here (pes_adapter.cpp).
#pragma once
#include <cmath>
#include <cstdint>

#include "../ball_flight/pes_memory.hpp"
#include "../vectors.hpp"

namespace pes::take_spot {

using ball_flight::Vec3;

struct Numbers {
  float back_of_box_m = 5.0f;        // the ball counts as far back behind this much short of the own box line, as PES has it
  float wide_past_box_m = 2.0f;      // the spot must be this far outside the box's width
  float held_more_m = 1.2f;          // more for the man who holds this spot already
  float far_back_x = -10.0f;
};

inline constexpr Numbers kNumbers{};

class Match {
 public:
  virtual bool IsBusy(uint32_t number) = 0;          // team +0x87D0, OPEN
  virtual bool TeamAsksFirst() = 0;                  // team +0x8769 above 3, OPEN
  virtual bool Check6405C0(uint32_t man) = 0;        // of the team +0xC48, OPEN
  virtual float BoxLine() = 0;
  virtual float BoxHalfWidth() = 0;
  virtual float Forward() = 0;
  virtual Vec3 Ball() = 0;
  virtual Vec3 Spot(int32_t index) = 0;
  virtual uint32_t HolderOf(int32_t index) = 0;      // a number in the team
};

inline bool MayTakeSpot(Match& match, uint32_t man, int32_t index) {
  const uint32_t number = man <= 21 ? man % 11 : 0;
  if (match.IsBusy(number)) return false;
  if (match.TeamAsksFirst() && match.Check6405C0(man)) return false;
  const float back = kNumbers.back_of_box_m - match.BoxLine();
  const float width = match.BoxHalfWidth();
  if (!(back <= match.Forward() * match.Ball().x) && !(std::abs(match.Ball().z) <= width)) return true;
  if (match.Spot(index).x > 0.0f) return false;
  if (match.Check6405C0(man) && !(match.Spot(index).x <= kNumbers.far_back_x)) return false;
  const float held = match.HolderOf(index) == number ? kNumbers.held_more_m : 0.0f;
  return !(width + kNumbers.wide_past_box_m + held > std::abs(match.Spot(index).z));
}

}  // namespace pes::take_spot
