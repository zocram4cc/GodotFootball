// Between PES's match and goalward.hpp (0x14062FE40).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "goalward.hpp"

#define PES_FUNCTIONS(X) X(140A57800) X(140A48A30) X(140A4DB20) X(140A57720) X(14046F230)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x28;                          // PES's stack below its caller's
constexpr uint64_t kWayOfSide = 0x10, kWayOfBall = 0x18;  // lent to callees, in the caller's room
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersBall = 0x40, kAskSide = 0x10, kTeamDirection = 0x254, kBallUnknown04 = 0x04;

class Ball {
 public:
  Ball(PesState& s, uint64_t ask, uint64_t entry) : s_(s), ask_(ask), entry_(entry) {}

  float BallHeight() {
    ball_ = At<uint64_t>(At<uint64_t>(kPlayers) + kPlayersBall);
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, ball_) + 4);
  }
  float BallUnknown04() const { return At<float>(ball_ + kBallUnknown04); }
  void AsksTheWayOfTheSide() {
    const uint64_t team =
        CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, At<uint64_t>(kPlayers), At<uint32_t>(ask_ + kAskSide));
    CallFromPesFrame(s_, pes_fn_140A4DB20, entry_ + kWayOfSide, uint32_t(At<uint8_t>(team + kTeamDirection)));
  }
  float WayOfTheBall() {
    const uint64_t speed = CallFromPesFrame<uint64_t>(s_, pes_fn_140A57720, ball_);
    const uint64_t way = CallFromPesFrame<uint64_t>(s_, pes_fn_14046F230, speed, entry_ + kWayOfBall);
    return At<float>(way);
  }
  float SidesWay() const { return At<float>(entry_ + kWayOfSide); }

 private:
  PesState& s_;
  const uint64_t ask_, entry_;
  uint64_t ball_ = 0;
};

// (the asker: its side at +0x10; a switch that says no) -> yes or no
void IsTheHighBallGoingThatWay(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Ball ball(s, s.gpr[RCX], entry);
  const uint32_t refused = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  const bool going = refused == 0 && pes::ball_goalward::IsGoingThatWay(ball);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = going;
}

}  // namespace

PES_REPLACE_ANSWERS(14062FE40, IsTheHighBallGoingThatWay, 1)
