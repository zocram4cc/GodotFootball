// Between PES's match and flags.hpp.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "../carrier_memory.hpp"
#include "flags.hpp"

#define PES_FUNCTIONS(X) X(140A57710) X(140A57450) X(140A48A10) X(140A76240) X(140439E50)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::spot_measure::Vec3;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// What the caller keeps: his motion, each side's team, the ball and the man.
constexpr uint64_t kHisMotion = 0x00, kTeamOfSide = 0x18, kBallObject = 0x58, kMan = 0x60;
constexpr uint64_t kMotionFacing = 0x554, kMotionPosition = 0x55C, kTeamMan78 = 0x78;
constexpr uint64_t kFrame = 0x88, kScratch = 0x20, kAngle = 0x98;

class PesMatch final : public pes::spot_measure::FlagsMatch {
 public:
  PesMatch(PesState& s, uint64_t asked, uint64_t spot, uint64_t heading, uint64_t which)
      : s_(s), asked_(asked), spot_(spot), heading_(heading), which_(which) {}

  float BallHeading() override {
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57710, At<uint64_t>(asked_ + kBallObject)));
  }
  float Facing() override { return At<float>(At<uint64_t>(asked_ + kHisMotion) + kMotionFacing); }
  const Vec3& HisPlace() override { return At<Vec3>(At<uint64_t>(asked_ + kHisMotion) + kMotionPosition); }
  float Heading() override { return At<float>(heading_); }
  float Height57450() override {
    const uint64_t out = s_.gpr[RSP] + kScratch;
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57450, At<uint64_t>(asked_ + kBallObject), out, At<uint32_t>(which_)) + 4);
  }
  int32_t TheirMan78() override {
    const uint32_t man = At<uint32_t>(asked_ + kMan);
    const int side = man >= 11 && man < 22 ? 1 : 0;
    const int other = side < 2 ? side ^ 1 : 0;
    return At<int32_t>(At<uint64_t>(asked_ + kTeamOfSide + other * 8) + kTeamMan78);
  }
  float SpotToHisPoint(uint32_t man) override {
    const uint64_t motion = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, At<uint64_t>(pes::carrier::kMatchMain), man);
    const Vec3 point = At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A76240, motion));
    At<Vec3>(s_.gpr[RSP] + kScratch) = point;
    const uint64_t out = s_.gpr[RSP] + kAngle;
    CallFromPesFrame(s_, pes_fn_140439E50, out, spot_, s_.gpr[RSP] + kScratch);
    return At<float>(out);
  }

 private:
  PesState& s_;
  uint64_t asked_, spot_, heading_, which_;
};

// (unused, asked, spot, heading, which) -> the bits
void SpotFlags(PesState& s) {
  const uint64_t asked = s.gpr[RDX], spot = s.gpr[R8], heading = s.gpr[R9], which = s.rd(s.gpr[RSP] + 0x28, 8);
  s.gpr[RSP] -= kFrame;
  PesMatch match(s, asked, spot, heading, which);
  const uint32_t flags = pes::spot_measure::SpotFlags(match, At<Vec3>(spot));
  s.gpr[RSP] += kFrame;
  s.gpr[RAX] = flags;
}

}  // namespace

PES_REPLACE_ANSWERS(1406785F0, SpotFlags, 4)
