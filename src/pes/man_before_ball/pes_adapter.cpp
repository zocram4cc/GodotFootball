// 0x140A4FF30(match ai, man, half angle, carrier too) -> the first man, in PES's lists of those near him, who stands in the wedge from him to the ball
// and can reach it; 255 if none. The test of the wedge is PES's (0x140A8FF10).
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) \
  X(140A489F0) X(140A48A10) X(140A6CF70) X(140439E50) X(140A627E0) X(140507740) X(140A8FF10) X(140A4D350) X(140A4EB80)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::man_before_ball;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R9 = 9 };
constexpr uint64_t kContextAnalysis = 0x18, kBodyPosition = 0x55C, kBodySpeed = 0x574;

uint32_t Find(PesState& s, uint64_t context, uint32_t man, float half_angle, bool carrier_too) {
  const Numbers& n = kPes;
  const uint64_t base = s.gpr[RSP];  // PES's stack at its calls
  const uint64_t bearing_at = base + 0x118, mine = base + 0x40, his_next = base + 0x30, asked = base + 0x100;
  const uint64_t analysis = At<uint64_t>(context + kContextAnalysis);
  const uint64_t ball = At<uint64_t>(Main() + kMainBall);
  CallFromPesFrame(s, pes_fn_140A489F0, Main(), man);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  const auto next_place = [](uint64_t of, uint64_t to) {
    const Vec3& speed = At<Vec3>(of + kBodySpeed);
    const Vec3& at = At<Vec3>(of + kBodyPosition);
    At<Vec3>(to) = Vec3{speed.x + at.x, speed.y + at.y, speed.z + at.z};
  };
  next_place(body, mine);
  const uint64_t soon = CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, 1);
  const float to_ball = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, bearing_at, mine, soon));
  const Vec3& there = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, 1));
  const float dz = At<float>(mine + 8) - there.z, dx = At<float>(mine) - there.x;
  const float far = std::sqrt(dz * dz + dx * dx);
  uint32_t carrier = 0xFF;
  if (!carrier_too) carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, context, 0);
  const uint64_t lists = CallFromPesFrame<uint64_t>(s, pes_fn_140507740, analysis, man);

  for (int side = 0; side < 2; ++side) {
    for (uint32_t i = 0; i < 11; ++i) {
      const uint64_t entry = lists + (uint64_t(side) * 11 + i) * 8;
      const uint32_t other = At<uint32_t>(entry);
      if (other > 21 || man == other || other == carrier) continue;
      if (At<float>(entry + 4) > far * far + n.farther_squared) break;
      const uint64_t his = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), other);
      const uint64_t think = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), other);
      if (!(far > n.short_of_ball)) continue;
      next_place(his, his_next);
      if (!CallFromPesFrame<bool>(s, pes_fn_140A8FF10, his_next, mine, to_ball, half_angle, far - n.short_of_ball, 0.0f)) continue;
      const uint32_t frame = CallFromPesFrame<uint32_t>(s, pes_fn_140A4D350, ball, his + kBodyPosition);
      At<int32_t>(asked) = n.reach_of;
      const uint64_t at = CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, frame);
      const float reach = CallFromPesFrame<float>(s, pes_fn_140A4EB80, think, asked);
      if (!(At<float>(at + 4) > reach + n.reaches_more)) return other;
    }
  }
  return 0xFF;
}

void FindsHim(PesState& s) {
  const uint64_t context = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const float half_angle = s.x_f32(2);
  const bool carrier_too = uint8_t(s.gpr[R9]) != 0;
  s.gpr[RSP] -= 0xF8;
  const uint32_t found = Find(s, context, man, half_angle, carrier_too);
  s.gpr[RSP] += 0xF8;
  s.gpr[RAX] = found;
}

}  // namespace

PES_REPLACE_ANSWERS(140A4FF30, FindsHim, 4, {s.gpr[RCX], 0x20})
