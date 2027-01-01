// Between PES's match and view.hpp.
#include "../pes_replace.hpp"
#include "view.hpp"

namespace {

using pes::goal_view::View;

enum Register { RAX = 0, RCX = 1, RSP = 4 };

constexpr uint64_t kBelow = 0x28;  // one register and 0x20 bytes

View& Of(PesState& s) { return pes::At<View>(s.gpr[RCX]); }

void Make(PesState& s) {
  const uint64_t at = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  pes::goal_view::Make(s, pes::At<View>(at));
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = at;
}
void Clear(PesState& s) {
  View& view = Of(s);
  s.gpr[RSP] -= kBelow;
  pes::goal_view::Clear(s, view);
  s.gpr[RSP] += kBelow;
}
void HighFlags(PesState& s) { s.gpr[RAX] = pes::goal_view::HasHighFlags(Of(s)); }
void FirstFlag(PesState& s) { s.gpr[RAX] = pes::goal_view::HasFirstFlag(Of(s)); }
void Open(PesState& s) { s.gpr[RAX] = pes::goal_view::IsOpen(Of(s)); }

}  // namespace

PES_REPLACE_ANSWERS(140698CC0, Make, 8, {s.gpr[RCX], sizeof(View)})
PES_REPLACE(140699610, Clear, {s.gpr[RCX], sizeof(View)})
PES_REPLACE_ANSWERS(1406996C0, HighFlags, 1, )
PES_REPLACE_ANSWERS(1406996F0, FirstFlag, 1, )
PES_REPLACE_ANSWERS(1406997E0, Open, 1, )
