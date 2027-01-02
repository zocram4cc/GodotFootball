// Between PES's match and choose.hpp. 0x142134C20 is (the asker, what it was handed) -> a man's number, 255 for nobody.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "choose.hpp"

#define PES_FUNCTIONS(X) X(142118D20) X(14043B8B0) X(140A53DA0) X(140A4DCC0) X(140A4DD60) X(141E532E0) X(140A4EE40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::box_man::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kHandedMan = 0x00, kHandedTeams = 0x08, kHandedStates = 0x28;  // what it is handed
constexpr uint64_t kStates = 2924, kAskerWaited = 0x40, kFieldHalfLength = 0x00, kFieldPenaltyMark = 0x20;
constexpr uint64_t kFrame = 0x100, kPointAt = 0x40;

class Asked : public pes::box_man::Match {
 public:
  Asked(PesState& s, uint64_t asker, uint64_t handed, int side)
      : s_(s), asker_(asker), handed_(handed), teams_(At<uint64_t>(handed + kHandedTeams)),
        analysis_(At<uint64_t>(teams_ + pes::touch::kTeamsAnalysis)), match_(pes::touch::Match()),
        field_(At<uint64_t>(pes::touch::Main() + pes::touch::kMainField)), side_(side) {
    team_ = pes::touch::TeamOf(s_, side_);
    forward_ = At<uint8_t>(team_ + pes::touch::kTeamForward);
  }

  bool IsOnThePitch(uint32_t player) override { return (uint32_t(player) <= 21 && At<uint8_t>(match_ + pes::touch::kMatchOnPitch + player) != 0); }
  int StateOf(uint32_t number) override {
    return Ask<int32_t>(pes_fn_142118D20, At<uint64_t>(handed_ + kHandedStates) + kStates, number);
  }
  float Distance(uint32_t a, uint32_t b) override { return Ask<float>(pes_fn_14043B8B0, analysis_, a, b); }
  float HalfLength() override { return At<float>(field_ + kFieldHalfLength); }
  float PenaltyMark() override { return At<float>(field_ + kFieldPenaltyMark); }
  uint8_t ForwardByte() override { return forward_; }
  uint8_t ForwardByteNow() override { return At<uint8_t>(team_ + pes::touch::kTeamForward); }
  float Heading() override { return At<float>(team_ + pes::touch::kTeamHeading); }
  bool IsInCone(uint32_t player, const Vec3& from, float bearing, float cone_deg, float reach_m) override {
    At<Vec3>(Slot(kPointAt)) = from;
    return Ask<bool>(pes_fn_140A53DA0, teams_, player, Slot(kPointAt), bearing, cone_deg, reach_m, 0.0f);
  }
  float OpponentsMeasure(int other_side, uint32_t player) override { return Ask<float>(pes_fn_140A4DCC0, teams_, other_side, player); }
  float PlaceMeasure(uint32_t player, const Vec3& place) override {
    At<Vec3>(Slot(kPointAt)) = place;
    return Ask<float>(pes_fn_140A4DD60, teams_, player, Slot(kPointAt));
  }
  int Fps() override { return Ask<int32_t>(pes_fn_141E532E0); }
  uint32_t TicksWaited() override { return At<uint32_t>(asker_ + kAskerWaited); }
  uint32_t ManByThePlace(int side, const Vec3& place, uint8_t rank) override {
    At<Vec3>(Slot(kPointAt)) = place;
    return Ask<uint32_t>(pes_fn_140A4EE40, teams_, side, Slot(kPointAt), rank);
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Slot(uint64_t at) const { return s_.gpr[RSP] + at; }

  PesState& s_;
  const uint64_t asker_, handed_, teams_, analysis_, match_, field_;
  const int side_;
  uint64_t team_ = 0;
  uint8_t forward_ = 0;
};

void Run(PesState& s) {
  const uint64_t asker = s.gpr[RCX], handed = s.gpr[RDX], entry = s.gpr[RSP];
  const uint32_t man = At<uint32_t>(At<uint64_t>(handed + kHandedMan));
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, asker, handed, man >= pes::box_man::kTeamSize && man < pes::box_man::kPlayers);
  const uint32_t chosen = pes::box_man::ChooseMan(match, man);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = chosen;
}

}  // namespace

PES_REPLACE_ANSWERS(142134C20, Run, 4)
