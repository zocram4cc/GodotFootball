// Send the ball on, away from the man (0x1409D8AB0). See README.md.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X) \
  X(140A57650) X(140A57450) X(140A48A10) X(140A6CF70) X(140439E50) X(140A8F7C0) X(141E532D0) X(1406F0590)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kMainBall = 0x40, kBodyPosition = 0x55C, kQueryMan = 0x4, kOutKind = 0x0, kOutSpeed = 0x9C;
constexpr uint64_t kFrame = 0x58;
constexpr int kTick = 23;
constexpr float kPaceShare = 0.7f;
constexpr uint32_t kKind = 10, kAsked = 4;  // OPEN both

// The speed given: 0.7 of the ball's at tick 23, from the man towards the ball; upwards what the ball has there, per tick.
void SendOn(PesState& s) {
  const uint64_t rsp = s.gpr[RSP], out = s.gpr[RCX], query = s.gpr[RDX];
  s.gpr[RSP] = rsp - kFrame;
  const float pace = CallFromPesFrame<float>(s, pes_fn_140A57650, At<uint64_t>(Main() + kMainBall), kTick);
  Vec3 room{};
  CallFromPesFrame(s, pes_fn_140A57450, At<uint64_t>(Main() + kMainBall), AddressOf(room), kTick);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), At<uint32_t>(query + kQueryMan));
  const uint64_t ball = CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, At<uint64_t>(Main() + kMainBall), kTick);
  float angle = 0.0f;
  CallFromPesFrame(s, pes_fn_140439E50, AddressOf(angle), body + kBodyPosition, ball);
  Vec3 speed{};
  CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(speed), AddressOf(angle), pace * kPaceShare);
  const float rate = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  speed.y = room.y / rate;
  uint32_t asked = kAsked;
  CallFromPesFrame(s, pes_fn_1406F0590, out, AddressOf(asked));
  At<Vec3>(out + kOutSpeed) = speed;
  At<uint32_t>(out + kOutKind) = kKind;
  s.gpr[RSP] = rsp;
}

}  // namespace

PES_REPLACE(1409D8AB0, SendOn, {s.gpr[RCX] + kOutKind, 4}, {s.gpr[RCX] + kOutSpeed, sizeof(Vec3)})
