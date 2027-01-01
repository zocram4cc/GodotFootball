// Between PES's match and pad.hpp: 0x140A55D40 (the pads, the side, the setting) answers a byte.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "pad.hpp"

#define PES_FUNCTIONS(X) \
  X(141F9C3B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::pad_on_side;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x38;  // PES's stack below its caller's
constexpr uint64_t kPadBytes = 0x74, kOff = 0x06, kComputers = 0x0D, kMan = 0x20, kObject = 0x68, kSettings = 0x10E8;

class Pads {
 public:
  Pads(PesState& s, uint64_t at) : s_(s), at_(at) {}

  bool IsAPersonsWithAMan(int k) const {
    const uint64_t pad = at_ + k * kPadBytes;
    return !At<uint8_t>(pad + kOff) && At<uint32_t>(pad + kMan) <= 21 && !At<uint8_t>(pad + kComputers);
  }
  int SideOfItsMan(int k) const {
    const int32_t man = At<int32_t>(at_ + k * kPadBytes + kMan);
    return man >= 11 && man < 22;
  }
  int Setting(int k) const { return At<int32_t>(at_ + kSettings + k * 4); }
  int ItsOwnSetting(int k) { return CallFromPesFrame<int32_t>(s_, pes_fn_141F9C3B0, at_ + k * kPadBytes + kObject); }

 private:
  PesState& s_;
  const uint64_t at_;
};

void PadOnSideReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Pads pads(s, s.gpr[RCX]);
  // PES compares the side as a whole register
  const uint64_t side = s.gpr[RDX];
  const int at_most = int(uint32_t(s.gpr[R8]));
  s.gpr[RSP] = entry - kFrame;
  const bool holds = side <= 1 && Holds(pads, int(side), at_most);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = holds;
}

}  // namespace

PES_REPLACE_ANSWERS(140A55D40, PadOnSideReplaced, 1)
