// Between PES's match and in_time.hpp (0x140679170).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "in_time.hpp"

void pes_fn_141E532D0(PesState& s);

namespace {

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x38, kFifth = 0x28;

// (the first kind, mine, theirs, behind, the second kind)
void IsHeInTime(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const bool first = uint8_t(s.gpr[RCX]) != 0, second = pes::At<uint8_t>(entry + kFifth) != 0;
  const int32_t mine = int32_t(s.gpr[RDX]), theirs = int32_t(s.gpr[R8]), behind = int32_t(s.gpr[R9]);
  s.gpr[RSP] = entry - kFrame;
  const auto ticks = [&](float seconds) {
    return int32_t(int64_t(pes::Call<float>(s, pes_fn_141E532D0) * seconds + 0.5f));
  };
  const bool in_time = pes::in_time::IsInTime(ticks, first, mine, theirs, behind, second, {});
  s.gpr[RSP] = entry, s.gpr[RAX] = in_time;
}

}  // namespace

PES_REPLACE_ANSWERS(140679170, IsHeInTime, 1)
