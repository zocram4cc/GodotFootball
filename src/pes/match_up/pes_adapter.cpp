// Between PES's match and match_up.hpp: 0x1406295A0, asked by 0x14092A340 for a man whose action is MATCH_UP; its answer is what he does.
#include "../keeper_memory.hpp"
#include "../pes_replace.hpp"
#include "match_up.hpp"

namespace {

enum { RAX = 0, RCX = 1 };

// (what he knows, ...). Read before anything of PES's is asked: a call changes the registers.
void Answer(PesState& s) {
  const auto& he = pes::At<const pes::keeper::Thinks>(s.gpr[RCX]);
  s.gpr[RAX] = uint32_t(pes::match_up::FacingTheCarrier(s, he.teams, he.player).Answer());
}

}  // namespace

PES_REPLACE_ANSWERS(1406295A0, Answer, 4)
