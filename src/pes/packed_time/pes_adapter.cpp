// A duration of a table's entry in frames (0x1406B11E0, asked by 0x1406F9B70): byte 2 of the entry's word from bit 21, doubled, in sixtieths of a
// second, over `speed`. UNPROVEN.
#include <bit>
#include <xmmintrin.h>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"

void pes_fn_141E532D0(PesState& s);

namespace {

using pes::At;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R9 = 9 };
constexpr uint64_t kNothing = 0x1436F23D8;

void Frames(PesState& s) {
  constexpr uint64_t kBelow = 0x38;  // one register and 0x30 bytes
  const uint64_t table = s.gpr[RCX];
  const uint32_t which = uint32_t(s.gpr[RDX]), k = uint32_t(s.gpr[R9]);
  float speed = s.x_f32(2);
  s.gpr[RSP] -= kBelow;
  const uint64_t entry = which < 4389 ? At<uint64_t>(table) + uint64_t(which) * 912 : At<uint64_t>(table + 8);
  uint64_t word = kNothing;
  if (k < At<uint8_t>(entry + 4)) {
    word = At<uint64_t>(entry + uint64_t(k) * 8 + 0x90);
    if (word == 0) word = kNothing;
  }
  const uint32_t packed = At<uint32_t>(word) >> 21;
  float fps = pes::CallFromPesFrame<float>(s, pes_fn_141E532D0);
  if (0.0f >= speed) speed = 1.0f;
  if (0.0f >= fps) fps = pes::CallFromPesFrame<float>(s, pes_fn_141E532D0);
  fps /= 60.0f;
  float frames = float(uint8_t(packed));
  frames = (frames + frames) / speed * fps + 0.5f;
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = uint32_t(_mm_cvttss_si32(_mm_set_ss(frames)));
}

}  // namespace

PES_REPLACE_ANSWERS(1406B11E0, Frames, 4)
