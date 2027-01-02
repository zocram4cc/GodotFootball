// 0x142138CF0: the men of a side near the goal it defends, nearest first, with how each stands to it (asked by 0x142137F90). The rule; what it asks of
// PES's match is Match (pes_adapter.cpp).
#pragma once
#include <cstddef>
#include <cstdint>

#include "../carrier_memory.hpp"

namespace pes::goal_men {

using carrier::Vec3;

struct Man {
  uint8_t here, unknown_01[3];
  int32_t man;
  uint8_t value_638C0, unknown_09[3];  // OPEN
  Vec3 at;
  float distance_m, angle;             // from the middle of the goal
};
static_assert(sizeof(Man) == 32);

struct GoalMen {
  Vec3 goal, post_1, post_2;
  float angle_1, angle_2;  // of the posts, from the middle of the goal
  uint32_t count;
  Man men[11];
};
static_assert(offsetof(GoalMen, count) == 0x2C && offsetof(GoalMen, men) == 0x30);

class Match {
 public:
  virtual float HalfLength() = 0;
  virtual float GoalHalfWidth() = 0;
  virtual int8_t Forward() = 0;                    // of the side
  virtual const Vec3* Place(uint32_t man) = 0;     // his motion is read for every number; the place is looked at only for one on the pitch
  virtual bool OnPitch(uint32_t man) = 0;
  virtual bool LeftOut175E(uint32_t man) = 0;      // the match's +0x175E, OPEN
  virtual float Squared(const Vec3& a, const Vec3& b) = 0;  // 0x140A8F890
  virtual float Angle(const Vec3& from, const Vec3& to) = 0;  // 0x140474C40
  virtual uint8_t Value638C0(uint32_t man) = 0;
  virtual void SortByDistance(Man* men, uint32_t count) = 0;  // PES's sort with its comparison 0x1421399A0

 protected:
  ~Match() = default;
};

void ListGoalMen(Match& m, uint32_t side, GoalMen& out);

}  // namespace pes::goal_men
