// The share up the pitch where PES asks it: (unused, the side, where along the pitch) -> the share.
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "share.hpp"

void pes_fn_140A48A30(PesState& s);

namespace {

using pes::At;
using pes::shape::Main;

enum { RDX = 2, R8 = 8 };
constexpr uint64_t kMainPitch = 0x2AA8;

void UpShareOfThePitch(PesState& s) {
  const pes::StackRoom room(s, 0x28);
  const uint64_t x = s.gpr[R8], pitch = At<uint64_t>(Main() + kMainPitch);
  const uint64_t team = pes::Call<uint64_t>(s, pes_fn_140A48A30, Main(), uint32_t(s.gpr[RDX]));
  const float up = float(At<int8_t>(team + pes::defence::kTeamForward)) * At<float>(x);
  s.set_x_f32(0, pes::depth_share::UpShare(up, At<float>(pitch), pes::depth_share::Numbers{}));
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(142138FF0, UpShareOfThePitch)
