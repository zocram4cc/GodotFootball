// A number looked up by two answers about an object and a switch (0x1405110B0, asked by 0x140479880):
// (object, switch, value) -> number. OPEN what it names.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

void pes_fn_140A81230(PesState& s);
void pes_fn_140505430(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x88;

void LookUpTheNumber(PesState& s) {
  using namespace pes::number_by_kind;
  const Numbers n;
  const uint64_t entry = s.gpr[RSP], object = s.gpr[RCX];
  const bool second = uint8_t(s.gpr[RDX]) != 0;
  const uint32_t value = uint32_t(s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  const int32_t kind = CallFromPesFrame<int32_t>(s, pes_fn_140A81230, object, value, 1, 0);
  int32_t answer = n.apart_answer;
  if (kind != n.apart) {
    const int8_t other = CallFromPesFrame<int8_t>(s, pes_fn_140505430, object);
    const int64_t at = (int64_t(other) + int64_t(kind) * 3) * 8 + (second ? 4 : 0);
    answer = at < 0x40 ? At<int32_t>(kStretches[at / 16] + uint64_t(at % 16)) : kLastRow[(at - 0x40) / 4];
  }
  s.gpr[RSP] = entry;
  s.gpr[RAX] = uint32_t(answer);
}

}  // namespace

PES_REPLACE_ANSWERS(1405110B0, LookUpTheNumber, 4)
