// 0x14060CB50, 0x140612660 and 0x140A534A0 as PES calls them.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../team_shape.hpp"
#include "../types.hpp"
#include "may_go.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140593D10) X(140A489D0) X(140A64030) X(1405969B0) X(140A48A10) X(1405A4790) X(140A76240) X(1405A2590) X(1405A3080) X(140591B70)        \
  X(140596010) X(140593E30) X(140439EF0) X(14043A0A0) X(140A62180) X(140A62850) X(140A53DA0) X(140A4FEA0) X(141E5D4C0) X(1405C0F00)        \
  X(140A48A30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::runs::Context;
using pes::shape::AddressOf;
using pes::shape::Main;
namespace search = pes::second_line_search;
enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr uint64_t kTeamForward = 0x254, kTeamStopped = 0x89E8, kTeamStopped2 = 0x8B1C, kTeamOrders = 0xA2A0, kTeamUnknownA508 = 0xA508,
                   kTeamByteB6E0 = 0xB6E0;
constexpr uint64_t kMainMatch = 0x270, kMainPitch = 0x2AA8, kMatchOnPitch = 0x1748, kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C,
                   kBodyPlace = 0x55C, kPitchLine1C = 0x1C, kTablesOfContext = 0x10;
constexpr uint64_t kRunPickedAlone[2] = {0x28C, 0x298}, kRunPickedWithAPartner = 0x290, kRunPartner = 0x294;
constexpr int kSecondLine = 0x1D, kHolePlayer = 9, kAllowanceTable = 195;

class Ask final : public search::MayGo {
 public:
  Ask(PesState& s, uint64_t run, const Context& c, uint32_t man, uint64_t spot) : s_(s), run_(run), c_(c), man_(man), spot_(spot) {}

  bool SpotIsAllowed() override { return CallFromPesFrame<bool>(s_, pes_fn_140593D10, c_.match_ai, man_, spot_); }
  bool WasPickedAlone() override {
    match_ = At<uint64_t>(Main() + kMainMatch);
    for (uint64_t note : kRunPickedAlone)
      if (At<uint32_t>(run_ + note) == man_) return true;
    return false;
  }
  bool WasPickedWithAPartner() override { return At<uint32_t>(run_ + kRunPickedWithAPartner) == man_; }
  bool IsHisPartner(int man) override { return At<int32_t>(run_ + kRunPartner) == man; }
  bool IsHolePlayer() override {
    const uint64_t styles = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489D0, Main(), c_.side);
    return CallFromPesFrame<bool>(s_, pes_fn_140A64030, man_, kHolePlayer, styles, c_.team);
  }
  int Passer() override { return CallFromPesFrame<int>(s_, pes_fn_1405969B0, c_.match_ai, c_.side); }
  bool IsAMateOnThePitch(int number, int& man) override {
    man = c_.side * 11 + number;
    return uint32_t(man) != man_ && uint32_t(man) <= 21 && At<uint8_t>(match_ + kMatchOnPitch + man) != 0;
  }
  search::Spot MatePlace(int man) override { return PlaceAt(Body(man) + kBodyPlace); }
  bool MatesOrderIsARun(int number, int man) override {
    const uint32_t order = At<uint32_t>(c_.team + kTeamOrders + 4 * number);
    (void)man;
    return CallFromPesFrame<bool>(s_, pes_fn_1405A4790, c_.match_ai, order, 0, 1, 0);
  }
  search::Spot MatesTarget(int man) override { return PlaceAt(CallFromPesFrame<uint64_t>(s_, pes_fn_140A76240, Body(man))); }
  search::Spot Wanted() override { return PlaceAt(spot_); }
  bool RefusedWithoutTheStyle() override { return CallFromPesFrame<bool>(s_, pes_fn_1405A2590, c_.match_ai, man_, spot_); }
  bool AMateTakesTheSpot() override { return CallFromPesFrame<bool>(s_, pes_fn_1405A3080, c_.match_ai, man_, spot_, 1, 1); }
  bool PathIsOpen() override {
    float path[16] = {};
    CallFromPesFrame(s_, pes_fn_140591B70, AddressOf(path), c_.match_ai, man_, spot_, 0.0f);
    return CallFromPesFrame<bool>(s_, pes_fn_140596010, c_.match_ai, AddressOf(path), man_, spot_) &&
           CallFromPesFrame<bool>(s_, pes_fn_140593E30, c_.match_ai, AddressOf(path), man_, spot_);
  }
  search::Spot Mine() override {
    if (!mine_) {
      mine_ = Body(man_) + kBodyPlace;
      analysis_ = At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi);
    }
    return PlaceAt(mine_);
  }
  float PitchLine1C() override { return At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchLine1C); }
  float TurnFromTheBall_deg() override {
    const float to_him = CallFromPesFrame<float>(s_, pes_fn_140439EF0, analysis_ + kAnalysisBall, mine_);
    const float to_spot = CallFromPesFrame<float>(s_, pes_fn_140439EF0, mine_, spot_);
    return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, to_him, to_spot);
  }
  int SideKind1() override { return CallFromPesFrame<int>(s_, pes_fn_140A62180, c_.match_ai, c_.side, 1); }
  search::Spot Ball() override { return PlaceAt(analysis_ + kAnalysisBall); }
  bool AnOpponentIsInTheWay(const search::MayGoNumbers& numbers) override {
    const uint32_t other = CallFromPesFrame<uint32_t>(s_, pes_fn_140A62850, c_.match_ai, man_);
    return other <= 21 &&
           CallFromPesFrame<bool>(s_, pes_fn_140A53DA0, c_.match_ai, other, spot_, 0.0f, numbers.lane_half_deg, numbers.lane_m, 0.0f);
  }
  bool ConeToTheBallIsTaken(const search::MayGoNumbers& numbers) override {
    const float to_ball = CallFromPesFrame<float>(s_, pes_fn_140439EF0, mine_, analysis_ + kAnalysisBall);
    return CallFromPesFrame<bool>(s_, pes_fn_140A4FEA0, c_.match_ai, c_.side, mine_, to_ball, numbers.cone_deg, numbers.cone_m, numbers.cone_extra, 0);
  }

 private:
  uint64_t Body(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }
  static search::Spot PlaceAt(uint64_t at) { return {At<float>(at), At<float>(at + 8)}; }

  PesState& s_;
  const uint64_t run_;
  const Context& c_;
  const uint32_t man_;
  const uint64_t spot_;
  uint64_t match_ = 0, mine_ = 0, analysis_ = 0;
};

// (run, ctx, man, spot) -> may he
void MayRunThere(PesState& s) {
  const pes::StackRoom room(s, 0xb8);
  Ask ask(s, s.gpr[RCX], At<Context>(s.gpr[RDX]), uint32_t(s.gpr[R8]), s.gpr[R9]);
  const search::MayGoNumbers numbers;
  s.gpr[RAX] = search::MayRunToTheSpot(ask, numbers);
}

// (out, ctx, man): the numbers of the man's kind of second-line run, from table 195: the second set of each pair while the side attacks for real.
void Allowance(PesState& s) {
  const uint64_t out = s.gpr[RCX], ctx_at = s.gpr[RDX];
  const uint32_t man = uint32_t(s.gpr[R8]);
  const Context& c = At<Context>(ctx_at);
  const uint64_t table = CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, At<uint64_t>(ctx_at + kTablesOfContext), kAllowanceTable);
  bool second = At<int32_t>(c.team + kTeamUnknownA508) == 2 || CallFromPesFrame<bool>(s, pes_fn_1405C0F00, c.match_ai, man, kSecondLine);
  if (!second) {
    const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), c.side);
    if (At<uint8_t>(team + kTeamByteB6E0) != 0) {
      const float along =
          float(At<int8_t>(team + kTeamForward)) * At<float>(At<uint64_t>(c.match_ai + kAnalysisOfMatchAi) + kAnalysisBall);
      second = !(0.0f > along);
    }
  }
  // {float at +0, +4, +8, +0xC; bytes +0x10, +0x11; floats +0x14, +0x18; bytes +0x1C, +0x1D}
  const uint64_t shift = second ? 4 : 0;
  At<uint32_t>(out) = At<uint32_t>(table + 0x34 + shift);
  At<uint32_t>(out + 0x04) = At<uint32_t>(table + 0xCC + shift);
  At<uint32_t>(out + 0x08) = At<uint32_t>(table + 0x4C + shift);
  At<uint32_t>(out + 0x0C) = At<uint32_t>(table + 0x10 + shift);
  At<uint8_t>(out + 0x10) = At<uint8_t>(table + 0xAC + shift);
  At<uint8_t>(out + 0x11) = At<uint8_t>(table + 0x2C + shift);
  At<uint32_t>(out + 0x14) = At<uint32_t>(table + 0x8C + (second ? 0xC : 0));
  At<uint32_t>(out + 0x18) = At<uint32_t>(table + 0x24 + shift);
  At<uint8_t>(out + 0x1C) = At<uint8_t>(table + 0x5C + shift);
  const uint8_t last = At<uint8_t>(table + 0xE0 + shift);
  At<uint8_t>(out + 0x1D) = last;
  s.gpr[RAX] = last;
}

// (_, man) -> true: his order is 34, or 0 or 1 with one of the two words set against him (team +0x89E8, +0x8B1C). OPEN what they are.
void OrderOrWordSet(PesState& s) {
  const pes::StackRoom room(s, 0x28);
  const int man = int(uint32_t(s.gpr[RDX]));
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), int(man >= 11 && man < 22));
  const int number = uint32_t(man) <= 21 ? man % 11 : 0;
  const uint32_t order = At<uint32_t>(team + kTeamOrders + 4 * number);
  s.gpr[RAX] = order == 34 || (order <= 1 && (At<int32_t>(team + kTeamStopped + 4 * number) != 0 ||
                                              At<int32_t>(team + kTeamStopped2 + 4 * number) != 0));
}

}  // namespace

PES_REPLACE_ANSWERS(14060CB50, MayRunThere, 1)


PES_REPLACE_ANSWERS(140A534A0, OrderOrWordSet, 1)
