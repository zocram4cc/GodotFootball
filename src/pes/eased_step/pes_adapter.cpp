// Between PES's match and rules.hpp: 0x1405EFBD0, asked by 0x1405FBCB0.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"

void pes_fn_1405F80C0(PesState& s);

namespace {

using pes::At;
using namespace pes::eased_step;

enum { RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kOff = 0x10C, kSettings = 0x28, kSettingsMode = 0x116C, kSettingsForced = 0x11D4, kFigures = 0xF0, kTurns = 0x30, kFull = 0x26C;
constexpr uint64_t kSum = 0x7B10, kCurrent = 0x7B14, kTarget = 0x7B28, kMeasure = 0x7C50;  // of the record

void Ease(PesState& s, uint64_t object, uint64_t record) {
  if (At<uint8_t>(object + kOff)) return;
  const uint64_t settings = At<uint64_t>(object + kSettings);
  if (At<uint32_t>(settings + kSettingsMode) != 1 && !At<uint32_t>(settings + kSettingsForced)) return;
  const float target = At<float>(record + kTarget);
  const float measure = pes::CallFromPesFrame<float>(s, pes_fn_1405F80C0, object, record);
  At<float>(record + kMeasure) = measure;
  const uint64_t figures = At<uint64_t>(object + kFigures);
  const float current = At<float>(record + kCurrent);
  const float step = Step(target, current, At<float>(figures + kTurns), Share(measure, At<float>(figures + kFull)));
  const float sum = At<float>(record + kSum) + step;
  At<float>(record + kSum) = sum;
  At<float>(record + kCurrent) = step + current;
}

void Run(PesState& s) {
  constexpr uint64_t kBelow = 0x38;  // one register and 0x30 bytes
  const uint64_t object = s.gpr[RCX], record = s.gpr[RDX];
  s.gpr[RSP] -= kBelow;
  Ease(s, object, record);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(1405EFBD0, Run, {s.gpr[RDX] + kSum, 8}, {s.gpr[RDX] + kMeasure, 4})
