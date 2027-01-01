// Between PES's match and cone.hpp (0x14061B3A0).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "cone.hpp"

void pes_fn_140A48A10(PesState& s);
void pes_fn_140A92D40(PesState& s);
void pes_fn_14043A0A0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0xB8;  // PES's stack below its caller's
// The further arguments, from the stack pointer at entry.
constexpr uint64_t kArgHeading = 0x28, kArgWidth = 0x30, kArgTicks = 0x38, kArgSkipped = 0x40;
constexpr uint64_t kPlayers = 0x1436F3DC8, kMotionPosition = 0x55C, kMotionVelocity = 0x574;

class Men {
 public:
  explicit Men(PesState& s) : s_(s) {}

  void LooksAtMan(int man) { motion_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, At<uint64_t>(kPlayers), uint32_t(man)); }
  float X() const { return At<float>(motion_ + kMotionPosition); }
  float Z() const { return At<float>(motion_ + kMotionPosition + 8); }
  float VelocityX() const { return At<float>(motion_ + kMotionVelocity); }
  float VelocityZ() const { return At<float>(motion_ + kMotionVelocity + 8); }
  float Bearing(float dx, float dz) {
    constexpr float kTurn = 6.28318548f, kDegrees = 57.2957764f;
    float radians = CallFromPesFrame<float>(s_, pes_fn_140A92D40, dx, dz);
    if (0.0f > radians) radians += kTurn;
    return radians * kDegrees;
  }
  float Difference(float from, float to) { return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, from, to); }

 private:
  PesState& s_;
  uint64_t motion_ = 0;
};

// (not read, the side, the point, the reach, the heading, the width, the ticks ahead, the men left out) -> yes or no
void HasTheSideAManInTheCone(PesState& s) {
  const uint64_t entry = s.gpr[RSP], point = s.gpr[R8];
  const int side = int32_t(s.gpr[RDX]);
  const pes::side_in_cone::Cone cone{s.x_f32(3), At<float>(entry + kArgHeading), At<float>(entry + kArgWidth),
                                     At<uint8_t>(entry + kArgTicks), At<int32_t>(entry + kArgSkipped)};
  Men men(s);
  s.gpr[RSP] = entry - kFrame;
  const bool inside = pes::side_in_cone::HasAManInside(men, side, At<float>(point), At<float>(point + 8), cone);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = inside;
}

}  // namespace

PES_REPLACE_ANSWERS(14061B3A0, HasTheSideAManInTheCone, 1)
