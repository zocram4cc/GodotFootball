// Is a man near enough the line for his gift at +0x31 (0x140591210, asked by 0x140590C90). It only answers. UNPROVEN.
#include <cmath>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "numbers.hpp"

void pes_fn_140A48A10(PesState& s);
void pes_fn_140A489F0(PesState& s);
void pes_fn_14124DAD0(PesState& s);

namespace {

using pes::At;

enum Register { RAX = 0, RDX = 2, RSP = 4 };
constexpr uint64_t kMain = 0x1436F3DC8;

bool Near(PesState& s, uint64_t who) {
  const pes::near_touch::Numbers n;
  const uint64_t pitch = At<uint64_t>(At<uint64_t>(kMain) + 0x2AA8);
  const uint64_t body = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMain), At<uint32_t>(who));
  const float room = At<float>(pitch + 8) - n.inside_m - std::fabs(At<float>(body + 0x564));
  const uint64_t player = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, At<uint64_t>(kMain), At<uint32_t>(who));
  const uint64_t gifts = pes::CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, player);
  const float gift = float(At<uint8_t>(gifts + 0x31)) * n.per_point / n.over;
  const float least = gift * n.least;
  const float reach = (gift * n.most - least) * n.share / n.whole + least;
  return reach >= room;
}

// (unused, who) -> whether he is
void NearTouch(PesState& s) {
  constexpr uint64_t kBelow = 0x38;  // one register and 0x30 bytes
  const uint64_t who = s.gpr[RDX];
  s.gpr[RSP] -= kBelow;
  const bool near = Near(s, who);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = near;
}

}  // namespace

PES_REPLACE_ANSWERS(140591210, NearTouch, 1)
