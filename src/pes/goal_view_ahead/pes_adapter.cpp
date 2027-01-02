// Between PES's match and view.hpp: how a man will see the goal in so many ticks (0x14063E140).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "view.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(14063C560) X(140698320) X(140698340) X(140698C30) X(1406997A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x418;  // PES's stack below its caller's: what it calls runs there
// Where on it PES keeps what it lends out.
constexpr uint64_t kPlace = 0x30, kHim = 0x40, kList = 0xA0, kSeen = 0x250;
constexpr int kListed = 15;
constexpr uint64_t kEachListed = 0x1C;

class View {
 public:
  View(PesState& s, uint64_t teams, uint32_t player, uint64_t stack) : s_(s), teams_(teams), player_(player), stack_(stack) {}
  void LookAtHim() {
    motion_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), player_);
    CallFromPesFrame(s_, pes_fn_14063C560, stack_ + kHim, teams_, player_);
  }
  void PlaceHimIn(uint32_t ticks) {
    const Vec3 &at = At<Vec3>(motion_ + kMotionAt), &v = At<Vec3>(motion_ + kMotionVelocity);
    const float t = float(ticks);
    At<Vec3>(stack_ + kPlace) = {t * v.x + at.x, t * v.y + at.y, t * v.z + at.z};
  }
  void ListAroundTheGoal() {
    for (int i = 0; i < kListed; ++i) CallFromPesFrame(s_, pes_fn_140698320, stack_ + kList + i * kEachListed);
    CallFromPesFrame(s_, pes_fn_140698340, stack_ + kList, teams_, stack_ + kHim, 0);
  }
  void LookFromThere() { CallFromPesFrame(s_, pes_fn_140698C30, stack_ + kSeen, teams_, stack_ + kHim, stack_ + kPlace, stack_ + kList, 0); }
  bool Answers() { return CallFromPesFrame<bool>(s_, pes_fn_1406997A0, stack_ + kSeen); }

 private:
  static constexpr uint64_t kMotionAt = 0x55C, kMotionVelocity = 0x574;
  PesState& s_;
  const uint64_t teams_;
  const uint32_t player_;
  const uint64_t stack_;
  uint64_t motion_ = 0;
};

// (the teams, the man, ticks ahead) -> whether
void Test(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  View view(s, s.gpr[RCX], uint32_t(s.gpr[RDX]), entry - kFrame);
  const uint32_t ticks = uint32_t(s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  const bool holds = pes::goal_view_ahead::Holds(view, ticks);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = holds;
}

}  // namespace

PES_REPLACE_ANSWERS(14063E140, Test, 1)
