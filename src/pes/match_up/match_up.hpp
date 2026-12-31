// What becomes of the order to face the man on the ball (MATCH_UP): the man who has it either stands off him (DELAY), goes at him (PRESS), or
// does what a scripted scene or a drill says (0x1406295A0). Asked every frame he thinks; it answers and changes nothing.
#pragma once
#include <optional>

#include "../defence_match.hpp"
#include "numbers.hpp"

namespace pes::match_up {

using pes::At;
using pes::carrier::Vec3;
using pes::defence::Order;

class FacingTheCarrier : protected pes::defence::Match {
 public:
  FacingTheCarrier(PesState& s, uint64_t teams, uint32_t player);
  // PES's number for the action.
  int32_t Answer();

 private:
  // What holds him before anything about the carrier is asked.
  std::optional<Order> OutOfPlay();
  std::optional<Order> Drill() const;
  std::optional<Order> Teammates();  // and sets teammate_presses_
  // The carrier, and who gets to the ball.
  std::optional<Order> CarrierCaught();
  std::optional<Order> RaceForTheBall();
  std::optional<Order> TeamCalls();
  std::optional<Order> OwnAction();
  std::optional<Order> Chances();
  std::optional<Order> OffTheLine();
  Order IsCovered();

  bool IsStillToTouchTheBall(const pes::defence::Running& does);
  bool IsAmongTheFirst(int men) const;  // of his side, along the pitch
  bool Covers(int number, int32_t order) const;
  bool IsByOurBox();
  float Frames(float seconds);  // whole frames
  float DistanceToBall() const;  // his
  int Level();                  // of the team, 0 to 6
  int32_t MyOrder() const { return At<int32_t>(body_ + pes::defence::kMotionAction); }
  float Deep(const Vec3& world) const { return forward_ * world.x; }  // own frame
  uint32_t Man(int number) const { return uint32_t(side_ * pes::defence::kTeamSize + number); }

  const uint32_t me_;
  const uint64_t team_, body_;
  const float forward_;
  uint32_t carrier_ = pes::defence::kNobody, holder_ = pes::defence::kNobody, since_ = 0;
  bool teammate_presses_ = false, by_our_box_ = false;
  float reference_ = 0;  // the heading from which he and his cover are judged
};

}  // namespace pes::match_up
