// Between PES's match and frames.hpp.
#include <cmath>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "frames.hpp"

#define PES_FUNCTIONS(X) X(140A6CF70) X(140A6CEF0) X(140A57720) X(140A57800) X(140A57710) X(140439E50)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::AddressOf;
using pes::carrier::Vec3;

constexpr uint64_t kEntryBelow = 0x78;  // three registers and 0x60 bytes

struct Ball {
  PesState& s;
  uint64_t ball;

  const Vec3& In(int frame) { return At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, frame)); }
  int NotedFrame() { return CallFromPesFrame<int32_t>(s, pes_fn_140A6CEF0, ball, 0); }
  bool Standing() {
    const Vec3& speed = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57720, ball));
    return std::sqrt(speed.z * speed.z + speed.x * speed.x) == 0.0f;
  }
  // Degrees between the ball's heading and the way to the point, 0 to 180.
  float OffHeading(const Vec3& point) {
    float bearing[4] = {};
    const uint64_t now = CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, ball);
    const uint64_t way = CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, AddressOf(bearing), now, AddressOf(point));
    const uint64_t heading = CallFromPesFrame<uint64_t>(s, pes_fn_140A57710, ball);
    float off = At<float>(way) - At<float>(heading);
    if (std::fabs(off) > 180.0f) off -= (0.0f > off ? -1.0f : 1.0f) * 360.0f;
    return std::fabs(off);
  }
};

// (ball, point) -> frames
void FramesToPoint(PesState& s) {
  enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
  Ball ball{s, s.gpr[RCX]};
  const Vec3& point = At<const Vec3>(s.gpr[RDX]);
  s.gpr[RSP] -= kEntryBelow;
  const int frames = pes::ball_to_point::Frames(pes::ball_to_point::kPes, ball, point);
  s.gpr[RSP] += kEntryBelow;
  s.gpr[RAX] = uint32_t(frames);
}

}  // namespace

PES_REPLACE_ANSWERS(140A4D350, FramesToPoint, 4)
