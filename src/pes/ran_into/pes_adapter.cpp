// Between PES's match and ran_into.hpp: (the match's AI, the man, the other) -> whether.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "ran_into.hpp"

#define PES_FUNCTIONS(X) X(140A6C8F0) X(141E532D0) X(140A6E340) X(140A63DA0) X(140A639A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::touch::AddressOf;
using pes::touch::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x80, kVelocityAt = 0x30, kOneAt = 0x50;  // of our stack
constexpr uint64_t kBitsAt = 0x08, kContactAt = 0x1C, kNextAt = 0x47, kFlagAt = 0x3C;  // of what a man's body does

class Memory : public pes::ran_into::Match {
 public:
  Memory(PesState& s, uint64_t teams, uint32_t man, uint32_t other) : s_(s), teams_(teams), man_(man), other_(other) {}

  pes::ran_into::Doing His() override { return Of(man_); }
  pes::ran_into::Doing Theirs() override { return Of(other_); }
  float HisSpeed() override {
    const pes::touch::Motion& motion = pes::touch::MotionOf(s_, man_);
    const Vec3& v = At<Vec3>(Ask<uint64_t>(pes_fn_140A6C8F0, AddressOf(motion), Slot(kVelocityAt)));
    return std::sqrt(v.z * v.z + v.x * v.x);
  }
  float FramesPerSecond() override { return Ask<float>(pes_fn_141E532D0); }
  bool IsATouch(int motion) override { return Ask(pes_fn_140A6E340, motion); }
  bool Asked63DA0(bool* one) override {
    At<uint8_t>(Slot(kOneAt)) = 0;
    const bool answer = Ask(pes_fn_140A63DA0, teams_, man_, Slot(kOneAt), uint8_t{1});
    *one = At<uint8_t>(Slot(kOneAt)) == 1;
    return answer;
  }

 private:
  template <class R = bool, class... A>
  R Ask(void (*fn)(PesState&), A... args) { return CallFromPesFrame<R>(s_, fn, args...); }
  uint64_t Slot(uint64_t at) { return s_.gpr[RSP] + at; }
  pes::ran_into::Doing Of(uint32_t player) {
    const pes::touch::Doing& doing = pes::touch::DoingOf(s_, player);
    const uint64_t at = AddressOf(doing);
    return {doing.action,          doing.frame,
            At<uint16_t>(at + kContactAt), At<int8_t>(at + kNextAt),
            At<uint8_t>(at + kFlagAt) != 0, At<uint64_t>(at + kBitsAt)};
  }

  PesState& s_;
  const uint64_t teams_;
  const uint32_t man_, other_;
};

void RanInto(PesState& s) {
  const uint64_t teams = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]), other = uint32_t(s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  Memory match(s, teams, man, other);
  const bool ran = pes::ran_into::RanInto(match);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = ran;
}

}  // namespace

PES_REPLACE_ANSWERS(140A639A0, RanInto, 1)
