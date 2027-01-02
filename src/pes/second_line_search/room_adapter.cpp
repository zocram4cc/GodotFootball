// 0x1405A3080 as PES calls it. Only this file of room.* reads PES.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "../types.hpp"
#include "room.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A10) X(140A48A30) X(140A489F0) X(140A48910) X(140599D90) X(140A62180) X(1405A4830) X(140A580A0) X(140A92D40) X(14043A0A0)        \
  X(140A4C9A0) X(140A6E320) X(1405969B0) X(1405976D0) X(140596560) X(140596C30) X(140A76240) X(140A401C0) X(141E532D0) X(140A4C720)        \
  X(1405A2850) X(140A4D2C0) X(1404587B0) X(1404C8EA0) X(140439FE0) X(1404F6700) X(140439EF0) X(140598350)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::shape::AddressOf;
using pes::shape::Main;
namespace search = pes::second_line_search;
enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9, RAX = 0 };

constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamOrder1Flags = 0x29C, kTeamOrder1Stride = 64, kTeamRolesNow = 0x4C00,
                   kTeamOrders = 0xA2A0, kTeamHistory = 0xA2CC, kHistoryBytes = 0x34, kTeamByteB6E0 = 0xB6E0, kTeamTasks = 0xB748,
                   kTeamB824 = 0xB824, kTeamNamed = 0xB8D4, kTeamHasNamed = 0xB8E8;
constexpr uint64_t kMainMatch = 0x270, kMainPitch = 0x2AA8, kMatchOnPitch = 0x1748, kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C,
                   kBodyPlace = 0x55C, kPitchLine14 = 0x14, kPitchEnd = 0x18, kPitchLine1C = 0x1C, kPadKind = 0x1494, kPadAimedAt = 0x1490;
constexpr int32_t kNoTask = 48;
constexpr int kNamedByNobody = 255;

class Side final : public search::Room {
 public:
  Side(PesState& s, uint64_t match_ai, int man, uint64_t spot) : s_(s), match_ai_(match_ai), man_(man), spot_(spot) {
    mine_ = Body(man) + kBodyPlace;
    match_ = At<uint64_t>(Main() + kMainMatch);
    side_ = man >= 11 && man < 22;
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_);
    analysis_ = At<uint64_t>(match_ai + kAnalysisOfMatchAi);
    forward_ = At<uint8_t>(team_ + kTeamForward);
  }

  // What PES asks before anything about the man.
  void ReadLine() { line_ = CallFromPesFrame<float>(s_, pes_fn_140599D90, match_ai_, side_); }

  search::Place Mine() override { return At<search::Place>(mine_); }
  search::Place Spot() override { return At<search::Place>(spot_); }
  int MyOrder() override { return OrderOf(uint32_t(man_) <= 21 ? man_ % 11 : 0); }
  float Forward() override { return float(int8_t(forward_)); }
  float Heading_deg() override { return At<float>(team_ + kTeamHeading); }
  float PitchEnd() override { return At<float>(Pitch() + kPitchEnd); }
  float PitchLine14() override { return At<float>(Pitch() + kPitchLine14); }
  float PitchLine1C() override { return At<float>(Pitch() + kPitchLine1C); }
  float BallZ() override { return At<float>(analysis_ + kAnalysisBall + 8); }
  bool SideAnswersKind0() override { return CallFromPesFrame<int>(s_, pes_fn_140A62180, match_ai_, side_, 0) != 0; }
  bool TeamByteB6E0() override { return At<uint8_t>(team_ + kTeamByteB6E0) != 0; }
  bool IsRunning(int man) override { return CallFromPesFrame<bool>(s_, pes_fn_1405A4830, match_ai_, man, 1, 1); }
  int PadState(int man) override { return CallFromPesFrame<int>(s_, pes_fn_140A580A0, CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), man)); }
  float Bearing_deg(const search::Place& from, const search::Place& to) override {
    if (to.z == from.z && to.x == from.x) return 0.0f;
    float turn = CallFromPesFrame<float>(s_, pes_fn_140A92D40, to.x - from.x, to.z - from.z);
    if (0.0f > turn) turn += 6.2831854820251465f;
    return turn * 57.2957763671875f;
  }
  float Difference_deg(float one, float other) override { return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, one, other); }
  bool BehindTheBall(int man, float slack) override { return CallFromPesFrame<bool>(s_, pes_fn_140A4C9A0, match_ai_, man, slack); }
  bool HasTheByteFlag(int man) override {
    const uint64_t object = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), man);
    return CallFromPesFrame<bool>(s_, pes_fn_140A6E320, int(At<int8_t>(object + 1)));
  }
  int Passer() override { return CallFromPesFrame<int>(s_, pes_fn_1405969B0, match_ai_, side_); }
  int RoleOf(int number) override {
    if (number < 0) number = uint32_t(man_) <= 21 ? man_ % 11 : 0;
    return At<int32_t>(team_ + kTeamRolesNow + (number < 11 ? 4 * number : 0));
  }
  void WayTarget(search::Place& out) override {
    const float heading = At<float>(team_ + kTeamHeading);
    float turned = heading;
    if (0.0f > heading) turned = heading + 360.0f;
    else if (!(heading < 360.0f)) turned = heading - 360.0f;
    out = {};
    if (!CallFromPesFrame<bool>(s_, pes_fn_1405976D0, match_ai_, man_, mine_, spot_, AddressOf(turned), 10.0f, AddressOf(out))) {
      out = At<search::Place>(spot_);
      CallFromPesFrame(s_, pes_fn_140596560, match_ai_, man_, AddressOf(out), -1.0f);
    }
  }
  bool TargetAcrossFromSpot(float lane) override {
    const search::Place mine = Target(man_);
    return !(lane > std::fabs(mine.z - At<float>(spot_ + 8)));
  }
  bool IsNamedAway(int man) override {
    const int named = At<uint8_t>(team_ + kTeamHasNamed) ? At<int32_t>(team_ + kTeamNamed) : kNamedByNobody;
    return (uint32_t(man) > 21 || At<uint8_t>(match_ + kMatchOnPitch + man) == 0) || man == man_ || man == named;
  }
  int OrderOf(int number) override { return At<int32_t>(team_ + kTeamOrders + (number < 11 ? 4 * number : 0)); }
  bool Order1Flag(int number) override { return At<uint8_t>(team_ + kTeamOrder1Flags + kTeamOrder1Stride * number) != 0; }
  search::Place OtherTarget(int man) override { return At<search::Place>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A76240, Body(man))); }
  bool OrderIsYounger(int number, float seconds) override {
    const uint64_t record = CallFromPesFrame<uint64_t>(s_, pes_fn_140A401C0, team_ + kTeamHistory + kHistoryBytes * number, 0);
    const uint32_t since = At<uint32_t>(record + 4), now = At<uint32_t>(record + 8);
    return now - since < uint32_t(int64_t(CallFromPesFrame<float>(s_, pes_fn_141E532D0) * seconds + 0.5f));
  }
  search::Place Of(int man) override {
    mate_ = Body(man) + kBodyPlace;
    return At<search::Place>(mate_);
  }
  bool PastTheLine(float along, float slack) override { return Past(line_, along, slack); }
  bool Past(float line, float along, float slack) override { return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, line, along, forward_, slack); }
  bool SpotFitsMateToo(int man) override { return CallFromPesFrame<bool>(s_, pes_fn_1405A2850, match_ai_, man_, spot_, man); }
  search::Place Target(int man) override {
    float out[4] = {};
    return At<search::Place>(CallFromPesFrame<uint64_t>(s_, pes_fn_140596C30, AddressOf(out), match_ai_, man));
  }
  int ReachSideValue(int) override { return CallFromPesFrame<int>(s_, pes_fn_140A4D2C0, match_ai_, mate_, forward_); }
  bool HasTask(int number) override { return At<int32_t>(team_ + kTeamTasks + 4 * number) != kNoTask; }
  bool IHaveNoTask() override { return At<int32_t>(team_ + kTeamTasks + 4 * CallFromPesFrame<int>(s_, pes_fn_1404587B0, man_)) == kNoTask; }
  bool TeamB824Is(int value) override { return At<int32_t>(team_ + kTeamB824) == value; }
  float Apart(int man) override { return CallFromPesFrame<float>(s_, pes_fn_1404C8EA0, At<uint64_t>(match_ai_ + kAnalysisOfMatchAi), man_, man); }
  float BearingOfMate_deg(int man) override { return CallFromPesFrame<float>(s_, pes_fn_140439FE0, analysis_, man_, man); }
  float Turn(float difference) override { return CallFromPesFrame<float>(s_, pes_fn_1404F6700, difference); }
  float WayBearing_deg(const search::Place& from, const search::Place& to) override {
    return CallFromPesFrame<float>(s_, pes_fn_140439EF0, AddressOf(from), AddressOf(to));
  }
  int PasserAimsAt(int passer) override {
    if (At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), passer) + kPadKind) != 3) return -1;
    return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), passer) + kPadAimedAt);
  }
  float MateGain(int man) override { return CallFromPesFrame<float>(s_, pes_fn_140598350, match_ai_, man_, man, spot_); }

 private:
  uint64_t Body(int man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }
  uint64_t Pitch() const { return At<uint64_t>(Main() + kMainPitch); }

  PesState& s_;
  const uint64_t match_ai_;
  const int man_;
  const uint64_t spot_;
  uint64_t mine_ = 0, match_ = 0, team_ = 0, analysis_ = 0, mate_ = 0;
  int side_ = 0;
  uint8_t forward_ = 0;
  float line_ = 0.0f;
};

// (match AI, man, spot, watch the passer, and on the stack: also mates whose order is new) -> true: a mate takes the spot
void AMateTakes(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX], spot = s.gpr[R8];
  const int man = int(uint32_t(s.gpr[RDX]));
  const bool watch = uint8_t(s.gpr[R9]) != 0, old_too = At<uint8_t>(s.gpr[RSP] + 0x28) != 0;
  const pes::StackRoom room(s, 0x1d8);
  Side side(s, match_ai, man, spot);
  side.ReadLine();
  const search::RoomNumbers numbers;
  s.gpr[RAX] = search::AMateTakesTheSpot(side, man, watch, old_too, numbers);
}

}  // namespace

PES_REPLACE_ANSWERS(1405A3080, AMateTakes, 1)
