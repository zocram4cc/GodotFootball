// Between PES's match and injury_change.hpp (0x140523110). It gives orders, so it cannot be run twice.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "injury_change.hpp"

#define PES_FUNCTIONS(X) X(140A489D0) X(140521000) X(140A3AF60) X(140A3B520) X(140A73E20) X(140521930) X(14051F5F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0x28, kChangesSide = 0x08, kChangesUnknown368 = 0x368, kMatchOnThePitch = 0x1748;

class Bench {
 public:
  Bench(PesState& s, uint64_t changes)
      : s_(s), changes_(changes), match_(At<uint64_t>(Main() + kMainMatch)),
        list_(CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, Main(), At<uint32_t>(changes + kChangesSide))) {}

  bool MayChange() { return CallFromPesFrame<bool>(s_, pes_fn_140521000, changes_); }
  bool IsHurt(int nth) {
    member_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3AF60, list_, nth);
    return CallFromPesFrame<bool>(s_, pes_fn_140A3B520, member_);  // INF
  }
  int HowBadly(int) { return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A73E20, member_) + 8); }
  bool IsOnThePitch(int nth) const {
    const uint32_t man = At<uint32_t>(changes_ + kChangesSide) * kTeamSize + uint32_t(nth);
    return man <= 21 && At<uint8_t>(match_ + kMatchOnThePitch + man) != 0;
  }
  int FindsAManFor(int nth, int why) {
    return CallFromPesFrame<int32_t>(s_, pes_fn_140521930, changes_, nth, why, At<uint64_t>(changes_ + kChangesUnknown368));
  }
  void Change(int in, int out, int why) { CallFromPesFrame(s_, pes_fn_14051F5F0, changes_, in, out, why); }

 private:
  PesState& s_;
  const uint64_t changes_, match_, list_;
  uint64_t member_ = 0;
};

void ChangeForAnInjury(PesState& s) {
  const uint64_t changes = s.gpr[RCX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  Bench bench(s, changes);
  pes::injury_change::ChangeTheFirstHurt(bench, {});
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ORDERS(140523110, ChangeForAnInjury)
