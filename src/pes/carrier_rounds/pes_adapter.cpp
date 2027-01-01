// His thoughts in PES's memory. Each function stands for the translated one of the same address.
#include <cstddef>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "rounds.hpp"

#define PES_FUNCTIONS(X)                                                                                                     \
  X(142117350) X(14211EF40) X(1421105B0) X(142111610) X(142119D00) X(1408AEF50) X(14211EEC0) X(140A73E90) X(142110AC0)      \
  X(14211F010) X(14211F050) X(142119DF0) X(140A48910) X(14043A020) X(141052E30) X(14069A3E0) X(140A6E300)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes;
using namespace pes::carrier_rounds;

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kDueFlags = 0x14, kOrder = 0x3E20, kNotRun = 0x4160, kNoResult = 0x1435425D8;
constexpr uint64_t kResultKind = 0x1C, kStepOne = 8, kRoundFrame = 3 * 8 + 112, kRoundResult = 0x20;

struct Result {
  uint8_t bytes[0x1C];
};

class Round {
 public:
  Round(PesState& s, uint64_t self, uint64_t thought, uint64_t sp) : s_(s), self_(self), thought_(thought), result_(sp + kRoundResult) {}
  bool Due(int bit) { return CallFromPesFrame<bool>(s_, pes_fn_142117350, self_ + kDueFlags, bit); }
  void MarkAllNotRun() {
    for (int k = 0; k < 25; ++k) At<uint8_t>(self_ + kNotRun + k) = 1;
  }
  int KindAt(int place) { return CallFromPesFrame<int>(s_, pes_fn_14211EF40, self_ + kOrder, place); }
  bool Take(int kind) {
    it_ = CallFromPesFrame<uint64_t>(s_, pes_fn_1421105B0, self_, int64_t(kind));
    return it_ != 0;
  }
  void Prepare(int kind) { CallFromPesFrame(s_, pes_fn_142111610, self_, thought_, int64_t(kind), it_); }
  void MarkRun(int kind) { At<uint8_t>(self_ + kNotRun + int64_t(kind)) = 0; }
  void ThinkItThrough(int kind) {
    CallFromPesFrame(s_, pes_fn_142119D00, result_);
    if (CallFromPesFrame<uint32_t>(s_, pes_fn_1408AEF50, it_) == 0) {
      CallFromPesFrame(s_, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(it_) + kStepOne)).fn, it_);
      return;
    }
    CallFromPesFrame(s_, pes_fn_14211EEC0, it_, thought_);
    if (At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A73E90, it_) + kResultKind) == -1) return;
    if (!CallFromPesFrame<bool>(s_, pes_fn_142110AC0, self_, int64_t(kind), it_)) return;
    const auto found = CallFromPesFrame<uint64_t>(s_, pes_fn_140A73E90, it_);
    At<Result>(result_) = At<Result>(found);
    CallFromPesFrame(s_, pes_fn_14211F010, it_);
  }
  void KeepTheResult(int kind) { CallFromPesFrame(s_, pes_fn_14211F050, self_ + kOrder, int64_t(kind), result_); }
  bool NotRun(int kind) const { return At<uint8_t>(self_ + kNotRun + kind) != 0; }
  void KeepNothing(int kind) { CallFromPesFrame(s_, pes_fn_14211F050, self_ + kOrder, kind, kNoResult); }

 private:
  PesState& s_;
  uint64_t self_, thought_, result_, it_ = 0;
};

// (PES's object of the thoughts, what he knows)
void ThinkTheRound(PesState& s) {
  const uint64_t self = s.gpr[RCX], thought = s.gpr[RDX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kRoundFrame;
  Round he(s, self, thought, entry - kRoundFrame);
  GoThroughHisThoughts(he, Numbers{});
  s.gpr[RSP] = entry;
}

constexpr uint64_t kHurryFrame = 8 + 32;
constexpr uint64_t kPlanAim = 0xC0, kPlanTurn = 0xD0, kPlanTurnFromFacing = 0xD4, kPlanHurry = 0xD8;
constexpr uint64_t kHimselfDirection = 0x10, kHimselfAbility = 0x24, kSensesFlag = 0x6C, kViewHurry = 0x31C1, kViewWho = 0x2124;

class Hurrier {
 public:
  Hurrier(PesState& s, uint64_t entry)
      : s_(s), plans_(s.gpr[RCX]), himself_(s.gpr[R8]), senses_(s.gpr[R9]), view_(At<uint64_t>(entry + 0x28)),
        attack_(At<uint64_t>(entry + 0x30)), carry_(At<uint64_t>(entry + 0x40)) {}
  void Begin() { info_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, carrier::Main(), At<uint32_t>(himself_)); }
  void ClearTurns() { At<uint64_t>(plans_ + kPlanTurn) = 0; }
  bool CarryHasADirection() { return CallFromPesFrame<bool>(s_, pes_fn_142119DF0, carry_); }
  int CarryKind() const { return At<int32_t>(carry_); }
  void SetTurns() {
    At<float>(plans_ + kPlanTurn) = CallFromPesFrame<float>(s_, pes_fn_14043A020, At<float>(carry_ + 0xC), plans_ + kPlanAim);
    At<float>(plans_ + kPlanTurnFromFacing) =
        CallFromPesFrame<float>(s_, pes_fn_14043A020, At<float>(carry_ + 0xC), himself_ + kHimselfDirection);
  }
  float Turn() const { return At<float>(plans_ + kPlanTurn); }
  uint8_t ViewSaysHurry() const { return At<uint8_t>(view_ + kViewHurry); }
  void SetHurry(uint8_t yes) { At<uint8_t>(plans_ + kPlanHurry) = yes; }
  int Level() { return CallFromPesFrame<int>(s_, pes_fn_141052E30, attack_); }
  uint32_t ViewValue(uint64_t at) {
    return At<uint32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_14069A3E0, view_ + kViewWho, 255) + at);
  }
  bool SenseFlag() const { return At<uint8_t>(senses_ + kSensesFlag) != 0; }
  bool InfoSaysStrict() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E300, int(At<int8_t>(info_ + 1))); }
  float HisAbility() const { return At<float>(himself_ + kHimselfAbility); }

 private:
  PesState& s_;
  uint64_t plans_, himself_, senses_, view_, attack_, carry_, info_ = 0;
};

// (his plans, the teams, himself, his senses, his view, the attack, the team's plan, what he would carry)
void SetWhetherHeMayWait(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Hurrier he(s, entry);
  s.gpr[RSP] = entry - kHurryFrame;
  he.Begin();
  MayHeNotWait(he, Numbers{});
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(142110370, ThinkTheRound, {s.gpr[RCX] + kNotRun, 25})
PES_REPLACE(14211D9C0, SetWhetherHeMayWait, {s.gpr[RCX] + kPlanTurn, 9})
