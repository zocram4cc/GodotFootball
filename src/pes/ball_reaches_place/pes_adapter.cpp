// 0x140582CB0 (frame out, outside out, place, {?, man}, record) -> al, asked by 0x14058BD90 (the goalkeeper). While the man is at a strike: the
// first foreseen frame at which the ball passes the place at record + 0x1988 (yes, and that frame). Otherwise no, and whether `place` is outside
// their penalty area.
#include <cmath>
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48910) X(140508280) X(140A6CF70)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::ball_reaches_place;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMain = 0x1436F3DC8, kPlaceInRecord = 0x1988;

bool Asked(PesState& s, uint64_t frame_out, uint64_t outside, uint64_t place, uint64_t who, uint64_t record) {
  const Numbers& n = kNumbers;
  At<uint8_t>(outside) = 0;
  const uint64_t motion = Call<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMain), At<int32_t>(who + 4));
  const int32_t kind = At<int32_t>(motion + 0x5D0);
  const uint64_t body = Call<uint64_t>(s, pes_fn_140A48910, At<uint64_t>(kMain), At<int32_t>(who + 4));
  const uint64_t ball = At<uint64_t>(At<uint64_t>(kMain) + 0x40);
  if ((kind == n.striking_motion || At<uint8_t>(body + 1) == n.striking_action) && At<uint16_t>(body + 0x1C) > At<uint16_t>(body + 0x1A) &&
      Call<uint8_t>(s, pes_fn_140508280) != 0) {
    uint8_t count = 0;
    int frame = 0;
    do {
      const uint64_t spot = Call<uint64_t>(s, pes_fn_140A6CF70, ball, frame);
      const float x = At<float>(record + kPlaceInRecord) - At<float>(spot), z = At<float>(record + kPlaceInRecord + 8) - At<float>(spot + 8);
      if (n.at_the_place > z * z + x * x) {
        At<uint8_t>(outside) = 1;
        At<int32_t>(frame_out) = int8_t(count);
        return true;
      }
      frame = int8_t(++count);
    } while (frame < int(Call<uint8_t>(s, pes_fn_140508280)));
  }
  const float x = std::abs(At<float>(place));
  const uint64_t field = At<uint64_t>(At<uint64_t>(kMain) + 0x2AA8);
  if (At<float>(field + 0x18) > x || !(std::abs(At<float>(place + 8)) <= At<float>(field + 0x1C))) At<uint8_t>(outside) = 1;
  return false;
}

void StrikeReaches(PesState& s) {
  constexpr uint64_t kBelow = 0x48;  // three registers and 0x30 bytes
  const uint64_t frame = s.gpr[RCX], outside = s.gpr[RDX], place = s.gpr[R8], who = s.gpr[R9], record = s.rd(s.gpr[RSP] + 0x28, 8);
  s.gpr[RSP] -= kBelow;
  const bool answer = Asked(s, frame, outside, place, who, record);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(140582CB0, StrikeReaches, 1, {s.gpr[RCX], 4}, {s.gpr[RDX], 1})
