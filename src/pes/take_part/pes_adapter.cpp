// Between PES's match and take_part.hpp (0x1405A4830).
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "take_part.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(140A489F0) X(140A580A0) X(1405A4790)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x48, kTeamWordOfTheMan = 0xA2A0;  // INF, one of 32 bits for each

class Him {
 public:
  Him(PesState& s, uint64_t ai, uint32_t man) : s_(s), ai_(ai), man_(man) {
    const uint64_t team = Call<uint64_t>(s, pes_fn_140A48A30, Main(), SideOf(man));
    word_ = At<uint32_t>(team + kTeamWordOfTheMan + 4 * (man <= 21 ? man % kTeamSize : 0));
  }
  int32_t Move() { return At<int32_t>(Call<uint64_t>(s_, pes_fn_140A48A10, Main(), man_) + kMotionAction); }
  bool JudgedByHisSidesWord(bool first, bool second) {
    const uint64_t info = Call<uint64_t>(s_, pes_fn_140A489F0, Main(), man_);
    const uint8_t state = Call<uint8_t>(s_, pes_fn_140A580A0, info);
    return Call<bool>(s_, pes_fn_1405A4790, ai_, word_, uint8_t(first), uint8_t(second), state);
  }

 private:
  PesState& s_;
  const uint64_t ai_;
  const uint32_t man_;
  uint32_t word_;
};

// (what the computer's team knows, the man, two flags for 0x1405A4790)
void MayHeTakePart(PesState& s) {
  const uint64_t ai = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const bool first = uint8_t(s.gpr[R8]) != 0, second = uint8_t(s.gpr[R9]) != 0;
  s.gpr[RSP] = entry - kFrame;
  Him he(s, ai, man);
  const bool may = pes::take_part::MayTakePart(he, first, second);
  s.gpr[RSP] = entry, s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A4830, MayHeTakePart, 1)
