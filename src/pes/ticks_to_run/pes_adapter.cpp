// Between PES's match and run.hpp: 0x140654E60, (-, a player, two things that give the place, the distance, whether he turns as he runs) -> ticks.
#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "run.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140439E50) X(14043A0A0) X(141E532D0) X(140A6C6D0) X(140A92D40) X(140A92C80) X(140A48910)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xF8, kBearingAt = 0x34, kVelocityAt = 0x38;  // the last two from its stack pointer
constexpr uint64_t kFacing = 0x554, kClipMotion = 0x01;

class Man {
 public:
  Man(PesState& s, uint64_t stack) : s_(s), stack_(stack), player_(s.gpr[RDX]), one_(s.gpr[R8]), other_(s.gpr[R9]) {}

  void Look() { motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_); }
  float TicksPerSecondAsNumber() { return Ask<float>(pes_fn_141E532D0); }
  float BearingToThePlace() {
    facing_ = At<float>(motion_ + kFacing);
    const float bearing = At<float>(Ask<uint64_t>(pes_fn_140439E50, stack_ + kBearingAt, other_, one_));
    At<float>(stack_ + kBearingAt) = bearing;
    return bearing;
  }
  float OffHisFacing(float bearing) { return Apart(facing_, bearing); }
  float Apart(float one, float other) { return Ask<float>(pes_fn_14043A0A0, one, other); }
  float HeadingOfHisRun(float speed_made_of) {
    const Vec3 v = Velocity(speed_made_of);
    if (v.z == 0 && v.x == 0) return 0;
    float radians = Ask<float>(pes_fn_140A92D40, v.x, v.z);
    if (0 > radians) radians += 6.28318548f;
    return radians * 57.2957764f;
  }
  float Speed(float speed_made_of) {
    const Vec3 v = Velocity(speed_made_of);
    return std::sqrt(v.z * v.z + v.x * v.x);
  }
  float UnknownOfAnAngle(float degrees) { return Ask<float>(pes_fn_140A92C80, degrees, 1.0f); }
  int MotionByte() { return At<uint8_t>(Ask<uint64_t>(pes_fn_140A48910, Main(), player_) + kClipMotion); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  Vec3 Velocity(float speed_made_of) {
    const float a_tick = speed_made_of / TicksPerSecondAsNumber();
    return At<Vec3>(Ask<uint64_t>(pes_fn_140A6C6D0, motion_, stack_ + kVelocityAt, a_tick));
  }

  PesState& s_;
  const uint64_t stack_, player_, one_, other_;
  uint64_t motion_ = 0;
  float facing_ = 0;
};

void RunTicks(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const float distance = At<float>(entry + 0x28);
  const bool turning = At<uint8_t>(entry + 0x30) != 0;
  Man he(s, entry - kFrame);
  s.gpr[RSP] = entry - kFrame;
  const uint32_t ticks = pes::ticks_to_run::TicksToRun(he, distance, turning);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = ticks;
}

}  // namespace

PES_REPLACE_ANSWERS(140654E60, RunTicks, 4)
