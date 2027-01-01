// PES's 0x140A4E250: (unused, a man, a distance, frames as a byte) -> the men of the other side near him so many frames on.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../vectors.hpp"
#include "near.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(141E532D0) X(140A6C6D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;
using namespace pes::opponents_near;

enum { RAX = 0, RDX = 2, RSP = 4, R9 = 9 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kBodyPlace = 0x55C;

void OpponentsNear(PesState& s) {
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const float within = s.x_f32(2);
  const float frames = float(uint8_t(s.gpr[R9]));
  if (man > 21) {
    s.gpr[RAX] = 0;
    return;
  }
  s.gpr[RSP] -= 0x88;
  const uint64_t velocity_at = s.gpr[RSP] + 0x20;
  const auto moving = [&](uint64_t body) {
    const float fps = CallFromPesFrame<float>(s, pes_fn_141E532D0);
    const uint64_t v = CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, body, velocity_at, kAhead / fps);
    const Vec3 velocity = At<Vec3>(v), place = At<Vec3>(body + kBodyPlace);
    return Moving{place.x, place.z, velocity.x, velocity.z};
  };
  const uint64_t main = At<uint64_t>(kMatchMain);
  const Moving him = moving(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main, man));
  const int other_side = (int32_t(man) >= 11 ? 1 : 0) ^ 1;
  uint8_t count = 0;
  for (int k = 0; k < 11; ++k) {
    const uint32_t other = uint32_t(other_side * 11 + k);
    if (other > 21) continue;
    if (NearThen(him, moving(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), other)), frames, within)) ++count;
  }
  s.gpr[RSP] += 0x88;
  s.gpr[RAX] = count;
}

}  // namespace

PES_REPLACE_ANSWERS(140A4E250, OpponentsNear, 1)
