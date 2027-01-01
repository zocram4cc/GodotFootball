// Between PES's match and the rules of this folder.
#include <bit>
#include <cmath>

#include "../marking/marking.hpp"
#include "../pes_replace.hpp"
#include "among_set_men.hpp"
#include "at_restart.hpp"
#include "by_the_spot.hpp"
#include "goal_side.hpp"
#include "inside_ball.hpp"
#include "left_alone.hpp"
#include "left_out.hpp"
#include "may_mark_there.hpp"
#include "may_pair.hpp"
#include "may_leave.hpp"
#include "may_swap.hpp"
#include "other_marker.hpp"
#include "set_role.hpp"
#include "wide_outlet.hpp"

#define PES_FUNCTIONS(X) \
  X(14062C400) X(140A48A30) X(140A48A10) X(141E5D4C0) X(140510C10) X(140A40000) X(140533BC0) X(140528380) X(140529CF0) X(14052C440) X(14052A080) X(1405276C0) \
  X(14052EAB0) X(140A63950) X(140A48910) X(140529D30) X(140456EA0) X(141E532D0) X(141E532E0) X(14052A820) X(140A900E0) \
  X(140A627E0) X(140A62140) X(140A57800) X(140A57720) X(14052BDA0) X(14052A700) X(140481B00) X(140A71500) X(140A74EC0) X(140A6CF70) X(1415A1780) \
  X(140A6C6D0) X(14052C4E0) X(140507740) X(140A3C9B0) X(140A62180) X(1404567E0) X(140A79640) X(14052A350) X(14052F370) \
  X(140529E50) X(14062ACF0) X(140529430) X(14124DAD0) X(140A55D40) X(140479470) X(1405293E0) X(140A63880) X(140A533A0) X(140A3E190) X(140A72E70) X(140A41CC0) X(140A92D40) X(140439E50) X(140A40FD0) X(140A53F90) X(1405296B0) X(140A3E150) X(140A62EA0) X(140A6CC20) X(140A62850) \
  X(140A489F0) X(140A489D0) X(1408C50A0) X(14052E310) X(14052DD90) X(140A4C720) X(14052C2A0) X(140622490) X(140A4F210) X(140439F90) X(14043A0A0) X(140527140)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::marking_needs;
using pes::At;
using pes::carrier::AddressOf;
using pes::marking::Marking;
using pes::marking::Side;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFifth = 0x28, kSixth = 0x30;  // above the return address and the four home slots
constexpr uint64_t kData = 0x1436F3DC8, kDataMatch = 0x270, kMatchOnPitch = 0x1748;
constexpr uint64_t kTeamsAnalysis = 0x18, kAnalysisNearest = 0x22E4C, kNearestOfAMan = 200;
constexpr uint64_t kTeamForward = 0x254, kTeamShape = 0xC48, kTeamActions = 0xA2A0;
constexpr uint64_t kShapeLines = 0x7B88, kShapeExcluded = 0x7CC4;  // eight bytes a man, his line first; a bit a place
constexpr uint64_t kPlayerX = 0x55C, kPlayerZ = 0x564;
constexpr uint32_t kSettingsAsked = 0xBC;
constexpr uint64_t kSettingsAhead = 0xD4;  // metres, whole
constexpr int kMarkKind = 0x36;

// 0x140527140's questions, answered from PES. The members are read where PES reads them.
struct OtherMarkerInPes : Questions {
  PesState& s;
  Marking& marking;
  const Side& side;
  const uint32_t man, his;
  const uint32_t zone_byte;
  uint64_t analysis = 0, data = 0, match = 0, shape = 0, settings = 0, his_player = 0, man_player = 0;
  int8_t forward = 0;

  OtherMarkerInPes(PesState& state, Marking& m, const Side& sd, uint32_t man_, uint32_t his_, uint32_t zone)
      : s(state), marking(m), side(sd), man(man_), his(his_), zone_byte(zone) {}

  uint64_t Data() { return s.rd(kData, 8); }
  uint64_t Team() { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), side.side); }
  uint64_t Player(uint32_t number) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), number); }

  bool HeIsWideOutlet() override { return pes::CallFromPesFrame<bool>(s, pes_fn_14062C400, side.teams, his); }
  float SquaredFromManToHim() override {
    analysis = At<uint64_t>(side.teams + kTeamsAnalysis);
    data = Data();
    forward = At<int8_t>(Team() + kTeamForward);
    shape = Team() + kTeamShape;
    settings = pes::CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, side.constants, kSettingsAsked);
    match = At<uint64_t>(data + kDataMatch);
    his_player = Player(his);
    man_player = Player(man);
    const float z = At<float>(his_player + kPlayerZ) - At<float>(man_player + kPlayerZ);
    const float x = At<float>(his_player + kPlayerX) - At<float>(man_player + kPlayerX);
    return z * z + x * x;
  }
  bool ExcludedAreRead() override { return pes::CallFromPesFrame<bool>(s, pes_fn_140510C10, side.teams); }
  Near Nearest(int rank) override {
    uint64_t table = analysis + kAnalysisNearest + (his < 22 ? kNearestOfAMan * his : 0);
    if (side.side < 2) table += uint64_t(side.side * 11 + rank) * sizeof(Near);
    return At<const Near>(table);
  }
  bool OnThePitch(uint32_t other) override { return At<uint8_t>(match + kMatchOnPitch + other) != 0; }
  int32_t TaskOf(uint32_t place) override { return At<int32_t>(Team() + kTeamActions + 4 * place); }
  bool TaskLetsHimMark(int32_t task, uint32_t other) override {
    const uint64_t team = Team();
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A40000, task, kMarkKind, other, team);
  }
  bool MayBeGiven(uint32_t place) override { return marking.available[place] != 0; }
  bool Excluded(uint32_t place) override { return (At<int32_t>(shape + kShapeExcluded) >> place) & 1; }
  bool ZoneAllows(uint32_t other) override {
    alignas(16) float zone[4] = {};
    pes::CallFromPesFrame(s, pes_fn_140533BC0, AddressOf(zone), AddressOf(side), other, his);
    return pes::CallFromPesFrame<bool>(s, pes_fn_140528380, AddressOf(marking), AddressOf(side), his, other, zone_byte, AddressOf(zone));
  }
  uint8_t Verdict(uint32_t man_place, uint32_t his_place, uint32_t other_place) override {
    return pes::CallFromPesFrame<uint8_t>(s, pes_fn_140529CF0, AddressOf(marking), man_place, his_place, other_place);
  }
  void Judge(uint32_t man_place, uint32_t his_place, uint32_t other_place, bool may) override {
    if (man_place < 11 && his_place < 11 && other_place < 11)
      At<uint8_t>(AddressOf(marking) + kVerdicts + (man_place * 11 + his_place) * 11 + other_place) = may;
  }
  bool OfTheBackLine(uint32_t place) override { return At<int32_t>(shape + kShapeLines + 8 * place) == 0; }
  bool ManIsDownAtTheBackLine() override {
    const uint64_t player = Player(man);
    if (marking.back_men < Numbers{}.back_line_men) return false;
    const float way = float(forward);
    const float his_allowance = float(At<int32_t>(settings + kSettingsAhead));
    return way * marking.back_line_x + his_allowance > way * At<float>(player + kPlayerX);
  }
  bool HeIsAThreat() override { return pes::CallFromPesFrame<bool>(s, pes_fn_14052C440, AddressOf(side), his); }
  bool MayTakeFrom(uint32_t other) override {
    return pes::CallFromPesFrame<bool>(s, pes_fn_14052A080, AddressOf(marking), AddressOf(side), man, his, other);
  }
  bool Swap(uint32_t other) override { return pes::CallFromPesFrame<bool>(s, pes_fn_1405276C0, AddressOf(side), man, his, other); }

  static constexpr uint64_t kVerdicts = 0x14B;  // of the marking: a byte for each (man, him, other) by place
};

// (record, side, man, him, whether the zone is asked, what 0x140528380 is told) -> the other man, or 255
void OtherMarkerOf(PesState& s) {
  constexpr uint64_t kBelow = 0xC8;  // five registers and 0xA0 bytes
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint32_t man = uint32_t(s.gpr[R8]), his = uint32_t(s.gpr[R9]);
  const bool ask_zone = uint8_t(s.rd(s.gpr[RSP] + kFifth, 1)) != 0;
  const uint32_t zone_byte = uint8_t(s.rd(s.gpr[RSP] + kSixth, 1));
  s.gpr[RSP] -= kBelow;
  OtherMarkerInPes questions(s, marking, side, man, his, zone_byte);
  const uint32_t other = OtherMarker(questions, Numbers{}, man, his, ask_zone);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = other;
}

// of the data, the field; of the match, the team and the analysis, what 0x140526890 reads
constexpr uint64_t kDataField = 0x2AA8, kFieldBoxLine = 0x18, kFieldBoxHalfWidth = 0x1C;
constexpr uint64_t kMatchPlay = 0x116C, kMatchFramesWithTheBall = 0x11A0, kMatchRestart = 0x1554;
constexpr uint64_t kTeamStaysUp = 0x4B3C, kTeamPlaceKinds = 0x4C00, kTeamExcluded = 0x890C, kTeamWider = 0xA53C, kTeamBusyWords = 0xB88C;
constexpr uint64_t kTeamLevel = 0xB8A4, kTeamHeldBack = 0xB8C4;
constexpr uint64_t kSideLineOfCurrent = 0x3C, kSideLineOfNew = 0x44, kSideStride = 20, kBallAcross = 0x24834;
constexpr uint64_t kMarkingHeld = 0x1D34, kMarkingCount = 0x1F16;
constexpr uint64_t kPlayerRunX = 0x574, kPlayerRunZ = 0x57C;

// 0x140526890's questions, answered from PES.
struct LeaveInPes : LeaveQuestions {
  PesState& s;
  Marking& marking;
  const Side& side;
  const uint32_t cur, man, his, man_place;
  const uint64_t waiting_at;
  uint64_t team = 0, match = 0, analysis = 0;
  int8_t forward = 0;

  LeaveInPes(PesState& state, Marking& m, const Side& sd, uint32_t cur_, uint32_t man_, uint32_t his_, uint64_t waiting)
      : s(state), marking(m), side(sd), cur(cur_), man(man_), his(his_), man_place(man_ < 22 ? man_ % 11 : 0), waiting_at(waiting) {
    forward = At<int8_t>(Team() + kTeamForward);
    team = Team();
    match = At<uint64_t>(Data() + kDataMatch);
    analysis = At<uint64_t>(side.teams + kTeamsAnalysis);
  }

  uint64_t Data() { return s.rd(kData, 8); }
  uint64_t Team() { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), side.side); }
  uint64_t Player(uint32_t number) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), number); }
  static float Float(uint64_t at) { return At<float>(at); }

  bool MayGo() override {
    return pes::CallFromPesFrame<bool>(s, pes_fn_14052EAB0, AddressOf(marking), AddressOf(side), man, cur, his,
                                       uint32_t(uint16_t(marking.cooldown[man_place])), AddressOf(marking) + kMarkingCount + man_place);
  }
  bool TeamGoesWider() override { return At<uint8_t>(Team() + kTeamWider) != 0; }
  int32_t Level() override {
    int32_t level = At<int32_t>(Team() + kTeamLevel);
    const uint64_t now = At<uint64_t>(Data() + kDataMatch);
    if (At<int32_t>(now + kMatchPlay) != 1 && At<int32_t>(now + kMatchRestart) == 5) level = level > 2 ? 2 : level < 0 ? 0 : level;
    return level;
  }
  bool Asks13() override { return pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, side.teams, side.side, 13, 0xFF); }
  int32_t RestartKind() override { return At<int32_t>(match + kMatchPlay) == 1 ? 0 : At<int32_t>(At<uint64_t>(Data() + kDataMatch) + kMatchRestart); }
  Near NearestToCurrent(int rank) override {
    uint64_t table = analysis + kAnalysisNearest + (int32_t(cur) < 22 ? kNearestOfAMan * cur : 0);
    if (side.side < 2) table += uint64_t(side.side * 11 + rank) * sizeof(Near);
    return At<const Near>(table);
  }
  int32_t PlaceKind(uint32_t place) override { return At<int32_t>(team + kTeamPlaceKinds + 4 * place); }
  bool BodyBusy(uint32_t mate) override {
    const uint64_t body = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Data(), mate);
    return pes::CallFromPesFrame<bool>(s, pes_fn_140529D30, body);
  }
  bool StaysUpAtRestart(uint32_t mate) override {
    return At<uint32_t>(team + kTeamStaysUp) == mate || ((At<int32_t>(team + kTeamExcluded) >> (mate % 11)) & 1);
  }
  float Forward() override { return float(forward); }
  Body Of(uint32_t number) override {
    const uint64_t p = Player(number);
    return {Float(p + kPlayerX), Float(p + kPlayerZ), Float(p + kPlayerRunX), Float(p + kPlayerRunZ)};
  }
  bool HeldElsewhere(uint32_t place) override {
    return At<float>(AddressOf(marking) + kMarkingHeld + 4 * place) != 0.0f || At<uint16_t>(team + kTeamBusyWords + 2 * place) != 0;
  }
  int32_t Marks(uint32_t place) override { return marking.marks[place]; }
  uint32_t Opponent(uint32_t place) override {
    uint32_t marked = uint32_t(marking.marks[place]);
    int32_t mine = side.side;
    const uint32_t other = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140456EA0, AddressOf(&mine));
    return other * 11 + marked;
  }
  int32_t FramesIn(float seconds) override {
    const float fps = pes::CallFromPesFrame<float>(s, pes_fn_141E532D0);
    return int32_t(uint32_t(int64_t(fps * seconds + 0.5f)));
  }
  bool Threat(uint32_t opponent) override { return pes::CallFromPesFrame<bool>(s, pes_fn_14052C440, AddressOf(side), opponent); }
  float BoxLine() override { return At<float>(At<uint64_t>(Data() + kDataField) + kFieldBoxLine); }
  float BoxHalfWidth() override { return At<float>(At<uint64_t>(Data() + kDataField) + kFieldBoxHalfWidth); }
  bool PlaceHeldBack() override { return man_place < 11 && At<uint8_t>(team + kTeamHeldBack + man_place) != 0; }
  float SideLineOfCurrent() override { return At<float>(analysis + kSideLineOfCurrent + kSideStride * int64_t(side.side)); }
  bool BallFreshlyChanged(uint32_t seconds) override {
    const uint32_t held = At<uint32_t>(At<uint64_t>(Data() + kDataMatch) + kMatchFramesWithTheBall);
    return held < seconds * pes::CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0);
  }
  float SideLineOfNew() override {
    return At<float>(At<uint64_t>(side.teams + kTeamsAnalysis) + kSideLineOfNew + kSideStride * int64_t(side.side));
  }
  float BallAcross() override { return At<float>(At<uint64_t>(side.teams + kTeamsAnalysis) + kBallAcross); }
  bool SomebodyWaits(uint32_t& waiting) override {
    waiting = At<uint32_t>(waiting_at);
    return waiting < 22 && waiting != man;
  }
  void Asks14() override {
    waiting_player = Player(At<uint32_t>(waiting_at));
    man_player = Player(man);
    pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, side.teams, side.side, 14, his);
  }
  uint64_t waiting_player = 0, man_player = 0, cur_player = 0, his_player = 0;
  bool ComesBefore(uint32_t waiting) override {
    cur_player = Player(cur);
    his_player = Player(his);
    return pes::CallFromPesFrame<bool>(s, pes_fn_14052A820, AddressOf(marking), AddressOf(side), man, waiting, his);
  }
  bool RunsCross(uint32_t) override {
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A900E0, man_player + kPlayerX, cur_player + kPlayerX, waiting_player + kPlayerX,
                                       his_player + kPlayerX);
  }
};

// (record, side, his man's place, man, the new opponent, who waits) -> whether he may leave
void MayLeave(PesState& s) {
  constexpr uint64_t kBelow = 0x128;  // eight registers and 0xE8 bytes
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint32_t place = uint32_t(s.gpr[R8]), man = uint32_t(s.gpr[R9]);
  const uint32_t his = uint32_t(s.rd(s.gpr[RSP] + kFifth, 4));
  const uint64_t waiting = s.rd(s.gpr[RSP] + kSixth, 8);
  const uint32_t cur = (side.side == 0 ? 11u : 0u) + place;
  s.gpr[RSP] -= kBelow;
  LeaveInPes questions(s, marking, side, cur, man, his, waiting);
  const bool may = MayLeaveHisMan(questions, Numbers{}, cur, man, his);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = may;
}

constexpr uint64_t kTeamSheet = 0x8E08, kTeamHeading = 0x250, kTeamSetCount = 0xA544, kTeamNamed = 0xB8D0, kTeamLineOfMan = 0x87D0;
constexpr uint64_t kFieldMiddleHalfWidth = 0x14, kAnalysisLine = 0x40, kMarkingStolenBy = 0x1F24, kMarkingWhom = 0x1F50, kMarkingBy = 0x1F7C;
constexpr uint64_t kSeventh = 0x38;
constexpr int kPlanMansMark = 3;

// 0x14052EAB0's questions, answered from PES.
struct SwapInPes : SwapQuestions {
  PesState& s;
  Marking& marking;
  const Side& side;
  const uint32_t man, cur, his, other_side, man_place;
  const int16_t cooldown;
  const uint64_t counter_at;
  uint64_t analysis = 0, field = 0, match = 0, team = 0, him_player = 0, cur_player = 0;
  int8_t forward = 0;
  float line = 0, ball = 0;
  int32_t line_of_man = 0;
  Body old{}, fresh{};

  SwapInPes(PesState& state, Marking& m, const Side& sd, uint32_t man_, uint32_t cur_, uint32_t his_, int16_t cooldown_, uint64_t counter)
      : s(state), marking(m), side(sd), man(man_), cur(cur_), his(his_), other_side(sd.side == 0 ? 1 : 0),
        man_place(man_ < 22 ? man_ % 11 : 0), cooldown(cooldown_), counter_at(counter) {
    forward = At<int8_t>(Team(side.side) + kTeamForward);
    pes::CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, side.constants, kSettingsAsked);  // the answer is not used
    him_player = Player(his);
    cur_player = Player(cur);
    pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Data(), cur);  // the answer is not used
    analysis = At<uint64_t>(side.teams + kTeamsAnalysis);
    const uint64_t data = Data();
    field = At<uint64_t>(data + kDataField);
    line = At<float>(analysis + kAnalysisLine + kSideStride * int64_t(side.side));
    match = At<uint64_t>(data + kDataMatch);
    pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, data, other_side);  // the answer is not used
    team = Team(side.side);
  }

  uint64_t Data() { return s.rd(kData, 8); }
  uint64_t Team(uint32_t which) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), which); }
  uint64_t Player(uint32_t number) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), number); }
  uint32_t MarkerBefore() { return marking.marker_before[his < 22 ? his % 11 : 0]; }
  bool Ask(void (*fn)(PesState&), uint32_t first, uint32_t second) {
    return pes::CallFromPesFrame<bool>(s, fn, AddressOf(marking), AddressOf(side), man, first, second);
  }

  bool PlanKeepsHim() override {
    const int32_t n = pes::CallFromPesFrame<int32_t>(s, pes_fn_1408C50A0, team + kTeamSheet, man_place, kPlanMansMark);
    const uint32_t number = other_side * 11 + uint32_t(n);
    return number <= 21 && At<uint8_t>(match + kMatchOnPitch + number) != 0;
  }
  bool HeldElsewhere() override { return man_place < 11 && At<float>(AddressOf(marking) + kMarkingHeld + 4 * man_place) != 0.0f; }
  bool Asks13() override { return pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, side.teams, side.side, 13, 0xFF); }
  int32_t Level() override {
    int32_t level = At<int32_t>(Team(side.side) + kTeamLevel);
    const uint64_t now = At<uint64_t>(Data() + kDataMatch);
    if (At<int32_t>(now + kMatchPlay) != 1 && At<int32_t>(now + kMatchRestart) == 5) level = level > 2 ? 2 : level < 0 ? 0 : level;
    return level;
  }
  bool MarkedHimBefore() override { return man == MarkerBefore(); }
  bool NoMarkerBefore() override { return MarkerBefore() > 21; }
  bool Threat(uint32_t opponent) override { return pes::CallFromPesFrame<bool>(s, pes_fn_14052C440, AddressOf(side), opponent); }
  bool JustTakenOffThisMan() override { return cooldown > 0 && At<uint32_t>(AddressOf(marking) + kMarkingStolenBy + 4 * man_place) == man; }
  bool Asks14(uint32_t opponent) override {
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, side.teams, side.side, 14, opponent);
  }
  bool TeamNames(uint32_t opponent) override { return At<uint32_t>(team + kTeamNamed) == opponent; }
  bool PlaceHeldBack() override { return man_place < 11 && At<uint8_t>(team + kTeamHeldBack + man_place) != 0; }
  bool Says52E310(uint32_t first, uint32_t second) override { return Ask(pes_fn_14052E310, first, second); }
  bool Says52DD90(uint32_t first, uint32_t second) override { return Ask(pes_fn_14052DD90, first, second); }
  bool BehindTheLine(float margin) override {
    return pes::CallFromPesFrame<uint8_t>(s, pes_fn_140A4C720, line, At<float>(him_player + kPlayerX), uint8_t(forward), margin) == 1;
  }
  bool TeamSettingEarly(float seconds) override {
    if (At<uint8_t>(team + kTeamWider) == 0) return false;
    const float fps = pes::CallFromPesFrame<float>(s, pes_fn_141E532D0);
    return uint32_t(int64_t(fps * seconds + 0.5f)) < At<uint32_t>(team + kTeamSetCount);
  }
  bool Says52C2A0(uint32_t opponent) override {
    return pes::CallFromPesFrame<bool>(s, pes_fn_14052C2A0, AddressOf(side), man, opponent);
  }
  bool Says622490(uint32_t opponent) override {
    return pes::CallFromPesFrame<bool>(s, pes_fn_140622490, AddressOf(side), man, opponent);
  }
  void BeforeTheTurns() override {
    line_of_man = At<int32_t>(team + kTeamLineOfMan + 8 * man_place);
    alignas(16) float unused[4] = {};
    pes::CallFromPesFrame(s, pes_fn_140A4F210, AddressOf(unused), uint8_t(forward));
    ball = At<float>(analysis + kBallAcross);
  }
  int32_t LineOfMan() override { return line_of_man; }
  static Body Where(uint64_t player) { return {At<float>(player + kPlayerX), At<float>(player + kPlayerZ), 0.0f, 0.0f}; }
  void TurnsTo(float& to_cur, float& to_him) override {
    pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), man);  // the answer is not used
    old = Where(cur_player);
    fresh = Where(him_player);
    const uint64_t theirs = Team(other_side);
    const uint8_t back = uint8_t(-forward);
    const float heading = At<float>(theirs + kTeamHeading);
    auto turn = [&](uint32_t opponent) {
      const float way = pes::CallFromPesFrame<float>(s, pes_fn_140439F90, analysis, back, opponent);
      return std::fabs(pes::CallFromPesFrame<float>(s, pes_fn_14043A0A0, heading, way));
    };
    to_cur = turn(cur);
    to_him = turn(his);
  }
  float Forward() override { return float(forward); }
  Body Old() override { return old; }
  Body New() override { return fresh; }
  float CurrentXNow() override { return At<float>(cur_player + kPlayerX); }
  float CurrentZNow() override { return At<float>(cur_player + kPlayerZ); }
  float BallAcross() override { return ball; }
  float BoxLine() override { return At<float>(field + kFieldBoxLine); }
  float BoxHalfWidth() override { return At<float>(field + kFieldBoxHalfWidth); }
  float MiddleHalfWidth() override { return At<float>(field + kFieldMiddleHalfWidth); }
  uint32_t OtherForCurrent() override {
    return pes::CallFromPesFrame<uint32_t>(s, pes_fn_140527140, AddressOf(marking), AddressOf(side), man, cur, 0, 0);
  }
  bool IsMarkerBefore(uint32_t other) override { return other == MarkerBefore(); }
  bool MayTakeFrom(uint32_t other) override {
    return pes::CallFromPesFrame<bool>(s, pes_fn_14052A080, AddressOf(marking), AddressOf(side), man, his, other);
  }
  void Taken() override {
    At<uint8_t>(counter_at) = 1;
    At<uint32_t>(AddressOf(marking) + kMarkingWhom + 4 * man_place) = his;
    At<uint32_t>(AddressOf(marking) + kMarkingBy + 4 * man_place) = man;
  }
};

// (record, side, man, the opponent he has, the new one, his place's cooldown, his place's counter) -> whether he may be taken off
void MaySwapOf(PesState& s) {
  constexpr uint64_t kBelow = 0x148;  // seven registers and 0x110 bytes
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint32_t man = uint32_t(s.gpr[R8]), cur = uint32_t(s.gpr[R9]);
  const uint32_t his = uint32_t(s.rd(s.gpr[RSP] + kFifth, 4));
  const int16_t cooldown = int16_t(s.rd(s.gpr[RSP] + kSixth, 2));
  const uint64_t counter = s.rd(s.gpr[RSP] + kSeventh, 8);
  s.gpr[RSP] -= kBelow;
  SwapInPes questions(s, marking, side, man, cur, his, cooldown, counter);
  const bool may = MaySwap(questions, Numbers{}, cur, his);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = may;
}

constexpr uint64_t kDataBall = 0x40, kTeamHasBall = 0x255, kTeamChaser = 0x78, kTeamHoldsLine = 0xC12A, kTeamRuns = 0x26C, kRunBytes = 64;
constexpr uint64_t kShapeDepth = 0x7B10, kShapeSecondDepth = 0x7B14, kAnalysisBallX = 0x2482C, kAnalysisBallZ = 0x24834, kAnalysisNamed = 0x48;
constexpr uint64_t kTeamsEvents = 0xE0, kBodyFacing = 0x124, kNearestOfASide = 0x58;
constexpr int kDoes32 = 0x32;

// 0x14052D350's questions, answered from PES.
struct LeftInPes : LeftQuestions {
  PesState& s;
  const Side& side;
  const Marking& marking;
  const uint32_t man, other_side;
  const uint64_t place_at;
  const float back_line_x;
  uint64_t team = 0, shape = 0, analysis = 0, match = 0, settings = 0, him = 0, ball = 0, ball_at = 0;
  int8_t forward = 0;
  float depth = 0;

  LeftInPes(PesState& state, const Side& sd, uint32_t man_, uint64_t place, float back, const Marking& m)
      : s(state), side(sd), marking(m), man(man_), other_side(sd.side == 0 ? 1 : 0), place_at(place), back_line_x(back) {
    team = Team(side.side);
    forward = At<int8_t>(team + kTeamForward);
    shape = Team(side.side) + kTeamShape;
    depth = At<float>(shape + kShapeDepth);
    analysis = At<uint64_t>(side.teams + kTeamsAnalysis);
    match = At<uint64_t>(Data() + kDataMatch);
    settings = pes::CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, side.constants, kSettingsAsked);
    him = Player(man);
  }

  uint64_t Data() { return s.rd(kData, 8); }
  uint64_t Team(uint32_t which) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), which); }
  uint64_t Player(uint32_t number) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), number); }
  static float Float(uint64_t at) { return At<float>(at); }
  float Setting(uint64_t at) { return Float(settings + at); }
  float Fps() { return pes::CallFromPesFrame<float>(s, pes_fn_141E532D0); }
  uint32_t WholeFps() { return pes::CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0); }

  bool WeHaveTheBallInPlay() override { return At<uint8_t>(team + kTeamHasBall) != 0 && At<int32_t>(match + kMatchPlay) == 1; }
  float OwnLine() override { return Float(analysis + kSideLineOfNew + kSideStride * int64_t(side.side)); }
  float HisX() override { return Float(him + kPlayerX); }
  uint32_t BallMan() override { return pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, side.teams, 0); }
  uint32_t TheirChaser() override { return At<uint32_t>(Team(other_side) + kTeamChaser); }
  float Forward() override { return float(forward); }
  float BallX() override { return Float(analysis + kAnalysisBallX); }
  int32_t RestartKind() override { return At<int32_t>(match + kMatchPlay) == 1 ? 0 : At<int32_t>(match + kMatchRestart); }
  uint32_t MarkerBefore(uint32_t place) override { return marking.marker_before[place]; }
  int32_t SideFirst() override { return side.side * 11; }
  bool IsBackManOnPitch(uint32_t number, uint32_t place) override {
    return At<uint8_t>(match + kMatchOnPitch + number) != 0 && At<int32_t>(shape + kShapeLines + 8 * place) == 0;
  }
  uint8_t Closeness(uint32_t marker, uint32_t back_man) override {
    return pes::CallFromPesFrame<uint8_t>(s, pes_fn_140A62140, side.teams, marker, back_man);
  }
  float Allowance() override { return Setting(0x14); }
  bool AsksOfThePlace() override {
    ball = At<uint64_t>(Data() + kDataBall);
    ball_at = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, ball);
    return pes::CallFromPesFrame<bool>(s, pes_fn_14052BDA0, side.teams, man, place_at);
  }
  bool BallIsSlow(float seconds, bool& slow) override {
    const uint64_t to = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, ball);
    const float x = Float(analysis + kAnalysisBallX) - Float(to), z = Float(analysis + kAnalysisBallZ) - Float(to + 8);
    const float far = pes::CallFromPesFrame<float>(s, pes_fn_1415A1780, z * z + x * x);
    const uint64_t v = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A57720, ball);
    const float vx = Float(v), vy = Float(v + 4), vz = Float(v + 8);
    float speed = pes::CallFromPesFrame<float>(s, pes_fn_1415A1780, vy * vy + vx * vx + vz * vz);
    speed /= float(uint64_t(WholeFps()));
    if (far == 0.0f) return false;
    const uint32_t frames = uint32_t(int64_t(Fps() * seconds + 0.5f));
    float time = far / speed;
    time = time > 0.0f ? time : 0.0f;  // maxss: 0 where it is no number
    slow = time > float(uint64_t(frames));
    return true;
  }
  bool AsksOfTheSide() override { return pes::CallFromPesFrame<bool>(s, pes_fn_14052A700, side.teams, side.side); }
  float PlaceX() override { return Float(place_at); }
  bool NearLine(float line, float x, float margin) override {
    return pes::CallFromPesFrame<uint8_t>(s, pes_fn_140A4C720, line, x, uint8_t(forward), margin) != 0;
  }
  float SettingD0() override { return Setting(0xD0); }
  float FacingAngle() override {
    const uint64_t body = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Data(), man);
    const float heading = Float(Team(other_side) + kTeamHeading);
    return pes::CallFromPesFrame<float>(s, pes_fn_140481B00, body + kBodyFacing, heading);
  }
  uint64_t Firsts() { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A71500, analysis, uint8_t(forward)); }
  uint32_t FirstOfSide() override {
    const uint64_t at = Firsts();
    return At<uint32_t>(at + (side.side < 2 ? uint64_t(side.side) * kNearestOfASide + 0x10 : 0));
  }
  uint32_t FirstOfOthers() override { return At<uint32_t>(Firsts() + uint64_t(other_side) * kNearestOfASide); }
  uint32_t SideManNamed() override { return At<uint32_t>(analysis + kAnalysisNamed + kSideStride * int64_t(side.side)); }
  uint64_t first_player = 0;
  uint32_t first_man = 0xFF;
  float XOf(uint32_t number) override {
    if (number != first_man) first_player = Player(first_man = number);
    return Float(first_player + kPlayerX);
  }
  float BackLineX() override { return back_line_x; }
  float SettingD8() override { return Setting(0xD8); }
  bool SettledFor(uint32_t seconds) override {
    const uint64_t now = At<uint64_t>(Data() + kDataMatch);
    const uint32_t frames = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A74EC0, At<uint64_t>(side.teams + kTeamsEvents), now);
    return WholeFps() * seconds < frames;
  }
  bool TeamHoldsLine() override { return At<uint8_t>(team + kTeamHoldsLine) != 0; }
  float Depth() override { return depth; }
  float SecondDepth() override { return Float(shape + kShapeSecondDepth); }
  float BallAcrossX() override { return Float(analysis + kAnalysisBallX); }
  uint32_t NearestOfOurs() override {
    uint64_t at = analysis + kAnalysisNearest + (int32_t(man) < 22 ? kNearestOfAMan * int64_t(int32_t(man)) : 0);
    if (side.side < 2) at += uint64_t(side.side) * kNearestOfASide;
    return At<uint32_t>(at);
  }
  bool IsBackPlace(uint32_t place) override { return At<int32_t>(team + kTeamLineOfMan + 8 * place) == 0; }
  bool RunsFor(uint32_t place, float& to_x) override {
    const int32_t action = At<int32_t>(team + kTeamActions + 4 * place);
    const uint64_t run = team + kRunBytes * place + kTeamRuns;
    const int32_t next = At<int32_t>(run + 0xC);
    if (action != kDoes32 && next != kDoes32) return false;
    to_x = Float(next == kDoes32 ? run + 0x10 : run);
    return true;
  }
  void Asks14() override { pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, side.teams, side.side, 14, man); }
  float SettingB4() override { return Setting(0xB4); }
  float Setting110() override { return Setting(0x110); }
  bool BallFarFromSpot8(float metres) override {
    const uint64_t spot = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, 8);
    const float z = Float(ball_at + 8) - Float(spot + 8), x = Float(ball_at) - Float(spot);
    return z * z + x * x > metres * metres;
  }
};

// (side, opponent, place he would be met at, the back line, record) -> whether he needs no marker
void Left(PesState& s) {
  constexpr uint64_t kBelow = 0x138;  // seven registers and 0x100 bytes
  const Side& side = At<const Side>(s.gpr[RCX]);
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const uint64_t place = s.gpr[R8];
  const float back = std::bit_cast<float>(uint32_t(s.xmm[3][0]));
  const Marking& marking = At<const Marking>(s.rd(s.gpr[RSP] + kFifth, 8));
  s.gpr[RSP] -= kBelow;
  LeftInPes questions(s, side, man, place, back, marking);
  const bool left = LeftAlone(questions, Numbers{}, man);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = left;
}

constexpr uint64_t kDataSlots = 0x180, kSlotBytes = 0x74, kSlotPlayer = 0x20;
constexpr int kSlots = 24;
constexpr uint64_t kAnalysisSpotSlot = 0x247BE, kAnalysisSpotDistances = 0x24710, kMatchSpot = 0x155C;
constexpr uint64_t kTeamPlaceSpots = 0x4B4C;  // twelve bytes a man: where his place puts him

// 0x14052C8B0's questions, answered from PES.
struct RestartInPes : RestartQuestions {
  PesState& s;
  Marking& marking;
  const Side& side;
  const uint32_t him;
  uint64_t analysis = 0, match = 0, team = 0, settings = 0, player = 0, nearest = 0;
  int8_t forward = 0;

  RestartInPes(PesState& state, Marking& m, const Side& sd, uint32_t him_) : s(state), marking(m), side(sd), him(him_) {
    analysis = At<uint64_t>(side.teams + kTeamsAnalysis);
    match = At<uint64_t>(Data() + kDataMatch);
    team = Team();
    forward = At<int8_t>(Team() + kTeamForward);
    settings = pes::CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, side.constants, kSettingsAsked);
    player = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), him);
  }

  uint64_t Data() { return s.rd(kData, 8); }
  uint64_t Team() { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), side.side); }
  static float Float(uint64_t at) { return At<float>(at); }
  float Fps() { return pes::CallFromPesFrame<float>(s, pes_fn_141E532D0); }

  uint32_t HisPlace() override { return him < 22 ? him % 11 : 0; }
  Body Ahead() override {
    alignas(16) float run[4] = {};
    const float fps = Fps();
    pes::CallFromPesFrame(s, pes_fn_140A6C6D0, player, AddressOf(run), Numbers{}.pace_m_s / fps);
    const float frames = float(uint64_t(uint32_t(int64_t(Fps() * Numbers{}.restart_ahead_s + 0.5f))));
    return {run[0] * frames + Float(player + kPlayerX), run[2] * frames + Float(player + kPlayerZ), run[0], run[2]};
  }
  bool ManGivenAtOnce(uint32_t before) override {
    return pes::CallFromPesFrame<bool>(s, pes_fn_14052C4E0, AddressOf(side), him, before);
  }
  uint32_t NearHim(int rank) override {
    if (rank == 0) nearest = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140507740, analysis, him);
    return At<uint32_t>(nearest + (side.side < 2 ? uint64_t(side.side * 11 + rank) * 8 : 0));
  }
  bool Unfit(uint32_t man) override {
    team = Team();
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A3C9B0, match, man);
  }
  int32_t PlaceKind(uint32_t place) override { return At<int32_t>(team + kTeamPlaceKinds + 4 * place); }
  bool Does6D(uint32_t place) override { return At<int32_t>(Team() + kTeamActions + 4 * place) == 0x6D; }
  bool Asks62180() override { return pes::CallFromPesFrame<int32_t>(s, pes_fn_140A62180, side.teams, side.side, 4) != 0; }
  float DistanceToSpot() override {
    if (him > 21) return 0.0f;
    const uint32_t slot = At<uint8_t>(analysis + kAnalysisSpotSlot + him) + (int32_t(him) < 11 ? 0 : 11);
    return pes::CallFromPesFrame<float>(s, pes_fn_1415A1780, Float(analysis + kAnalysisSpotDistances + 8 * uint64_t(slot)));
  }
  float Reach() override { return Float(settings + 0xCC); }
  float BoxLine() override { return Float(At<uint64_t>(Data() + kDataField) + kFieldBoxLine); }
  float BoxHalfWidth() override { return Float(At<uint64_t>(Data() + kDataField) + kFieldBoxHalfWidth); }
  float Forward() override { return float(forward); }
  float HisX() override { return Float(player + kPlayerX); }
  bool NearestForwardTakesHim(uint32_t& man_place) override {
    struct Entry {
      int32_t man;
      float squared;
    };
    struct alignas(16) Ranking {
      Entry of[2][11];
      uint8_t count[2];
    } list{};
    pes::CallFromPesFrame(s, pes_fn_1404567E0, AddressOf(&list));
    for (uint32_t i = 0; i < 11; ++i) {
      const uint64_t now = At<uint64_t>(Data() + kDataMatch);
      const uint32_t number = uint32_t(side.side) * 11 + i;
      if (number > 21 || At<uint8_t>(now + kMatchOnPitch + number) == 0) continue;
      if (marking.available[i] == 0 || marking.marks[i] != int32_t(kNobody)) continue;
      if (At<int32_t>(Team() + kTeamPlaceKinds + 4 * i) < 4) continue;
      const uint64_t of = Team() + kTeamPlaceSpots + 12 * i;
      const float z = Float(of + 8) - Float(player + kPlayerZ), x = Float(of) - Float(player + kPlayerX);
      const int to = int32_t(number) >= 11 ? 1 : 0;
      list.of[to][list.count[to]] = {int32_t(number), z * z + x * x};
      ++list.count[to];
    }
    pes::CallFromPesFrame(s, pes_fn_140A79640, AddressOf(&list), 0);
    const uint32_t first = uint32_t(list.of[side.side < 2 ? side.side : 0][0].man);
    if (first > 21) return false;
    man_place = first % 11;
    return true;
  }
  bool InSlots() override {
    const uint64_t slots = At<uint64_t>(Data() + kDataSlots);
    if (him > 21) return false;
    for (int j = 0; j < kSlots; ++j)
      if (At<uint32_t>(slots + kSlotBytes * j + kSlotPlayer) == him) return true;
    return false;
  }
  bool Asks52A350(bool marked_before) override {
    return pes::CallFromPesFrame<bool>(s, pes_fn_14052A350, AddressOf(side), him, int(marked_before));
  }
  bool MatchPlayIs3() override { return At<int32_t>(match + kMatchPlay) == 3; }
  bool Asks52F370() override { return pes::CallFromPesFrame<bool>(s, pes_fn_14052F370, AddressOf(side), him); }
  bool Asks14() override { return pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, side.teams, side.side, 14, him); }
  float SpotX() override { return Float(match + kMatchSpot); }
  float SpotZ() override { return Float(match + kMatchSpot + 8); }
};

// (record, side, restart kind, opponent, count of those listed) -> whether he is settled
void AtRestart(PesState& s) {
  constexpr uint64_t kBelow = 0x1C8;  // seven registers and 0x190 bytes
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const int32_t restart = int32_t(s.gpr[R8]);
  const uint32_t him = uint32_t(s.gpr[R9]);
  const uint64_t count_at = s.rd(s.gpr[RSP] + kFifth, 8);
  s.gpr[RSP] -= kBelow;
  RestartInPes questions(s, marking, side, him);
  const bool settled = SettledAtRestart(questions, Numbers{}, marking, restart, At<uint8_t>(count_at));
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = settled;
}

constexpr uint64_t kTeamNamedList = 0x558, kTeamUp = 0x89A8, kTeamDepth8770 = 0x8770, kTeamDepth875C = 0x875C, kTeam4B40 = 0x4B40, kTeam4B48 = 0x4B48;
constexpr uint64_t kTeamHoldsForward = 0xB8A2, kTeamCut = 0xB8A3, kFieldHalfWidth = 0x14, kFieldHalfLength = 0x00;
constexpr uint64_t kPlayerY = 0x560, kRecordBusy = 0x0D, kBodyBits = 0x40, kSettingsWhole = 0x58;

// 0x140528380's questions, answered from PES.
struct ThereInPes : ThereQuestions {
  PesState& s;
  Marking& marking;
  const Side& side;
  const uint32_t him, man;
  const uint32_t him_place, man_place;
  const uint64_t zone_at;
  uint64_t settings = 0, team = 0, him_player = 0, man_player = 0;

  ThereInPes(PesState& state, Marking& m, const Side& sd, uint32_t him_, uint32_t man_, uint64_t zone)
      : s(state), marking(m), side(sd), him(him_), man(man_), him_place(him_ < 22 ? him_ % 11 : 0), man_place(man_ < 22 ? man_ % 11 : 0),
        zone_at(zone) {}

  uint64_t Data() { return s.rd(kData, 8); }
  uint64_t Match() { return At<uint64_t>(Data() + kDataMatch); }
  uint64_t Field() { return At<uint64_t>(Data() + kDataField); }
  uint64_t Analysis() { return At<uint64_t>(side.teams + kTeamsAnalysis); }
  uint64_t Team(uint32_t which) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), which); }
  uint64_t Player(uint32_t number) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), number); }
  static float Float(uint64_t at) { return At<float>(at); }
  float Fps() { return pes::CallFromPesFrame<float>(s, pes_fn_141E532D0); }
  static Spot Where(uint64_t p) { return {Float(p + kPlayerX), Float(p + kPlayerY), Float(p + kPlayerZ)}; }

  bool HeIsWideOutlet() override { return pes::CallFromPesFrame<bool>(s, pes_fn_14062C400, side.teams, him); }
  void ReadTeam() override {
    settings = pes::CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, side.constants, kSettingsAsked);
    team = Team(side.side);
  }
  uint32_t ManPlace() override { return man_place; }
  uint32_t HisPlace() override { return him_place; }
  int32_t Line() override { return At<int32_t>(team + kTeamLineOfMan + 8 * man_place); }
  int32_t Up() override { return At<int32_t>(team + kTeamUp + 4 * man_place); }
  int32_t Kind() override { return At<int32_t>(team + kTeamPlaceKinds + (man_place < 11 ? 4 * man_place : 0)); }
  bool IsNamed() override { return (man_place < 11 ? At<uint32_t>(team + kTeamNamedList + 4 * man_place) : kNobody) == him; }
  float ZoneReach() override { return Float(zone_at); }
  int32_t Asks62180() override { return pes::CallFromPesFrame<int32_t>(s, pes_fn_140A62180, side.teams, side.side, 4); }
  bool IsStaysUp() override { return At<uint32_t>(team + kTeam4B40) == man; }
  bool Is4B48() override { return At<uint32_t>(team + kTeam4B48) == man; }
  int32_t Asks529430() override { return pes::CallFromPesFrame<int32_t>(s, pes_fn_140529430, side.teams, side.side); }
  bool TeamCut() override { return At<uint8_t>(team + kTeamCut) != 0; }
  int32_t RestartRaw() override { return At<int32_t>(Match() + kMatchRestart); }
  int32_t Restart() override {
    const uint64_t match = Match();
    return At<int32_t>(match + kMatchPlay) == 1 ? 0 : At<int32_t>(match + kMatchRestart);
  }
  float Forward() override { return float(At<int8_t>(team + kTeamForward)); }
  void ReadHim() override { him_player = Player(him); }
  bool Flag529E50() override { return pes::CallFromPesFrame<bool>(s, pes_fn_140529E50, AddressOf(side), man); }
  float BallX() override { return Float(Analysis() + kAnalysisBallX); }
  float BallZ() override { return Float(Analysis() + kAnalysisBallZ); }
  float BoxLine() override { return Float(Field() + kFieldBoxLine); }
  float BoxHalfWidth() override { return Float(Field() + kFieldBoxHalfWidth); }
  float HalfWidth() override { return Float(Field() + kFieldHalfWidth); }
  float HalfLength() override { return Float(Field() + kFieldHalfLength); }
  uint64_t other_team = 0;
  bool OtherDoes23() override {
    other_team = Team(side.side == 0 ? 1 : 0);
    return him_place < 11 && At<int32_t>(other_team + kTeamActions + 4 * him_place) == 0x23;
  }
  float OtherRunX() override {
    const uint64_t now = Team(side.side == 0 ? 1 : 0);
    return Float(now + kTeamRuns + kRunBytes * him_place);
  }
  float SpotX() override { return Float(Match() + kMatchSpot); }
  Spot Him() override { return Where(him_player); }
  Spot Man() override { return Where(man_player); }
  float PlaceX() override { return Float(team + kTeamPlaceSpots + 12 * man_place); }
  float PlaceZ() override { return Float(team + kTeamPlaceSpots + 8 + 12 * man_place); }
  void ReadMan() override { man_player = Player(man); }
  bool ManInRecord() override {
    const uint64_t slots = At<uint64_t>(Data() + kDataSlots);
    if (man > 21) return false;
    for (int j = 0; j < kSlots; ++j)
      if (At<uint32_t>(slots + kSlotBytes * j + kSlotPlayer) == man) return At<uint8_t>(slots + kSlotBytes * j + kRecordBusy) == 0;
    return false;
  }
  float TeamDepth8770() override { return Float(team + kTeamDepth8770); }
  float Line62ACF0() override { return pes::CallFromPesFrame<float>(s, pes_fn_14062ACF0, side.teams, side.side); }
  float BackLineX() override { return marking.back_line_x; }
  uint32_t BackMen() override { return marking.back_men; }
  float TeamDepth875C() override { return Float(team + kTeamDepth875C); }
  bool Threat() override { return pes::CallFromPesFrame<bool>(s, pes_fn_14052C440, AddressOf(side), him); }
  bool Ask63950(int what, uint32_t of) { return pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, side.teams, side.side, what, of); }
  bool Asks14() override { return Ask63950(14, him); }
  bool Asks13() override { return Ask63950(13, 0xFF); }
  bool IsTeamB8D0() override { return At<uint32_t>(team + kTeamNamed) == him; }
  bool PastBoxBit() override {
    const uint64_t body = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Data(), man);
    const uint64_t held = pes::CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, body);
    return (At<uint32_t>(held + kBodyBits) >> 23) & 1;
  }
  bool Asks55D40() override { return pes::CallFromPesFrame<bool>(s, pes_fn_140A55D40, At<uint64_t>(Data() + kDataSlots), side.side, 3); }
  bool Asks479470() override { return pes::CallFromPesFrame<bool>(s, pes_fn_140479470, At<uint64_t>(Data() + kDataSlots), man); }
  uint32_t FramesHeld() override { return At<uint32_t>(Match() + kMatchFramesWithTheBall); }
  uint32_t FramesIn(float seconds) override { return uint32_t(int64_t(Fps() * seconds + 0.5f)); }
  uint32_t WholeFrames(uint32_t seconds) override { return seconds * pes::CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0); }
  bool IsMarkerBefore() override { return marking.marker_before[him_place] == man; }
  void AsksRate() override { Fps(); }
  uint32_t EventFrames() override {
    return pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A74EC0, At<uint64_t>(side.teams + kTeamsEvents), Match());
  }
  void HisRun(float& x, float& z) override {
    alignas(16) float run[4] = {};
    const float fps = Fps();
    pes::CallFromPesFrame(s, pes_fn_140A6C6D0, him_player, AddressOf(run), Numbers{}.pace_m_s / fps);
    x = run[0], z = run[2];
  }
  float WholeRate() override { return float(uint64_t(pes::CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0))); }
  bool Refuses622490() override { return pes::CallFromPesFrame<bool>(s, pes_fn_140622490, AddressOf(side), man, him); }
  bool TeamHoldsForward() override { return At<uint8_t>(team + kTeamHoldsForward) != 0; }
  void Sorts() override {
    const uint64_t analysis = Analysis();
    const uint8_t forward = At<uint8_t>(team + kTeamForward);
    pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A71500, analysis, forward);
    pes::CallFromPesFrame<uint64_t>(s, pes_fn_1405293E0, analysis, forward, him);
  }
  float OwnLine() override { return Float(Analysis() + kSideLineOfNew + kSideStride * int64_t(side.side)); }
  float Setting58() override { return float(At<int32_t>(settings + kSettingsWhole)); }
};

// (record, side, opponent, man, lone, zone) -> whether he may mark him there
void MayThere(PesState& s) {
  constexpr uint64_t kBelow = 0x158;  // five registers and 0x130 bytes
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint32_t him = uint32_t(s.gpr[R8]), man = uint32_t(s.gpr[R9]);
  const bool lone = uint8_t(s.rd(s.gpr[RSP] + kFifth, 1)) != 0;
  const uint64_t zone = s.rd(s.gpr[RSP] + kSixth, 8);
  s.gpr[RSP] -= kBelow;
  ThereInPes questions(s, marking, side, him, man, zone);
  const bool may = MayMarkThere(questions, Numbers{}, lone);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = may;
}

constexpr uint64_t kTeamSetPieceState = 0xB8B0;

// 0x14052A350's questions, answered from PES.
struct SetMenInPes : SetMenQuestions {
  PesState& s;
  const Side& side;
  const uint32_t him;
  uint64_t match = 0, team = 0, player = 0;
  int8_t forward = 0;

  SetMenInPes(PesState& state, const Side& sd, uint32_t him_) : s(state), side(sd), him(him_) {}

  uint64_t Data() { return s.rd(kData, 8); }
  bool NotThisRestart() override {
    match = At<uint64_t>(Data() + kDataMatch);
    if (At<int32_t>(match + kMatchPlay) == 1 || At<int32_t>(match + kMatchRestart) != 5) return true;
    team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), side.side);
    if (At<uint8_t>(team + kTeamHasBall) != 0 || At<int32_t>(team + kTeamSetPieceState) != 1) return true;
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A63880, side.teams);
  }
  void ReadHim() override {
    forward = At<int8_t>(team + kTeamForward);
    player = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), him);
  }
  float SecondDepth() override { return At<float>(team + kTeamDepth875C); }
  float HisOn() override { return float(forward) * At<float>(player + kPlayerX); }
  float HisZ() override { return At<float>(player + kPlayerZ); }
  bool IsSetMan(uint32_t place) override {
    const uint32_t number = uint32_t(side.side) * 11 + place;
    return number <= 21 && At<uint8_t>(match + kMatchOnPitch + number) != 0 && ((At<int32_t>(team + kTeamExcluded) >> place) & 1);
  }
  float PlaceZ(uint32_t place) override { return At<float>(team + kTeamPlaceSpots + 8 + 12 * place); }
};

// (side, opponent, marked last time) -> whether he stands among the set men
void SetMen(PesState& s) {
  constexpr uint64_t kBelow = 0x48;  // four registers and 0x28 bytes
  const Side& side = At<const Side>(s.gpr[RCX]);
  const uint32_t him = uint32_t(s.gpr[RDX]);
  const bool marked = uint8_t(s.gpr[R8]) != 0;
  s.gpr[RSP] -= kBelow;
  SetMenInPes questions(s, side, him);
  const bool among = AmongTheSetMen(questions, Numbers{}, marked);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = among;
}

constexpr uint64_t kTeamNamed4B14 = 0x4B14, kTeamNamed4B18 = 0x4B18, kEventKind = 0x1C;

// 0x14052A190's questions, answered from PES.
struct RoleInPes : RoleQuestions {
  PesState& s;
  const Side& side;
  const uint32_t man;
  const int own;  // the man's side
  const uint64_t team;

  RoleInPes(PesState& state, const Side& sd, uint32_t man_)
      : s(state), side(sd), man(man_), own(int32_t(man_) >= 11 && int32_t(man_) < 22), team(Team()) {}

  uint64_t Data() { return s.rd(kData, 8); }
  uint64_t Team() { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), own); }
  bool InPlay() override { return At<int32_t>(At<uint64_t>(Data() + kDataMatch) + kMatchPlay) == 1; }
  bool Asks63880() override { return pes::CallFromPesFrame<bool>(s, pes_fn_140A63880, side.teams); }
  bool Asks533A0() override { return pes::CallFromPesFrame<bool>(s, pes_fn_140A533A0, side.teams, 0); }
  bool Asks510C10() override { return pes::CallFromPesFrame<bool>(s, pes_fn_140510C10, side.teams); }
  bool ThrowLike() override {
    const uint64_t record = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(side.teams + kTeamsEvents), 0);
    return At<int32_t>(record + kEventKind) == 4 && At<int32_t>(record) == 3;
  }
  bool BallInRegion() override {
    const uint64_t analysis = At<uint64_t>(side.teams + kTeamsAnalysis);
    const uint64_t of = Team();
    const float z = At<float>(analysis + kAnalysisBallZ), x = At<float>(analysis + kAnalysisBallX);
    uint8_t way = At<uint8_t>(of + kTeamForward);
    const uint64_t field = At<uint64_t>(Data() + kDataField);
    return (pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A72E70, field, x, z, AddressOf(&way)) >> 10) & 1;
  }
  bool IsNamed4B14() override { return At<uint32_t>(team + kTeamNamed4B14) == man; }
  bool HasSetPieceState() override { return At<int32_t>(Team() + kTeamSetPieceState) != 0; }
  bool IsNamed4B18() override { return At<uint32_t>(team + kTeamNamed4B18) == man; }
  bool Asks41CC0() override { return pes::CallFromPesFrame<bool>(s, pes_fn_140A41CC0, team + kTeamShape, side.teams, man); }
  bool InSetMen() override { return (At<int32_t>(team + kTeamExcluded) >> (man <= 21 ? man % 11 : 0)) & 1; }
};

// (side, man) -> whether he has a set role
void SetRole(PesState& s) {
  constexpr uint64_t kBelow = 0x38;  // three registers and 0x20 bytes
  const Side& side = At<const Side>(s.gpr[RCX]);
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  RoleInPes questions(s, side, man);
  const bool has = HasSetRole(questions);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = has;
}

constexpr uint64_t kMatchRestartSeen = 0x11D4;

// 0x140526430's questions, answered from PES.
struct GoalSideInPes : GoalSideQuestions {
  PesState& s;
  const uint64_t him_at;
  const float goal_x;
  GoalSideInPes(PesState& state, uint64_t him, float goal) : s(state), him_at(him), goal_x(goal) {}
  float HeadingRadians(float dx, float dz) override { return pes::CallFromPesFrame<float>(s, pes_fn_140A92D40, dx, dz); }
  float DegreesToGoal() override {
    alignas(16) float goal[4] = {goal_x, 0.0f, 0.0f, 0.0f};
    float out = 0.0f;
    pes::CallFromPesFrame(s, pes_fn_140439E50, AddressOf(&out), him_at, AddressOf(goal));
    return out;
  }
  float Apart(float a, float b) override { return pes::CallFromPesFrame<float>(s, pes_fn_14043A0A0, a, b); }
};

// (side, our man's position, his position, the way the side plays, straight) -> degrees, in xmm0
void GoalSideOff(PesState& s) {
  constexpr uint64_t kBelow = 0xA8;  // one register and 0xA0 bytes
  const uint64_t man_at = s.gpr[RDX], him_at = s.gpr[R8];
  const int8_t forward = int8_t(s.gpr[R9]);
  const bool straight = uint8_t(s.rd(s.gpr[RSP] + kFifth, 1)) != 0;
  const uint64_t data = s.rd(kData, 8), match = At<uint64_t>(data + kDataMatch);
  const int32_t play = At<int32_t>(match + kMatchPlay), restart = At<int32_t>(match + kMatchRestart);
  float off = 0.0f;
  if (!(play == 2 && restart != 2 && At<int32_t>(match + kMatchRestartSeen) == 0) && !(play == 3 && restart == 5)) {
    const Point man{At<float>(man_at), At<float>(man_at + 8)}, him{At<float>(him_at), At<float>(him_at + 8)};
    const float goal = float(-int64_t(forward)) * At<float>(At<uint64_t>(data + kDataField) + kFieldHalfLength);
    s.gpr[RSP] -= kBelow;
    GoalSideInPes questions(s, him_at, goal);
    off = OffTheGoalSide(questions, Numbers{}, man, him, goal, straight);
    s.gpr[RSP] += kBelow;
  }
  s.xmm[0][0] = std::bit_cast<uint32_t>(off);
  s.xmm[0][1] = 0;
}

constexpr uint64_t kAnalysisSecondBallMan = 0x2483C, kMatchTaker = 0x173C, kMatchSecondTaker = 0x1740, kBodyMotion = 0x1, kBodyFrames = 0x1A,
                   kBodyMotionEnd = 0x22;

// 0x140528070's questions, answered from PES.
struct OutInPes : OutQuestions {
  PesState& s;
  const Marking& marking;
  const Side& side;
  const uint32_t him;
  uint64_t team = 0, analysis = 0, match = 0;
  float ahead_x = 0;

  OutInPes(PesState& state, const Marking& m, const Side& sd, uint32_t him_) : s(state), marking(m), side(sd), him(him_) {
    team = Team(side.side);
    analysis = At<uint64_t>(side.teams + kTeamsAnalysis);
  }

  uint64_t Data() { return s.rd(kData, 8); }
  uint64_t Team(uint32_t which) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), which); }
  uint64_t Body() { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Data(), him); }
  float Fps() { return pes::CallFromPesFrame<float>(s, pes_fn_141E532D0); }
  uint32_t Other() { return side.side == 0 ? 1u : 0u; }

  bool IsTheirMan40FD0() override { return pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A40FD0, team) == him; }
  bool HasMarkerAlready() override { return marking.marked_by[him < 22 ? him % 11 : 0] < 11; }
  bool OffThePitch() override {
    match = At<uint64_t>(Data() + kDataMatch);
    return him > 21 || At<uint8_t>(match + kMatchOnPitch + him) == 0;
  }
  bool InPlay() override { return At<int32_t>(match + kMatchPlay) == 1; }
  bool TakesOrStandsAtRestart() override {
    return pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, side.teams, 0) == him || At<uint32_t>(analysis + kAnalysisSecondBallMan) == him ||
           At<uint32_t>(match + kMatchTaker) == him || At<uint32_t>(match + kMatchSecondTaker) == him;
  }
  bool MotionStillRunning(float seconds) override {
    const uint64_t body = Body();
    const int motion = At<int8_t>(body + kBodyMotion);
    if (motion != 17 && !(uint32_t(motion - 80) <= 7 && ((0x85u >> (motion - 80)) & 1))) return false;
    const float frames = float(At<int16_t>(body + kBodyFrames));
    const uint16_t end = At<uint16_t>(body + kBodyMotionEnd);
    if (end == 0) return false;
    const float left = float(uint64_t(int64_t(Fps() * seconds + 0.5f)));
    return float(int32_t(end)) > left + frames;
  }
  void AheadOfHim() override {
    const uint64_t player = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), him);
    alignas(16) float run[4] = {};
    const float fps = Fps();
    pes::CallFromPesFrame(s, pes_fn_140A6C6D0, player, AddressOf(run), Numbers{}.pace_m_s / fps);
    pes::CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, side.constants, kSettingsAsked);  // the answer is not used
    const float frames = float(uint64_t(uint32_t(int64_t(Fps() * Numbers{}.restart_ahead_s + 0.5f))));
    ahead_x = run[0] * frames + At<float>(player + kPlayerX);
  }
  bool IsKeeper() override {
    const uint64_t shape = Team(Other()) + kTeamShape;
    const uint32_t place = him < 22 ? him % 11 : 0;
    return At<int32_t>(shape + (kTeamPlaceKinds - kTeamShape) + 4 * place) == 0;
  }
  uint8_t Asks53F90() override {
    uint32_t nobody = 0xFF;
    return pes::CallFromPesFrame<uint8_t>(s, pes_fn_140A53F90, side.teams, AddressOf(&nobody));
  }
  bool Motion65() override { return At<uint8_t>(Body() + kBodyMotion) == 65; }
  bool FarPastOurLineOrBall(float metres) override {
    const float way = float(At<int8_t>(team + kTeamForward)), at = way * ahead_x;
    if (at > way * At<float>(analysis + kSideLineOfNew + kSideStride * Other()) + metres) return true;
    return at > way * At<float>(At<uint64_t>(side.teams + kTeamsAnalysis) + kAnalysisBallX) + metres;
  }
};

// (record, side, unused, opponent) -> whether he is left out
void Out(PesState& s) {
  constexpr uint64_t kBelow = 0x88;  // six registers and 0x58 bytes
  const Marking& marking = At<const Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint32_t him = uint32_t(s.gpr[R9]);
  s.gpr[RSP] -= kBelow;
  OutInPes questions(s, marking, side, him);
  const bool out = LeftOut(questions, Numbers{});
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = out;
}

// 0x140529490's questions, answered from PES.
struct InsideInPes : InsideQuestions {
  PesState& s;
  const uint64_t teams;
  const uint32_t him;
  InsideInPes(PesState& state, uint64_t t, uint32_t him_) : s(state), teams(t), him(him_) {}
  uint64_t Data() { return s.rd(kData, 8); }
  uint32_t Other() { return (int32_t(him) >= 11 && int32_t(him) < 22 ? 1u : 0u) ^ 1u; }
  float Already() override { return pes::CallFromPesFrame<float>(s, pes_fn_1405296B0, teams, him); }
  bool Asks62180() override { return pes::CallFromPesFrame<int32_t>(s, pes_fn_140A62180, teams, Other(), 5) != 0; }
  void Him(float& x, float& z) override {
    const uint64_t player = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), him);
    x = At<float>(player + kPlayerX), z = At<float>(player + kPlayerZ);
  }
  void Ball(float& x, float& z) override {
    const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
    x = At<float>(analysis + kAnalysisBallX), z = At<float>(analysis + kAnalysisBallZ);
  }
  void AsksOtherTeam() override { pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), Other()); }
};

// (both teams, opponent) -> his weight, in xmm0
void InsideBall(PesState& s) {
  constexpr uint64_t kBelow = 0x68;  // one register and 0x60 bytes
  const uint64_t teams = s.gpr[RCX];
  const uint32_t him = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  InsideInPes questions(s, teams, him);
  const float weight = InsideBallWeight(questions, Numbers{});
  s.gpr[RSP] += kBelow;
  s.xmm[0][0] = std::bit_cast<uint32_t>(weight);
  s.xmm[0][1] = 0;
}

// 0x140527E10's questions, answered from PES.
struct PairInPes : PairQuestions {
  PesState& s;
  const Side& side;
  const uint64_t given_team;
  const uint32_t him, man, man_place;
  uint64_t team = 0, match = 0, player = 0;

  PairInPes(PesState& state, const Side& sd, uint64_t given, uint32_t him_, uint32_t man_)
      : s(state), side(sd), given_team(given), him(him_), man(man_), man_place(man_ < 22 ? man_ % 11 : 0) {}
  uint64_t Data() { return s.rd(kData, 8); }
  uint64_t Team() { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), side.side); }
  uint64_t Player() { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), him); }
  uint64_t Analysis() { return At<uint64_t>(side.teams + kTeamsAnalysis); }
  void AskedAndNotUsed() override {
    pes::CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, side.constants, kSettingsAsked);
    pes::CallFromPesFrame<float>(s, pes_fn_141E532D0);
    Player();
  }
  bool Unfit() override { return pes::CallFromPesFrame<bool>(s, pes_fn_140A3C9B0, match, man); }
  bool Does6D() override { return At<int32_t>(given_team + kTeamActions + 4 * man_place) == 0x6D; }
  int32_t Kind() override { return At<int32_t>(team + kTeamPlaceKinds + 4 * man_place); }
  bool HeIsWideOutlet() override { return pes::CallFromPesFrame<bool>(s, pes_fn_14062C400, side.teams, him); }
  bool Asks11() override {
    Team();  // not used
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, side.teams, side.side, 11, 0xFF);
  }
  bool StaysUp() override { return At<uint32_t>(team + kTeam4B40) == man; }
  bool HeIsNamed() override { return At<uint32_t>(Team() + kTeamNamed) == him; }
  float HisZ() override { return At<float>(player + kPlayerZ); }
  float PlaceZ() override { return At<float>(team + kTeamPlaceSpots + 8 + 12 * man_place); }
  float BoxHalfWidth() override { return At<float>(At<uint64_t>(Data() + kDataField) + kFieldBoxHalfWidth); }
  float HisX() override { return At<float>(player + kPlayerX); }
  float BallX() override { return At<float>(Analysis() + kAnalysisBallX); }
  bool Threat() override { return pes::CallFromPesFrame<bool>(s, pes_fn_14052C440, AddressOf(side), him); }
};

// (record, side, team, opponent, man, his parked man, lone, urgent) -> whether they may be paired
void Pair(PesState& s) {
  constexpr uint64_t kBelow = 0x68;  // seven registers and 0x30 bytes
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint64_t given = s.gpr[R8];
  const uint32_t him = uint32_t(s.gpr[R9]);
  const uint32_t man = uint32_t(s.rd(s.gpr[RSP] + kFifth, 4));
  const bool lone = uint8_t(s.rd(s.gpr[RSP] + kSeventh, 1)) != 0;
  const bool urgent = uint8_t(s.rd(s.gpr[RSP] + kSeventh + 8, 1)) != 0;
  s.gpr[RSP] -= kBelow;
  PairInPes questions(s, side, given, him, man);
  questions.team = questions.Team();
  questions.match = At<uint64_t>(questions.Data() + kDataMatch);
  const int32_t restart =
      At<int32_t>(questions.match + kMatchPlay) == 1 ? 0 : At<int32_t>(questions.match + kMatchRestart);
  questions.player = questions.Player();
  const bool may = MayPair(questions, Numbers{}, lone, urgent, restart);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = may;
}

// 0x14052C720's questions, answered from PES.
struct AloneInPes : AloneQuestions {
  PesState& s;
  const Side& side;
  const uint32_t man;
  uint64_t analysis = 0;
  AloneInPes(PesState& state, const Side& sd, uint32_t man_) : s(state), side(sd), man(man_) {}
  bool NotThisRestart() override {
    const uint64_t match = At<uint64_t>(s.rd(kData, 8) + kDataMatch);
    if (At<int32_t>(match + kMatchPlay) == 1 || At<int32_t>(match + kMatchRestart) != 4 || man > 21) return true;
    analysis = At<uint64_t>(side.teams + kTeamsAnalysis);
    return false;
  }
  uint32_t Nearest(int rank) override {
    const uint32_t other = side.side == 0 ? 1u : 0u;
    return At<uint32_t>(analysis + kAnalysisSpotDistances - 4 + 8 * uint64_t(other * 11 + rank));
  }
  float MetresFromSpot(uint32_t number) override {
    const uint32_t slot = At<uint8_t>(analysis + kAnalysisSpotSlot + number) + (number < 11 ? 0 : 11);
    return pes::CallFromPesFrame<float>(s, pes_fn_1415A1780, At<float>(analysis + kAnalysisSpotDistances + 8 * uint64_t(slot)));
  }
};

// (side, man, a man or none) -> whether one of theirs is alone by the spot
void Alone(PesState& s) {
  constexpr uint64_t kBelow = 0x38;  // one register and 0x30 bytes
  const Side& side = At<const Side>(s.gpr[RCX]);
  const uint32_t man = uint32_t(s.gpr[RDX]), given = uint32_t(s.gpr[R8]);
  s.gpr[RSP] -= kBelow;
  AloneInPes questions(s, side, man);
  const bool alone = OneAloneByTheSpot(questions, Numbers{}, man, given);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = alone;
}

// 0x140529F60's questions, answered from PES.
struct AreaInPes : AreaQuestions {
  PesState& s;
  const Side& side;
  uint64_t field = 0, coming = 0;
  int8_t forward = 0;
  AreaInPes(PesState& state, const Side& sd) : s(state), side(sd) {}
  uint64_t Data() { return s.rd(kData, 8); }
  uint64_t Analysis() { return At<uint64_t>(side.teams + kTeamsAnalysis); }
  bool NotThisBall() override {
    const uint64_t record = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(side.teams + kTeamsEvents), 0);
    return At<int32_t>(record + kEventKind) != 5 || At<int32_t>(record) != 3;
  }
  void Read() override {
    const uint64_t team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), side.side);
    forward = At<int8_t>(team + kTeamForward);
    field = At<uint64_t>(Data() + kDataField);
    coming = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, At<uint64_t>(Data() + kDataBall));
  }
  float Forward() override { return float(forward); }
  float ComingX() override { return At<float>(coming); }
  float ComingZ() override { return At<float>(coming + 8); }
  float BallX() override { return At<float>(Analysis() + kAnalysisBallX); }
  float BallZ() override { return At<float>(Analysis() + kAnalysisBallZ); }
  float BoxLine() override { return At<float>(field + kFieldBoxLine); }
  float BoxHalfWidth() override { return At<float>(field + kFieldBoxHalfWidth); }
};

// (side) -> whether the ball is for our area
void Area(PesState& s) {
  constexpr uint64_t kBelow = 0x48;  // one register and 0x40 bytes
  const Side& side = At<const Side>(s.gpr[RCX]);
  s.gpr[RSP] -= kBelow;
  AreaInPes questions(s, side);
  const bool coming = BallForOurArea(questions, Numbers{});
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = coming;
}

constexpr uint64_t kMatchTicksInPlay = 0x119C, kEventState = 0x18, kEventPosition = 0x1C, kEventPlayer = 0x20;

// 0x14062C400's questions, answered from PES.
struct OutletInPes : OutletQuestions {
  PesState& s;
  const uint64_t teams;
  const uint32_t man;
  uint64_t event = 0, player = 0;
  OutletInPes(PesState& state, uint64_t t, uint32_t man_) : s(state), teams(t), man(man_) {}
  uint64_t Data() { return s.rd(kData, 8); }
  bool NoSuchEvent() override {
    event = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E150, At<uint64_t>(teams + kTeamsEvents), 5);
    return At<int32_t>(event) == 55 || At<int32_t>(event + kEventState) != 4;
  }
  bool TakerGone() override {
    return pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A62EA0, teams, At<uint64_t>(event + kEventPlayer)) > 21;
  }
  float TakerFromBall2() override {
    alignas(16) float at[4] = {};
    pes::CallFromPesFrame(s, pes_fn_140A6CC20, event + kEventPosition, AddressOf(at));
    const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
    const float z = at[2] - At<float>(analysis + kAnalysisBallZ), x = at[0] - At<float>(analysis + kAnalysisBallX);
    return z * z + x * x;
  }
  bool TooLongAgo(float seconds) override {
    const uint32_t ticks = At<uint32_t>(At<uint64_t>(Data() + kDataMatch) + kMatchTicksInPlay);
    const float fps = pes::CallFromPesFrame<float>(s, pes_fn_141E532D0);
    return ticks > uint32_t(int64_t(fps * seconds + 0.5f));
  }
  void Read() override { player = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), man); }
  bool Asks62850() override { return pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A62850, teams, man) <= 21; }
  float HisOff() override { return std::fabs(At<float>(player + kPlayerZ)); }
  float BoxLine() override { return At<float>(At<uint64_t>(Data() + kDataField) + kFieldBoxLine); }
  float BoxHalfWidth() override { return At<float>(At<uint64_t>(Data() + kDataField) + kFieldBoxHalfWidth); }
  float HisOn() override {
    const uint32_t own = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
    const uint64_t team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), own);
    return float(At<int8_t>(team + kTeamForward)) * At<float>(player + kPlayerX);
  }
};

// (both teams, man) -> whether he is the wide outlet
void Outlet(PesState& s) {
  constexpr uint64_t kBelow = 0x58;  // one register and 0x50 bytes
  const uint64_t teams = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  OutletInPes questions(s, teams, man);
  const bool outlet = IsWideOutlet(questions, Numbers{});
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = outlet;
}

}  // namespace

PES_REPLACE_ANSWERS(14062C400, Outlet, 1)
PES_REPLACE_ANSWERS(14052C720, Alone, 1)
PES_REPLACE_ANSWERS(140529F60, Area, 1)
PES_REPLACE_ANSWERS(140527E10, Pair, 1)
PES_REPLACE_ANSWERS(140529490, InsideBall, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140528070, Out, 1)
PES_REPLACE_ANSWERS(140526430, GoalSideOff, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(14052A190, SetRole, 1)
PES_REPLACE_ANSWERS(14052A350, SetMen, 1)
PES_REPLACE_ANSWERS(140528380, MayThere, 1, {s.gpr[RCX], sizeof(Marking)})
PES_REPLACE_ANSWERS(14052C8B0, AtRestart, 1, {s.gpr[RCX], sizeof(Marking)}, {s.rd(s.gpr[RSP] + kFifth, 8), 1})
PES_REPLACE_ANSWERS(14052D350, Left, 1)
PES_REPLACE_ANSWERS(14052EAB0, MaySwapOf, 1, {s.gpr[RCX], sizeof(Marking)}, {s.rd(s.gpr[RSP] + kSeventh, 8), 1})
PES_REPLACE_ANSWERS(140526890, MayLeave, 1, {s.gpr[RCX], sizeof(Marking)})
PES_REPLACE_ANSWERS(140527140, OtherMarkerOf, 4, {s.gpr[RCX], sizeof(Marking)})
