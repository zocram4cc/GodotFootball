// Between PES's match and ball_man.hpp. 0x140632BC0 is (side, the match's AI) -> a man's number, 255 for nobody.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "ball_man.hpp"

void pes_fn_140A627E0(PesState& s);

namespace {

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x28;  // PES's own room below its caller

class Asked : public pes::ball_man::Match {
 public:
  Asked(PesState& s, uint64_t teams) : s_(s), teams_(teams) {}
  uint32_t ManOnTheBall() override { return pes::CallFromPesFrame<uint32_t>(s_, pes_fn_140A627E0, teams_, 0); }
  uint32_t ManForTheBall(int side) override {
    const uint64_t team = pes::CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, pes::touch::Main(), side);
    return pes::At<uint32_t>(team + pes::touch::kTeamManForTheBall);
  }
  int Action(uint32_t player) override {
    const uint64_t doing = pes::CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, pes::touch::Main(), player);
    return pes::At<pes::touch::Doing>(doing).action;
  }

 private:
  PesState& s_;
  const uint64_t teams_;
};

void Run(PesState& s) {
  const uint64_t teams = s.gpr[RDX], entry = s.gpr[RSP];
  const uint32_t side = uint32_t(s.gpr[RCX]);
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, teams);
  const uint32_t man = pes::ball_man::ManOnOrForTheBall(match, side);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = man;
}

}  // namespace

PES_REPLACE_ANSWERS(140632BC0, Run, 4)
