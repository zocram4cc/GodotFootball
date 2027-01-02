// Between PES's match and rule.hpp: (the teams, player) -> yes or no
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

void pes_fn_140A61E00(PesState& s);
void pes_fn_140A489D0(PesState& s);
void pes_fn_140A48A30(PesState& s);
void pes_fn_140A64030(PesState& s);

namespace {

using namespace pes::carrier;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x28;

class Player {
 public:
  Player(PesState& s, uint64_t teams, uint32_t number) : s_(s), teams_(teams), number_(number) {}

  uint8_t Listed(int which) { return CallFromPesFrame<uint8_t>(s_, pes_fn_140A61E00, teams_, number_, which); }
  void LookAtHisSide() {
    const uint32_t side = int32_t(number_) >= kTeamSize && int32_t(number_) < kPlayers;
    of_side_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489D0, Main(), side);
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side);
  }
  bool Has(int card) { return CallFromPesFrame<uint8_t>(s_, pes_fn_140A64030, number_, card, of_side_, team_) != 0; }

 private:
  PesState& s_;
  const uint64_t teams_;
  const uint32_t number_;
  uint64_t of_side_ = 0, team_ = 0;  // what 0x140A489D0 and 0x140A48A30 give for his side
};

void IsGoodInTheAir(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Player he(s, s.gpr[RCX], uint32_t(s.gpr[RDX]));
  s.gpr[RSP] = entry - kFrame;
  s.gpr[RAX] = pes::good_in_the_air::Is(he, {});
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140644F10, IsGoodInTheAir, 1)
