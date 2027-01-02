// 0x1405FDA20: for each of three (OPEN what they count) the calls 0x1408C5DB0 and 0x1408C5E90 for each of three kinds, about one man.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

void pes_fn_1408C5DB0(PesState& s);
void pes_fn_1408C5E90(PesState& s);

namespace {

enum { RCX = 1, RDX = 2, R8 = 8 };

// (an object, who, a number)
void ThreeByThree(PesState& s) {
  const pes::StackRoom room(s, 0x38);
  const uint64_t object = s.gpr[RCX], who = s.gpr[RDX];
  const uint32_t number = uint32_t(s.gpr[R8]);
  constexpr uint32_t kThree = 3;
  for (uint32_t i = 0; i < kThree; ++i) {
    for (auto* ask : {pes_fn_1408C5DB0, pes_fn_1408C5E90}) {
      for (uint32_t kind = 0; kind < kThree; ++kind) pes::Call(s, ask, object, pes::At<uint32_t>(who), number, kind, i);
    }
  }
}

}  // namespace

PES_REPLACE_ORDERS(1405FDA20, ThreeByThree)
