// Between PES's match and across.hpp: 0x1406792A0, (-, the side, a player, the point, the tick) -> yes or no.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "across.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A57710) X(14043A0A0) X(140A48A10) X(140A57650) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x58;
constexpr uint64_t kTeamHeading = 0x250, kTeamDirection = 0x254, kFieldGoalHalfWidth = 0x08, kFieldGoalAreaLine = 0x10;

class Ball {
 public:
  Ball(PesState& s) : s_(s), side_(s.gpr[RDX]), player_(s.gpr[R8]), point_(s.gpr[R9]) {}

  void Look() {
    field_ = At<uint64_t>(Main() + kMainField);
    half_length_ = At<float>(field_);
    goal_half_width_ = At<float>(field_ + kFieldGoalHalfWidth);
    direction_ = At<int8_t>(Ask<uint64_t>(pes_fn_140A48A30, Main(), side_) + kTeamDirection);
  }
  float PointX() const { return At<float>(point_); }
  float PointZ() const { return At<float>(point_ + 8); }
  float HalfLength() const { return half_length_; }
  float GoalHalfWidth() const { return goal_half_width_; }
  int8_t Direction() const { return direction_; }
  float GoalAreaLine() const { return At<float>(At<uint64_t>(Main() + kMainField) + kFieldGoalAreaLine); }
  float BallsWay() {
    ball_ = At<uint64_t>(Main() + kMainBall);
    return At<float>(Ask<uint64_t>(pes_fn_140A57710, ball_));
  }
  float OffHisSidesWay(float way) {
    const float heading = At<float>(Ask<uint64_t>(pes_fn_140A48A30, Main(), side_) + kTeamHeading);
    return Ask<float>(pes_fn_14043A0A0, heading, way);
  }
  float HisX() { return At<float>(Ask<uint64_t>(pes_fn_140A48A10, Main(), player_) + kMotionPosition); }
  float BallSpeedAt(int tick) { return Ask<float>(pes_fn_140A57650, ball_, tick); }
  float TicksPerSecondAsNumber() { return Ask<float>(pes_fn_141E532D0); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t side_, player_, point_;
  uint64_t field_ = 0, ball_ = 0;
  float half_length_ = 0, goal_half_width_ = 0;
  int8_t direction_ = 0;
};

void AcrossTheGoal(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const int32_t tick = At<int32_t>(entry + 0x28);
  Ball he(s);
  s.gpr[RSP] = entry - kFrame;
  const bool yes = pes::ball_across_goal::IsOneForHim(he, tick);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(1406792A0, AcrossTheGoal, 1)
