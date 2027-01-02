// Between PES's match and ahead.hpp (0x140597FF0).
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "ahead.hpp"

#define PES_FUNCTIONS(X)                                                                                                                     \
  X(140A48A10) X(141E532D0) X(140A6C6D0) X(140A92D40) X(140A6E6B0) X(140A8F7C0) X(140A75720) X(140A74160) X(140A489F0) X(140A58320)          \
  X(140597E90)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xD8;  // PES's stack below its caller's
constexpr uint64_t kSpeed = 0x20, kWay = 0xE0;  // lent to callees; the way lies in the caller's room
constexpr uint64_t kPlayers = 0x1436F3DC8, kMotionPosition = 0x55C;

struct Vec {
  float x, y, z;
};

class Man {
 public:
  Man(PesState& s, uint64_t out, uint32_t man, uint64_t stack) : s_(s), out_(out), man_(man), stack_(stack) {}

  float HeadingDeg(float share) {
    constexpr float kTurn = 6.28318548f, kDegrees = 57.2957764f;
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, At<uint64_t>(kPlayers), man_);
    const Vec& v = Velocity(share);
    if (v.z == 0.0f && v.x == 0.0f) return 0.0f;
    float radians = Ask<float>(pes_fn_140A92D40, v.x, v.z);
    if (0.0f > radians) radians += kTurn;
    return radians * kDegrees;
  }
  float Speed(float share) {
    const Vec& v = Velocity(share);
    return std::sqrt(v.z * v.z + v.x * v.x);
  }
  void StartsWhereHeStands() { At<Vec>(out_) = At<Vec>(motion_ + kMotionPosition); }
  bool IsMovedStepByStep() { return Ask<bool>(pes_fn_140A6E6B0, motion_); }
  void MovesStraight(float heading, float metres) {
    float& way = At<float>(stack_ + kWay);
    way = heading;
    if (0.0f > heading) way = heading + 360.0f;
    else if (heading >= 360.0f) way = heading - 360.0f;
    Ask<void>(pes_fn_140A8F7C0, out_, stack_ + kWay, metres);
  }
  void LooksUpHowHeSteps() {
    Ask<void>(pes_fn_140A75720, motion_);
    const uint8_t flag = Ask<uint8_t>(pes_fn_140A74160, motion_);  // the waypoint he is at, not a yes or no
    At<uint8_t>(stack_ + kWay) = flag;
  }
  float TicksPerSecond() { return Ask<float>(pes_fn_141E532D0); }
  int BodyKind() {
    const uint64_t body = Ask<uint64_t>(pes_fn_140A489F0, At<uint64_t>(kPlayers), man_);
    return Ask<int32_t>(pes_fn_140A58320, body);
  }
  void Steps(float metres) { Ask<void>(pes_fn_140597E90, motion_, metres, out_, stack_ + kWay); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  const Vec& Velocity(float share) {
    const float per_tick = share / TicksPerSecond();
    return At<Vec>(Ask<uint64_t>(pes_fn_140A6C6D0, motion_, stack_ + kSpeed, per_tick));
  }

  PesState& s_;
  const uint64_t out_;
  const uint32_t man_;
  const uint64_t stack_;
  uint64_t motion_ = 0;
};

// (where to answer the place, not read, the man, the ticks) -> where to answer
void WhereWillHeBe(PesState& s) {
  const uint64_t entry = s.gpr[RSP], out = s.gpr[RCX];
  Man he(s, out, uint32_t(s.gpr[R8]), entry - kFrame);
  const uint32_t ticks = uint32_t(s.gpr[R9]);
  s.gpr[RSP] = entry - kFrame;
  pes::man_ahead::Project(he, ticks);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE(140597FF0, WhereWillHeBe, {s.gpr[RCX], 12})
