// Between PES's match and allowed.hpp: 0x140A534A0 (match AI, unused here; the man) answers a byte.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "allowed.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48A30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::second_line_allowed;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's
constexpr uint64_t kSideRole = 0xA2A0, kSideFlagA = 0x89E8, kSideFlagB = 0x8B1C;

struct Man {
  uint64_t side, number;
  uint32_t Role() const { return At<uint32_t>(side + kSideRole + number * 4); }
  bool FirstFlag() const { return At<int32_t>(side + kSideFlagA + number * 4) != 0; }
  bool SecondFlag() const { return At<int32_t>(side + kSideFlagB + number * 4) != 0; }
};

void SecondLineAllowedReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const uint32_t side = int32_t(man) >= kTeamSize && int32_t(man) < kPlayers;
  s.gpr[RSP] = entry - kFrame;
  const uint64_t object = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = IsAllowed(Man{object, man <= 21 ? man % kTeamSize : 0u});
}

}  // namespace

PES_REPLACE_ANSWERS(140A534A0, SecondLineAllowedReplaced, 1)
