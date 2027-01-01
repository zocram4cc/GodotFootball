// Between PES's match and its own picks: 0x140523210, which of them is asked and what is done with the man it names.
#include "../defence_match.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140521E40) X(140522300) X(140521BB0) X(140521930) X(14051F710) X(14051FE00) X(14051F840) X(14051F5F0) X(1405204D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using pes::At;
using pes::CallFromPesFrame;

constexpr uint64_t kFrame = 0x28;  // PES's own stack below the return address: one push and 0x20
constexpr uint64_t kSide = 0x8, kAsks = 0x368, kTeamKindOfMan = 0x89A8;
constexpr uint32_t kNobody = 255, kFive = 5;  // OPEN the second

void ByKind(PesState& s, uint64_t self, int32_t man, int32_t& picked) {
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(self + kSide));
  switch (At<int32_t>(team + kTeamKindOfMan + int64_t(man) * 4)) {
    case 0: CallFromPesFrame(s, pes_fn_14051F710, self, AddressOf(picked)); break;
    case 1: CallFromPesFrame(s, pes_fn_14051FE00, self, AddressOf(picked)); break;
    case 2: CallFromPesFrame(s, pes_fn_14051F840, self, AddressOf(picked)); break;
  }
}

void PickAndHandle(PesState& s, uint64_t self) {
  uint32_t man = CallFromPesFrame<uint32_t>(s, pes_fn_140521E40, self);
  if (man == kNobody) man = CallFromPesFrame<uint32_t>(s, pes_fn_140522300, self);
  if (man == kNobody) man = CallFromPesFrame<uint32_t>(s, pes_fn_140521BB0, self);
  int32_t picked = int32_t(man);
  if (man == kNobody) return;
  const uint32_t other = CallFromPesFrame<uint32_t>(s, pes_fn_140521930, self, man, kFive, At<uint64_t>(self + kAsks));
  if (other != kNobody) {
    ByKind(s, self, int32_t(man), picked);
    CallFromPesFrame(s, pes_fn_14051F5F0, self, other, man, kFive);
    return;
  }
  picked = CallFromPesFrame<int32_t>(s, pes_fn_1405204D0, At<uint64_t>(self + kAsks), At<uint32_t>(self + kSide));  // the side, not the man (0x140523272)
  ByKind(s, self, picked, picked);
}

void RunThreePicks(PesState& s) {
  const uint64_t self = s.gpr[1], stack = s.gpr[4];
  s.gpr[4] = stack - kFrame;
  PickAndHandle(s, self);
  s.gpr[4] = stack;
}

}  // namespace

PES_REPLACE_ORDERS(140523210, RunThreePicks)
