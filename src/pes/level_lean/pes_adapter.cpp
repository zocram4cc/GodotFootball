// A number from 1 to 10 as a lean of plus or minus the caller's scale (0x14063F230). See README.md.
#include <bit>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"

void pes_fn_1408C52E0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RSP = 4 };

constexpr uint64_t kOwner = 0x10, kOwnerValues = 0x8E08, kScaleOwner = 0xF0, kScale = 0x7C;
constexpr int kWhich = 3;  // OPEN: which of the values
constexpr uint64_t kFrame = 0x28;

void LeanByValue(PesState& s) {
  const uint64_t rsp = s.gpr[RSP], self = s.gpr[RCX];
  s.gpr[RSP] = rsp - kFrame;
  const uint8_t value = CallFromPesFrame<uint8_t>(s, pes_fn_1408C52E0, At<uint64_t>(self + kOwner) + kOwnerValues, kWhich, kWhich);
  s.gpr[RSP] = rsp;
  const float scale = At<float>(At<uint64_t>(self + kScaleOwner) + kScale);
  s.xmm[0][0] = std::bit_cast<uint32_t>(pes::level_lean::Lean(float(value), scale));
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(14063F230, LeanByValue)
