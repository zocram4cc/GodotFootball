// Between PES's match and area.hpp.
#include <bit>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "area.hpp"

namespace {

enum Register { RCX = 1, RDX = 2, RSP = 4 };

// (field, part, along, across, margin) -> how far inside
void AskInside(PesState& s) {
  const pes::pitch_area::Field& field = pes::At<const pes::pitch_area::Field>(s.gpr[RCX]);
  const float margin = s.rdf(s.gpr[RSP] + 0x28);
  const float inside = pes::pitch_area::Inside(field, uint8_t(s.gpr[RDX]), s.x_f32(2), s.x_f32(3), margin);
  s.xmm[0][0] = std::bit_cast<uint32_t>(inside);
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140A72FB0, AskInside)
