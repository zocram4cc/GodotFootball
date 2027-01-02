// In how many frames of the match does a motion reach one of its marks, played at a rate (0x1406B03D0).
// (motions, motion, rate, which mark; of the second kind of mark?) -> frames
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

void pes_fn_141E532D0(PesState& s);
void pes_fn_1406AFF30(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R9 = 9 };
constexpr uint64_t kFrame = 0x38;
constexpr uint64_t kDiveTable = 0x14344DCF0, kOtherTable = 0x14344DF10;  // 16 bytes a mark, its frame first
constexpr uint64_t kNoMark = 0x1436F2460, kNoSecondMark = 0x1436F24D0;

void FramesToTheMark(PesState& s) {
  const pes::motion_touch::Numbers n;
  const uint64_t entry = s.gpr[RSP], motions = s.gpr[RCX];
  const int32_t motion = int32_t(uint32_t(s.gpr[RDX]));
  float rate;
  __builtin_memcpy(&rate, &s.xmm[2][0], 4);
  uint32_t mark = uint32_t(s.gpr[R9]);
  const bool second = At<uint8_t>(entry + 0x28) != 0;

  const auto frames_a_second = [&] {
    s.gpr[RSP] = entry - kFrame;
    const float fps = CallFromPesFrame<float>(s, pes_fn_141E532D0);
    s.gpr[RSP] = entry;
    return fps;
  };
  // PES jumps into it from its own frame
  const auto at_the_rate = [&](uint32_t recorded, float fps) { return CallFromPesFrame<int>(s, pes_fn_1406AFF30, recorded, rate, fps); };
  const auto no_mark_of_that_number = [] { return uint32_t(uint8_t(At<uint32_t>(kNoMark) >> 13)); };

  int32_t answer;
  if (motion == n.dives) {
    if (mark >= n.dive_marks) mark = no_mark_of_that_number();
    float fps = frames_a_second();
    const int32_t recorded = At<int32_t>(kDiveTable + uint64_t(mark) * 16);
    const float played = 0.f >= rate ? 1.f : rate;  // a number that is not one is kept, as in PES, and below
    if (0.f >= fps) fps = frames_a_second();
    const float a_frame = fps / n.recorded_rate;
    float frames = float(recorded);
    frames = (frames + frames) / played * a_frame + 0.5f;
    answer = int32_t(frames);
  } else if (motion == n.other_built_in) {
    if (mark >= n.other_marks) mark = no_mark_of_that_number();
    const float fps = frames_a_second();
    answer = at_the_rate(At<uint32_t>(kOtherTable + uint64_t(mark) * 16), fps);
  } else {
    const uint64_t record = uint32_t(motion) < n.own_records ? At<uint64_t>(motions) + uint64_t(uint32_t(motion)) * n.record_bytes
                                                              : At<uint64_t>(motions + 8);
    uint64_t at = 0;
    if (mark < At<uint8_t>(record + (second ? 2 : 1))) at = At<uint64_t>(record + (second ? 0x48 : 0x20) + uint64_t(mark) * 8);
    if (at == 0) at = second ? kNoSecondMark : kNoMark;
    const uint32_t word = At<uint32_t>(at);
    const uint8_t recorded = second ? uint8_t(((word >> 11) & 15) + 1) : uint8_t(word >> 13);
    const float fps = frames_a_second();
    answer = at_the_rate(recorded, fps);
  }
  s.gpr[RAX] = uint32_t(answer);
}

}  // namespace

PES_REPLACE_ANSWERS(1406B03D0, FramesToTheMark, 4)
