// 0x14062AC40 as PES calls it: (pointer to the man, match AI). Only this file reads PES.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "their.hpp"

#define PES_FUNCTIONS(X) X(140A627E0) X(140A48A30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::shape::Main;
namespace theirs = pes::their_man;
enum { RAX = 0, RCX = 1, RDX = 2 };

constexpr uint64_t kTeamNamedMan = 0x78;

class Ask final : public theirs::Asks {
 public:
  Ask(PesState& s, uint64_t match_ai) : s_(s), match_ai_(match_ai) {}
  int ManOnTheBall() override { return CallFromPesFrame<int>(s_, pes_fn_140A627E0, match_ai_, 0); }
  int NamedManOfTeam(int side) override { return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side) + kTeamNamedMan); }

 private:
  PesState& s_;
  const uint64_t match_ai_;
};

void TheirManFor(PesState& s) {
  const pes::StackRoom room(s, 0x28);
  const int man = At<int32_t>(s.gpr[RCX]);
  Ask ask(s, s.gpr[RDX]);
  const theirs::Numbers numbers;
  s.gpr[RAX] = uint32_t(theirs::TheirMan(ask, man, numbers));
}

}  // namespace

PES_REPLACE_ANSWERS(14062AC40, TheirManFor, 4)
