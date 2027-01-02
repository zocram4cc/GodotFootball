// Between PES's match and mate.hpp: 0x140600440, (the asker, a byte, where to answer, two more handed on) -> yes or no.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "mate.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(1405FF850) X(1405FF320) X(1405FFD60)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::mate_by_kind;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x38;
constexpr uint64_t kShut = 0x79, kMan = 0x2D4, kSide = 0x08, kKind = 0x2D0, kFirstFlag = 0x329, kTeamFlags = 0x4BD4;

class Asker {
 public:
  Asker(PesState& s, uint64_t entry)
      : s_(s), self_(s.gpr[RCX]), byte_(uint8_t(s.gpr[RDX])), out_(s.gpr[R8]), one_(s.gpr[R9]), other_(At<uint64_t>(entry + 0x28)),
        man_(At<int32_t>(self_ + kMan)) {}

  bool IsShut() const { return At<uint8_t>(self_ + kShut) != 0; }
  int32_t Man() const { return man_; }  // PES holds it over the searches (esi)
  uint32_t Flag() {
    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), uint32_t(SideNumber() == 1 ? 0 : SideNumber() == 0));
    const int32_t man = Man();
    return At<uint32_t>(team + kTeamFlags + (man < kTeamSize ? 4 * int64_t(man) : 0));
  }
  int32_t Kind() const { return At<int32_t>(self_ + kKind); }
  bool FirstGoesFirst() const { return At<uint8_t>(self_ + kFirstFlag) != 0; }
  bool Search1() { return CallFromPesFrame<uint8_t>(s_, pes_fn_1405FF850, self_, byte_, one_, other_) != 0; }
  bool Search2() { return CallFromPesFrame<uint8_t>(s_, pes_fn_1405FF320, self_, byte_, one_, other_) != 0; }
  bool Search3() { return CallFromPesFrame<uint8_t>(s_, pes_fn_1405FFD60, self_, byte_, one_, other_) != 0; }
  void Answer() { At<int32_t>(out_) = int32_t(SideNumber() == 0 ? kTeamSize : 0) + Man(); }

 private:
  uint32_t SideNumber() const { return At<uint32_t>(self_ + kSide); }

  PesState& s_;
  const uint64_t self_, byte_, out_, one_, other_;
  const int32_t man_;
};

void FindByKind(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Asker he(s, entry);
  s.gpr[RSP] = entry - kFrame;
  const bool found = AskForAMan(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = found;
}

}  // namespace

PES_REPLACE_ANSWERS(140600440, FindByKind, 1, {s.gpr[R8], 4})
