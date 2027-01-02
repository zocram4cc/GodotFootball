// Between PES's match and straight_to.hpp (0x140928120). The question itself (0x140678950) stays translated.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "straight_to.hpp"

#define PES_FUNCTIONS(X) X(140A92D40) X(140678950)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;

enum { RAX = 0, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x68, kFifth = 0x28, kSixth = 0x30;
constexpr float kDegreesPerRadian = 57.2957763671875f, kTwoPi = 6.2831854820251465f;

class Walker {
 public:
  Walker(PesState& s, uint64_t ai, uint64_t body, uint64_t place, uint64_t sixth) : s_(s), ai_(ai), body_(body), place_(place), sixth_(sixth) {}

  float BearingToThePlace() {
    const Vec3 &at = At<Vec3>(body_ + kMotionPosition), &to = At<Vec3>(place_);
    if (to.z == at.z && to.x == at.x) return 0;
    float radians = Call<float>(s_, pes_fn_140A92D40, to.x - at.x, to.z - at.z);
    if (0 > radians) radians += kTwoPi;
    return radians * kDegreesPerRadian;
  }
  uint64_t AskOn(float bearing) {
    int32_t first = 2, second = 0;  // PES hands room for two answers nobody reads here
    return Call<uint64_t>(s_, pes_fn_140678950, ai_, body_, place_, sixth_, AddressOf(second), AddressOf(first), bearing, uint8_t{0}, uint8_t{1},
                          0);
  }

 private:
  PesState& s_;
  const uint64_t ai_, body_, place_, sixth_;
};

// (-, -, computer's team, the man's body, the place, a sixth thing)
void AsksAboutGoingStraight(PesState& s) {
  const uint64_t entry = s.gpr[RSP], ai = s.gpr[R8], body = s.gpr[R9];
  Walker man(s, ai, body, At<uint64_t>(entry + kFifth), At<uint64_t>(entry + kSixth));
  s.gpr[RSP] = entry - kFrame;
  const uint64_t answer = pes::straight_to::GoingStraight(man);
  s.gpr[RSP] = entry, s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(140928120, AsksAboutGoingStraight, 1)
