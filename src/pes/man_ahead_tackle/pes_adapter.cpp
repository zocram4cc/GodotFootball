// PES 0x140653EA0 (asked by 0x14092FF60): 0x140653D50 is handed the ball and where the man himself can be, both as many frames on as
// 0x140653480 says; the ball where it will then be if he has it, else where it is to be met.
#include <cmath>
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) \
  X(140653480) X(140A48A10) X(141E532D0) X(140A6C6D0) X(140A75740) X(140A627E0) X(140A6CF70) X(140653D50)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using namespace pes::defence;
using pes::At;
using pes::CallFromPesFrame;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr float kLimitHanded = 0.6944444179534912f;  // over the frame rate, to 0x140A6C6D0; OPEN

template <typename T>
uint64_t AddressOf(T& object) {
  return reinterpret_cast<uint64_t>(&object);
}

void Hand(PesState& s, uint64_t out, uint64_t teams, uint64_t third, uint32_t man) {
  const auto main = [] { return At<uint64_t>(kMatchMain); };
  const uint32_t frames = CallFromPesFrame<uint32_t>(s, pes_fn_140653480, teams, man);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), man);
  const float limit = kLimitHanded / CallFromPesFrame<float>(s, pes_fn_141E532D0);
  float room[4];
  const uint64_t v = CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, body, AddressOf(room), limit);
  const float x = At<float>(v), y = At<float>(v + 4), z = At<float>(v + 8);
  const float speed = std::sqrt(y * y + x * x + z * z);
  Vec3 his{};
  CallFromPesFrame(s, pes_fn_140A75740, body, AddressOf(his), frames, body + kMotionPosition, speed, 0);
  uint64_t ball;
  if (CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0) != man)
    ball = At<uint64_t>(teams + 0x18) + kAnalysisBall;
  else
    ball = CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, At<uint64_t>(main() + kMainBall), frames);
  CallFromPesFrame(s, pes_fn_140653D50, out, teams, third, man, ball, AddressOf(his));
}
// (out, teams, third, man) -> out
void AskHand(PesState& s) {
  constexpr uint64_t kBelow = 0x68;  // three registers and 80 bytes
  const uint64_t out = s.gpr[RCX], teams = s.gpr[RDX], third = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[R9]);
  s.gpr[RSP] -= kBelow;
  Hand(s, out, teams, third, man);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(140653EA0, AskHand, 8)
