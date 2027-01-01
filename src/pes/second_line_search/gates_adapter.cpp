// 0x140611CE0 and 0x14060C720 as PES calls them. Only this file of gates.* reads PES.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../team_shape.hpp"
#include "../types.hpp"
#include "gates.hpp"

#define PES_FUNCTIONS(X) \
  X(140A3E190) X(140A62EA0) X(140A48A10) X(140A48A30) X(140A489F0) X(140A6CBD0) X(140A4F210) X(140A92D40) X(140481B00) X(140A4C720)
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
enum { RAX = 0, RCX = 1 };

constexpr uint64_t kTeamNamedMan = 0x78, kTeamForward = 0x254, kTeamRolesNow = 0x4C00, kTeamLine = 0x875C, kTeamHolds = 0x87D0,
                   kTeamOrders = 0xA2A0;
constexpr uint64_t kMainMatch = 0x270, kMainPitch = 0x2AA8, kMatchFrame = 0x1198, kMatchOnPitch = 0x1748, kEventsOfMatchAi = 0xE0,
                   kAnalysisOfMatchAi = 0x18, kAnalysisTheirLine = 0x40, kAnalysisLineBytes = 0x14, kBodyPlace = 0x55C, kBodyAction = 0x5D0,
                   kPadPlace = 0x12B0, kPitchLine14 = 0x14, kPitchLine1C = 0x1C, kEventMan = 0x04, kEventFrame = 0x10, kEventTarget = 0x50;
constexpr int32_t kEventKind = 3;

int OtherSide(int side) { return uint32_t(side) <= 1 ? side == 0 : 0; }

class SetUp final : public search::SetUpGate {
 public:
  SetUp(PesState& s, const Context& c) : s_(s), c_(c) {}

  bool OurManHasPlayedTheEvent() override {
    event_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(c_.match_ai + kEventsOfMatchAi), 0);
    if (At<int32_t>(event_) != kEventKind) return false;
    const uint32_t man = CallFromPesFrame<uint32_t>(s_, pes_fn_140A62EA0, c_.match_ai, At<uint64_t>(event_ + kEventMan));
    return man <= 21 && int(man >= 11) == c_.side;
  }
  int FramesSinceTheEvent() override {
    return int32_t(At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchFrame) - At<uint32_t>(event_ + kEventFrame));
  }
  bool ThereIsANamedMan() override {
    named_ = At<uint32_t>(c_.team + kTeamNamedMan);
    return named_ <= 21;
  }
  int NamedMansAction() override { return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), named_) + kBodyAction); }
  search::Spot PlayedTo() override {
    CallFromPesFrame(s_, pes_fn_140A6CBD0, event_ + kEventTarget, AddressOf(to_));
    return {to_.x, to_.z};
  }
  search::Spot NamedMansPadPlace() override {
    if (!pad_) pad_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), named_);
    return {At<float>(pad_ + kPadPlace), At<float>(pad_ + kPadPlace + 8)};
  }
  float AngleOffHeading_deg(const search::Spot& from, const search::Spot& to) override {
    forward_ = At<uint8_t>(c_.team + kTeamForward);
    float heading[4] = {};
    CallFromPesFrame(s_, pes_fn_140A4F210, AddressOf(heading), forward_);
    float bearing = 0.0f;
    if (to.z != from.z || to.x != from.x) {
      bearing = CallFromPesFrame<float>(s_, pes_fn_140A92D40, to.x - from.x, to.z - from.z);
      if (0.0f > bearing) bearing += 6.2831854820251465f;
      bearing *= 57.2957763671875f;
    }
    return CallFromPesFrame<float>(s_, pes_fn_140481B00, AddressOf(heading), bearing);
  }
  bool PastTheirLine(float along, float slack) override {
    const uint64_t analysis = At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi);
    const float line = At<float>(analysis + kAnalysisTheirLine + kAnalysisLineBytes * OtherSide(c_.side));
    return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, line, along, forward_, slack);
  }

 private:
  PesState& s_;
  const Context& c_;
  uint64_t event_ = 0, pad_ = 0;
  uint32_t named_ = 0;
  uint8_t forward_ = 0;
  pes::Vec3 to_{};
};

class Theirs final : public search::TheirSide {
 public:
  Theirs(PesState& s, const Context& c) : s_(s), other_(OtherSide(c.side)) {
    const uint64_t analysis = At<uint64_t>(c.match_ai + kAnalysisOfMatchAi);
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), other_);
    forward_ = At<uint8_t>(team_ + kTeamForward);
    line_ = At<float>(analysis + kAnalysisTheirLine + kAnalysisLineBytes * other_);
    match_ = At<uint64_t>(Main() + kMainMatch);
  }
  bool IsOutfieldOnThePitch(int number) override {
    const uint32_t man = Man(number);
    return man <= 21 && At<uint8_t>(match_ + kMatchOnPitch + man) != 0 && At<int32_t>(team_ + kTeamRolesNow + 4 * number) != 0;
  }
  search::Spot Place(int number) override {
    const uint64_t body = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), Man(number));
    return {At<float>(body + kBodyPlace), At<float>(body + kBodyPlace + 8)};
  }
  float TheirLine() override { return line_; }
  float TeamLine() override { return At<float>(team_ + kTeamLine); }
  float PitchLine14() override { return At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchLine14); }
  float PitchLine1C() override { return At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchLine1C); }
  bool Past(float line, float along, float slack) override { return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, line, along, forward_, slack); }
  bool HasNoHold(int number) override { return At<int32_t>(team_ + kTeamHolds + 8 * number) == 0; }
  int Order(int number) override { return At<int32_t>(team_ + kTeamOrders + 4 * number); }

 private:
  uint32_t Man(int number) const { return uint32_t(other_ * 11 + number); }
  PesState& s_;
  const int other_;
  uint64_t team_ = 0, match_ = 0;
  uint8_t forward_ = 0;
  float line_ = 0.0f;
};

void RunIsSetUp(PesState& s) {
  const pes::StackRoom room(s, 0x48);
  SetUp gate(s, At<Context>(s.gpr[RCX]));
  const search::GateNumbers numbers;
  s.gpr[RAX] = search::IsRunSetUp(gate, numbers);
}

void TheirLineNotHeld(PesState& s) {
  const pes::StackRoom room(s, 0xc8);
  Theirs side(s, At<Context>(s.gpr[RCX]));
  const search::GateNumbers numbers;
  s.gpr[RAX] = search::TheirLineIsNotHeld(side, numbers);
}

}  // namespace

PES_REPLACE_ANSWERS(140611CE0, RunIsSetUp, 1)
PES_REPLACE_ANSWERS(14060C720, TheirLineNotHeld, 1)
