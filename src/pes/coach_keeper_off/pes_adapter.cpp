// Between PES's match and keeper.hpp: the computer coach when his goalkeeper is sent off (0x140523A10).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "keeper.hpp"

#define PES_FUNCTIONS(X) X(140A489D0) X(140A48A30) X(140521000) X(140A3AF60) X(1414DAB90) X(140523210)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x38;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kOut = 0x40;    // on it: it reaches into its caller's room above
constexpr uint64_t kBenchSide = 0x08, kTeamRole = 0x4C00;
constexpr uint64_t kMatchState = 0x116C, kMatchReason = 0x1574, kMatchCard = 0x158C, kMatchFouler = 0x1590;

class Bench {
 public:
  Bench(PesState& s, uint64_t bench, uint64_t entry) : s_(s), bench_(bench), entry_(entry), side_(At<int32_t>(bench + kBenchSide)) {
    match_ = At<uint64_t>(Main() + kMainMatch);
    squad_ = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, Main(), side_);
    team_ = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side_);
  }
  bool MayAct() { return CallFromPesFrame<bool>(s_, pes_fn_140521000, bench_); }
  bool IsStoppedForAFoul() const { return At<int32_t>(match_ + kMatchState) == 2 && At<int32_t>(match_ + kMatchReason) == 5; }
  bool OfOurSideFouled() {
    const uint32_t man = At<uint32_t>(match_ + kMatchFouler);
    if (man > uint32_t(kPlayers - 1) || int32_t(man >= uint32_t(kTeamSize)) != side_) return false;
    nth_ = man % kTeamSize;
    return true;
  }
  int CardShown() const { return At<int32_t>(match_ + kMatchCard); }
  int HisValue() {
    const uint64_t card = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3AF60, squad_, nth_);
    return At<uint8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_1414DAB90, card));
  }
  int RoleOfHisPlace() const { return At<int32_t>(team_ + kTeamRole + 4 * uint64_t(nth_)); }
  void ChangeForAKeeper() { CallFromPesFrame(s_, pes_fn_140523210, bench_, entry_ - kFrame + kOut); }

 private:
  PesState& s_;
  const uint64_t bench_, entry_;
  const int32_t side_;
  uint64_t match_ = 0, squad_ = 0, team_ = 0;
  uint32_t nth_ = 0;
};

// (the bench)
void Keeper(PesState& s) {
  const uint64_t entry = s.gpr[RSP], bench = s.gpr[RCX];
  s.gpr[RSP] = entry - kFrame;
  Bench it(s, bench, entry);
  pes::coach_keeper_off::BringAKeeper(it);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ORDERS(140523A10, Keeper, {s.gpr[RCX], 0x368})
