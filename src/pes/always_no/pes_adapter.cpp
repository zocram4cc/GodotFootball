// 0x1406420B0(asked, player), asked by 0x140601580: PES answers no on every path. It looks at the man's speed against 32.7 km/h and finds the other
// side's entry in the list of the men nearest him (analysis + 0x22E4C), and uses neither. Nothing it calls writes memory or draws dice, but the calls
// are made as PES makes them.
#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"

void pes_fn_140A48A10(PesState& s);
void pes_fn_141E532D0(PesState& s);
void pes_fn_140A6C6D0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x48, kPlayers = 0x1436F3DC8;

void AnswersNo(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  if (man <= 21) {
    s.gpr[RSP] = entry - kFrame;
    const uint64_t motion = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kPlayers), man);
    CallFromPesFrame<float>(s, pes_fn_141E532D0);  // for the 32.7 km/h
    constexpr float kKmhPerMetreASecond = 0.6944444f;
    float course[3] = {};
    const float slowest = kKmhPerMetreASecond / CallFromPesFrame<float>(s, pes_fn_141E532D0);
    CallFromPesFrame(s, pes_fn_140A6C6D0, motion, pes::carrier::AddressOf(course), slowest);
    s.gpr[RSP] = entry;
  }
  s.gpr[RAX] &= ~uint64_t{0xFF};
}

}  // namespace

PES_REPLACE_ANSWERS(1406420B0, AnswersNo, 1, {s.gpr[1], 0x20})
