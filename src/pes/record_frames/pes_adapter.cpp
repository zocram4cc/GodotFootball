// 0x1406AF8E0, asked by 0x140705250: how many frames a block of a record lasts.
#include <cmath>
#include <cstdint>
#include <xmmintrin.h>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"

void pes_fn_141E532D0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// (table, record number, speed, k) -> logic frames: twice a 10-bit figure (bits 13 to 22) of the record's k-th block, at 60 frames a second, over the speed.
constexpr uint64_t kNoBlock = 0x1436F2500;  // PES's own, read where there is none

void Ask(PesState& s) {
  const uint64_t table = s.gpr[RCX];
  const uint32_t number = uint32_t(s.gpr[RDX]), k = uint32_t(s.gpr[R9]);
  float speed = s.x_f32(2);
  s.gpr[RSP] -= 0x38;
  const uint64_t record = number < 4389 ? At<uint64_t>(table) + uint64_t(number) * 912 : At<uint64_t>(table + 8);
  uint64_t block = kNoBlock;
  if (k < At<uint8_t>(record + 5) && At<uint64_t>(record + uint64_t(k) * 8 + 0xA0)) block = At<uint64_t>(record + uint64_t(k) * 8 + 0xA0);
  const uint16_t figure = uint16_t((At<uint32_t>(block) >> 13) & 1023);
  float rate = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  if (0.0f >= speed) speed = 1.0f;
  if (0.0f >= rate) rate = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  rate /= 60.0f;
  float frames = float(int32_t(figure));
  frames += frames;
  frames /= speed;
  frames *= rate;
  frames += 0.5f;
  s.gpr[RSP] += 0x38;
  s.gpr[RAX] = uint32_t(_mm_cvttss_si32(_mm_set_ss(frames)));
}

}  // namespace

PES_REPLACE_ANSWERS(1406AF8E0, Ask, 4)
