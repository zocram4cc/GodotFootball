// A man's level in metres (0x140A4EB80), from PES's memory. See README.md.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"

void pes_fn_14124DAD0(PesState& s);
void pes_fn_140A6DF70(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kPlayerHeightCm = 0x12A7, kFrameBytes = 0x38;

// (the man's data, the level's number) -> metres
void LevelOfTheBody(PesState& s) {
  const uint64_t man = s.gpr[RCX];
  const uint32_t level = At<uint32_t>(s.gpr[RDX]);
  const float height_cm = float(At<uint8_t>(man + kPlayerHeightCm));
  if (!pes::body_heights::ReachesAbove(level)) return s.set_x_f32(0, pes::body_heights::Level(level, height_cm));
  s.gpr[RSP] -= kFrameBytes;
  const float own_m = height_cm * pes::body_heights::kNumbers.metres_per_cm;
  CallFromPesFrame(s, pes_fn_14124DAD0, man);
  const float above = CallFromPesFrame<float>(s, pes_fn_140A6DF70, man, 2);
  s.gpr[RSP] += kFrameBytes;
  s.set_x_f32(0, own_m + above);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140A4EB80, LevelOfTheBody)
