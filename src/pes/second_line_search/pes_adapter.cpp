// The searches for particular cases that the second-line run's mask asks (see ../second_line_run). Only this file reads PES. See README.md.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../team_shape.hpp"
#include "../types.hpp"
#include "across.hpp"
#include "beyond.hpp"
#include "set_up.hpp"
#include "third_man.hpp"
#include "wide.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48A30) X(140A489D0) X(140A48A10) X(140A714E0) X(140611C20) X(140A40000) X(140A63FE0) X(140A4C720) X(14060CA60) \
  X(140A50250) X(1405A4830) X(140596C30) X(140593430) X(140A64030) \
  X(140A3E190) X(140A62EA0) X(141E532D0) X(140A6CBD0) X(140A92D40) X(14043A0A0) X(140611BD0) X(140A4C9A0) X(140439F90) X(14060D4D0) \
  X(140A627E0) X(140A57800) X(1404AB8E0) X(14044E020) X(140439FE0) X(140507740) X(14060CFF0) X(14060D960) \
  X(1405969B0) X(140A4E250) X(140439EF0) X(140A4E720) X(14069CD40) X(140A510F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::Main;
using pes::shape::kTeamSize;
using pes::runs::Context;
namespace search = pes::second_line_search;
enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

// The team.
constexpr uint64_t kTeamNamedMan = 0x78, kTeamForward = 0x254, kTeamRoles = 0x4BD4, kTeamOrders = 0xA2A0, kTeamTasks = 0xB748;
constexpr int32_t kNoTask = 48;
constexpr int kSecondLine = 0x1D, kHolePlayer = 9;
// The match and its analysis.
constexpr uint64_t kMainMatch = 0x270, kMainPitch = 0x2AA8, kMatchOnPitch = 0x1748, kAnalysisOfMatchAi = 0x18, kAnalysisLineX = 0x3C,
                   kAnalysisTheirLine = 0x44, kAnalysisLineBytes = 0x14, kAnalysisBall = 0x2482C, kBodyPlace = 0x55C, kBodyFacing = 0x554, kPitchFar = 0x18, kPitchHalfWidth = 0x04,
                   kPitchInsideLane = 0x1C;
// What the search writes: the man of the second-line run's notes it picked.
constexpr uint64_t kRunWideMan = 0x29C;
constexpr int kMayRunCheck = 0x7E;
constexpr uint64_t kRunAcrossMan = 0x298, kRunAcrossSpot = 0x2A0;
constexpr uint64_t kTeamHeading = 0x250, kTeamMayRun = 0xB8B8, kTeamRolesNow = 0x4C00, kEventsOfMatchAi = 0xE0, kMatchFrame = 0x1198,
                   kEventKicker = 0x04, kEventFrame = 0x10, kEventTarget = 0x50, kAnalysisOwnLine = 0x38, kRanksOfMen = 0xB2;
constexpr int32_t kKickEvent = 1;
constexpr uint64_t kRunThirdMan = 0x290, kRunTargetMan = 0x294, kAnalysisSpots = 0x1CB0C, kSpotEntryBytes = 20, kAnalysisAroundOurs = 0x22E4C,
                   kPitchLine14 = 0x14;
constexpr uint64_t kRunBeyondMan = 0x28C, kMainBall = 0x40, kAnalysisAroundMen = 0x228D4, kAroundBytes = 200;

uint64_t NumberInTeam(uint32_t man) { return man % kTeamSize; }

// The men of a side as 0x140A714E0 lists them, nearest the goal first: 8 bytes each, the man first.
uint32_t NearestTheGoal(uint64_t list, int side, int place) {
  const bool listed = side < 2 && place < kTeamSize;
  return At<uint32_t>(list + (listed ? 8 * (int64_t(side) * kTeamSize + place) : 0));
}

class SetUpSide {
 public:
  SetUpSide(PesState& s, uint64_t ctx_at, uint64_t team_arg) : s(s), ctx_at(ctx_at), c(At<Context>(ctx_at)), team_arg(team_arg) {
    const int side = c.side;
    match = At<uint64_t>(Main() + kMainMatch);
    analysis = At<uint64_t>(c.match_ai + kAnalysisOfMatchAi);
    team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
    styles = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, Main(), side);
    forward = At<uint8_t>(team + kTeamForward);
    const int other = uint32_t(side) <= 1 ? side == 0 : 0;
    their_line = At<float>(analysis + kAnalysisTheirLine + kAnalysisLineBytes * other);
    named = At<uint32_t>(team + kTeamNamedMan);
    end = At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchFar);
    our_line = At<float>(analysis + kAnalysisLineX + kAnalysisLineBytes * int64_t(side));
    held = CallFromPesFrame<uint8_t>(s, pes_fn_140611C20, ctx_at);
    list = CallFromPesFrame<uint64_t>(s, pes_fn_140A714E0, analysis, uint32_t(forward));
  }

  PesState& s;
  const uint64_t ctx_at;
  const Context& c;
  const uint64_t team_arg;
  uint64_t match, analysis, team, styles, list;
  uint32_t named;
  float their_line, our_line, end;
  uint8_t forward, held;
};

class SetUpMan final : public search::SetUpMan {
 public:
  SetUpMan(SetUpSide& side, uint32_t man) : a_(side), man_(man), slot_(NumberInTeam(man)) {}

  bool IsOnThePitch() override { return At<uint8_t>(a_.match + kMatchOnPitch + man_) != 0; }
  bool IsTheManTheTeamNames() override { return man_ == a_.named; }
  bool HasNoTaskFromTheBench() override { return At<int32_t>(a_.team + kTeamTasks + 4 * slot_) == kNoTask; }
  bool OrderLetsHimRun() override {
    const uint32_t order = slot_ < kTeamSize ? At<uint32_t>(a_.c.team + kTeamOrders + 4 * slot_) : 0;
    return CallFromPesFrame<bool>(a_.s, pes_fn_140A40000, order, kSecondLine, man_, a_.team_arg);
  }
  bool HisRunTimerIsOver() override { return !(At<uint32_t>(a_.c.run_timers + 4 * slot_) > 0); }
  int RoleNumber() override {
    const uint64_t team = CallFromPesFrame<uint64_t>(a_.s, pes_fn_140A48A30, Main(), a_.c.side);
    return At<int32_t>(team + kTeamRoles + (slot_ < kTeamSize ? 4 * slot_ : 0));
  }
  bool IsHolePlayer() override { return CallFromPesFrame<bool>(a_.s, pes_fn_140A63FE0, uint32_t(slot_), kHolePlayer, a_.styles, a_.team); }
  bool RolesThreeAndFourStay() override { return a_.held != 0; }
  search::Spot Place() override {
    if (!body_) body_ = CallFromPesFrame<uint64_t>(a_.s, pes_fn_140A48A10, Main(), man_);
    return {At<float>(body_ + kBodyPlace), At<float>(body_ + kBodyPlace + 8)};
  }
  search::Spot Ball() override { return {At<float>(a_.analysis + kAnalysisBall), At<float>(a_.analysis + kAnalysisBall + 8)}; }
  float Forward() override { return float(int8_t(a_.forward)); }
  float EndOfPitch() override { return a_.end; }
  float TheirLine() override { return a_.their_line; }
  float OurLine() override { return a_.our_line; }
  bool Past(float line, float along, float slack) override { return CallFromPesFrame<bool>(a_.s, pes_fn_140A4C720, line, along, a_.forward, slack); }
  bool MayGoTo(const search::Spot& spot) override {
    const pes::Vec3 place{spot.x, 0.0f, spot.z};
    return CallFromPesFrame<bool>(a_.s, pes_fn_14060CA60, a_.c.match_ai, man_, pes::shape::AddressOf(place));
  }

 private:
  SetUpSide& a_;
  const uint32_t man_;
  const uint64_t slot_;
  uint64_t body_ = 0;
};

// The stack pointer where PES's stands at its calls, for the life of one of these functions.
struct Below {
  PesState& s;
  const uint64_t bytes;
  Below(PesState& s, uint64_t bytes) : s(s), bytes(bytes) { s.gpr[4] -= bytes; }
  ~Below() { s.gpr[4] += bytes; }
};

// (ctx, team) -> bit n: the side's man n goes
void SetUpSearch(PesState& s) {
  const uint64_t ctx_at = s.gpr[RCX], team_arg = s.gpr[RDX];
  const Below below(s, 0x138);
  SetUpSide side(s, ctx_at, team_arg);
  const search::Numbers numbers;
  uint32_t men = 0;
  for (int place = 0; place < kTeamSize; ++place) {
    const uint32_t man = NearestTheGoal(side.list, side.c.side, place);
    if (man >= pes::shape::kPlayers) continue;
    SetUpMan he(side, man);
    if (search::GoesOnTheSetUp(he, numbers)) {  // the first who goes is the only one
      men = 1u << NumberInTeam(man);
      break;
    }
  }
  s.gpr[RAX] = men;
}

class WideMoment final : public search::WideMoment {
 public:
  WideMoment(PesState& s, const Context& c) : s_(s), c_(c) {}

  bool CarriersGradeIsAboveZero() override {
    if (CallFromPesFrame<int>(s_, pes_fn_140A50250, c_.match_ai, c_.side, 1) <= 0) return false;
    analysis_ = At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi);
    pitch_ = At<uint64_t>(Main() + kMainPitch);
    return true;
  }
  search::Spot Ball() override { return {At<float>(analysis_ + kAnalysisBall), At<float>(analysis_ + kAnalysisBall + 8)}; }
  float Forward() override { return float(At<int8_t>(c_.team + kTeamForward)); }
  float PitchHalfWidth() override { return At<float>(pitch_ + kPitchHalfWidth); }
  float EndOfPitch() override { return At<float>(pitch_ + kPitchFar); }
  float InsideLane() override { return At<float>(pitch_ + kPitchInsideLane); }
  bool FlaggedMate(int number, search::Spot& at) override {
    if (!match_) match_ = At<uint64_t>(Main() + kMainMatch);
    const uint32_t man = uint32_t(c_.side * kTeamSize + number);
    if (man >= pes::shape::kPlayers || At<uint8_t>(match_ + kMatchOnPitch + man) == 0) return false;
    if (!CallFromPesFrame<bool>(s_, pes_fn_1405A4830, c_.match_ai, man, 0, 1)) return false;
    pes::Vec3 place{};
    CallFromPesFrame(s_, pes_fn_140596C30, pes::shape::AddressOf(place), c_.match_ai, man);
    at = {place.x, place.z};
    return true;
  }

  uint64_t Analysis() const { return analysis_; }

 private:
  PesState& s_;
  const Context& c_;
  uint64_t analysis_ = 0, pitch_ = 0, match_ = 0;
};

class WideMan final : public search::WideMan {
 public:
  WideMan(PesState& s, const Context& c, uint32_t man, uint64_t team_arg) : s_(s), c_(c), man_(man), team_arg_(team_arg) {}

  bool MayRunAtAll() override { return CallFromPesFrame<bool>(s_, pes_fn_140593430, c_.match_ai, c_.team, man_, kMayRunCheck); }
  bool HasPlayingStyle(int style) override {
    const uint64_t styles = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489D0, Main(), c_.side);
    return CallFromPesFrame<bool>(s_, pes_fn_140A64030, man_, style, styles, c_.team);
  }
  bool OrderLetsHimRun() override {
    const uint32_t order = At<uint32_t>(c_.team + kTeamOrders + 4 * NumberInTeam(man_));
    return CallFromPesFrame<bool>(s_, pes_fn_140A40000, order, kSecondLine, man_, team_arg_);
  }
  search::Spot Place() override {
    const uint64_t body = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
    return {At<float>(body + kBodyPlace), At<float>(body + kBodyPlace + 8)};
  }
  bool MayGoTo(const search::Spot& spot) override {
    const pes::Vec3 place{spot.x, 0.0f, spot.z};
    return CallFromPesFrame<bool>(s_, pes_fn_14060CA60, c_.match_ai, man_, pes::shape::AddressOf(place));
  }

 private:
  PesState& s_;
  const Context& c_;
  const uint32_t man_;
  const uint64_t team_arg_;
};

// al, set on the way out: what the function asks along the way writes RAX.
struct AnswerOnReturn {
  PesState& s;
  uint64_t value = 0;
  ~AnswerOnReturn() { s.gpr[RAX] = value; }
};

// (run, ctx, team, mask) -> true: this search answers, the mask holds its man
void WideSearch(PesState& s) {
  const uint64_t run = s.gpr[RCX], ctx_at = s.gpr[RDX], team_arg = s.gpr[R8], mask = s.gpr[R9];
  const Below below(s, 0xE8);
  const Context& c = At<Context>(ctx_at);
  const search::Numbers numbers;
  AnswerOnReturn answered{s};
  WideMoment moment(s, c);
  if (!search::WideRunIsOn(moment, numbers)) return;
  const uint64_t list = CallFromPesFrame<uint64_t>(s, pes_fn_140A714E0, moment.Analysis(), uint32_t(At<uint8_t>(c.team + kTeamForward)));
  const search::Spot wanted = search::WideSpot(moment, numbers);
  for (int place = 0; place < kTeamSize; ++place) {
    const uint32_t man = NearestTheGoal(list, c.side, place);
    if (man >= pes::shape::kPlayers) continue;
    WideMan he(s, c, man, team_arg);
    if (!search::GoesWide(he, moment, wanted, numbers)) continue;
    At<uint32_t>(run + kRunWideMan) = man;
    At<uint32_t>(mask) |= 1u << NumberInTeam(man);
    answered.value = 1;
    return;
  }
}

class AcrossMoment final : public search::AcrossMoment {
 public:
  AcrossMoment(PesState& s, const Context& c) : s_(s), c_(c) {}

  bool OurManHasKicked() override {
    event_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(c_.match_ai + kEventsOfMatchAi), 0);
    if (At<int32_t>(event_) != kKickEvent) return false;
    kicker_ = CallFromPesFrame<uint32_t>(s_, pes_fn_140A62EA0, c_.match_ai, At<uint64_t>(event_ + kEventKicker));
    return kicker_ < pes::shape::kPlayers && int(kicker_ >= kTeamSize) == c_.side;
  }
  int FramesSinceTheKick() override {
    return int32_t(At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchFrame) - At<uint32_t>(event_ + kEventFrame));
  }
  float FramesASecond() override { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  search::Spot PlayedTo() override {
    if (!to_read_) {
      CallFromPesFrame(s_, pes_fn_140A6CBD0, event_ + kEventTarget, pes::shape::AddressOf(to_));
      analysis_ = At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi);
      to_read_ = true;
    }
    return {to_.x, to_.z};
  }
  search::Spot Ball() override { return {At<float>(analysis_ + kAnalysisBall), At<float>(analysis_ + kAnalysisBall + 8)}; }
  float Heading_deg() override {
    if (!heading_read_) {
      heading_ = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side) + kTeamHeading);
      heading_read_ = true;
    }
    return heading_;
  }
  float BearingOf_rad(float x, float z) override { return CallFromPesFrame<float>(s_, pes_fn_140A92D40, x, z); }
  float Difference_deg(float one, float other) override { return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, one, other); }

  uint32_t Kicker() const { return kicker_; }
  uint64_t Analysis() const { return analysis_; }

 private:
  PesState& s_;
  const Context& c_;
  uint64_t event_ = 0, analysis_ = 0;
  uint32_t kicker_ = 0;
  pes::Vec3 to_{};
  float heading_ = 0.0f;
  bool to_read_ = false, heading_read_ = false;
};

// What the search reads once for the side.
struct AcrossSide {
  uint64_t analysis, list, ctx_at, team_arg, run;
  float end, own_line;
  uint8_t forward, held;
};

class AcrossMan final : public search::AcrossMan {
 public:
  AcrossMan(PesState& s, const Context& c, const AcrossSide& side, uint32_t man, uint32_t kicker)
      : s_(s), c_(c), a_(side), man_(man), kicker_(kicker), slot_(NumberInTeam(man)) {}

  bool IsTheKicker() override { return man_ == kicker_; }
  bool MayRunAtAll() override { return CallFromPesFrame<bool>(s_, pes_fn_140593430, c_.match_ai, c_.team, man_, kMayRunCheck); }
  bool IsAmongThoseWhoMayRun() override { return (At<int32_t>(c_.team + kTeamMayRun) >> slot_) & 1; }
  bool OrderLetsHimRun() override {
    const uint32_t order = At<uint32_t>(c_.team + kTeamOrders + 4 * slot_);
    return CallFromPesFrame<bool>(s_, pes_fn_140A40000, order, kSecondLine, man_, a_.team_arg);
  }
  int RoleNumberNow() override { return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side) + kTeamRolesNow + 4 * slot_); }
  bool RolesThreeAndFourStay() override { return a_.held != 0; }
  bool IsHeldBack() override { return CallFromPesFrame<bool>(s_, pes_fn_140611BD0, a_.ctx_at, man_); }
  bool HasPlayingStyle(int style) override {
    const uint64_t styles = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489D0, Main(), c_.side);
    return CallFromPesFrame<bool>(s_, pes_fn_140A64030, man_, style, styles, c_.team);
  }
  search::Spot Place() override {
    if (!body_) body_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
    return {At<float>(body_ + kBodyPlace), At<float>(body_ + kBodyPlace + 8)};
  }
  float Forward() override { return float(int8_t(a_.forward)); }
  float EndOfPitch() override { return At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchFar); }
  bool Past(float line, float along, float slack) override { return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, line, along, a_.forward, slack); }
  bool BehindTheBall(float slack) override { return CallFromPesFrame<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, man_, slack); }
  float TowardGoal_deg() override { return CallFromPesFrame<float>(s_, pes_fn_140439F90, a_.analysis, a_.forward, man_); }
  int Rank() override {
    return At<uint8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A714E0, a_.analysis, uint32_t(a_.forward)) + man_ + kRanksOfMen);
  }
  float OwnLine() override { return a_.own_line; }
  bool TakesTheRun() override { return CallFromPesFrame<bool>(s_, pes_fn_14060D4D0, c_.match_ai, man_, a_.run + kRunAcrossSpot); }

 private:
  PesState& s_;
  const Context& c_;
  const AcrossSide& a_;
  const uint32_t man_, kicker_;
  const uint64_t slot_;
  uint64_t body_ = 0;
};

// (run, ctx, team, mask) -> true: this search answers, the mask holds its man
void AcrossSearch(PesState& s) {
  const uint64_t run = s.gpr[RCX], ctx_at = s.gpr[RDX], team_arg = s.gpr[R8], mask = s.gpr[R9];
  const Below below(s, 0x128);
  const Context& c = At<Context>(ctx_at);
  const search::Numbers numbers;
  AnswerOnReturn answered{s};
  AcrossMoment moment(s, c);
  if (!search::IsPlayedAcross(moment, numbers)) return;
  AcrossSide side{};
  side.ctx_at = ctx_at;
  side.team_arg = team_arg;
  side.run = run;
  side.forward = At<uint8_t>(c.team + kTeamForward);
  side.end = At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchFar);
  side.analysis = At<uint64_t>(c.match_ai + kAnalysisOfMatchAi);
  side.list = CallFromPesFrame<uint64_t>(s, pes_fn_140A714E0, side.analysis, uint32_t(side.forward));
  side.held = CallFromPesFrame<uint8_t>(s, pes_fn_140611C20, ctx_at);
  side.own_line = At<float>(side.analysis + kAnalysisOwnLine + kAnalysisLineBytes * int64_t(c.side));
  for (int place = 0; place < kTeamSize; ++place) {
    const uint32_t man = NearestTheGoal(side.list, c.side, place);
    if (man >= pes::shape::kPlayers) continue;
    AcrossMan he(s, c, side, man, moment.Kicker());
    if (!search::ComesInFromTheFarSide(he, moment, numbers)) continue;
    At<uint32_t>(run + kRunAcrossMan) = man;
    At<uint32_t>(mask) |= 1u << NumberInTeam(man);
    answered.value = 1;
    return;
  }
}

class BeyondMoment final : public search::BeyondMoment {
 public:
  BeyondMoment(PesState& s, const Context& c) : s_(s), c_(c) {}

  bool ThereIsAManOnTheBall() override {
    carrier_ = CallFromPesFrame<uint32_t>(s_, pes_fn_140A627E0, c_.match_ai, 0);
    return carrier_ < pes::shape::kPlayers;
  }
  float BallHeight() override {
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall)) + 4);
  }
  float BallX() override {
    if (!analysis_) {
      analysis_ = At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi);
      forward_ = At<uint8_t>(c_.team + kTeamForward);
      pitch_ = At<uint64_t>(Main() + kMainPitch);
    }
    return At<float>(analysis_ + kAnalysisBall);
  }
  float Forward() override { return float(int8_t(forward_byte())); }
  float EndOfPitch() override { return At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchFar); }
  void ReadDirections() override {
    facing_ = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), carrier_) + kBodyFacing);
    float out[4] = {};
    const uint64_t body = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), carrier_);
    pointing_ = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_1404AB8E0, body, pes::shape::AddressOf(out)));
    heading_ = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side) + kTeamHeading);
    around_ = At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi) + kAnalysisAroundMen + kAroundBytes * (int64_t(int32_t(carrier_)) + 7);
  }
  float CarrierFacing_deg() override { return facing_; }
  float CarrierPointing_deg() override { return pointing_; }
  float Heading_deg() override { return heading_; }
  float Difference_deg(float one, float other) override { return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, one, other); }

  // The forward byte: read with the ball.
  uint8_t forward_byte() {
    BallX();
    return forward_;
  }
  uint32_t Carrier() const { return carrier_; }
  uint64_t Analysis() { return analysis_; }
  uint64_t Around() const { return around_; }

 private:
  PesState& s_;
  const Context& c_;
  uint64_t analysis_ = 0, pitch_ = 0, around_ = 0;
  uint32_t carrier_ = 0;
  uint8_t forward_ = 0;
  float facing_ = 0.0f, pointing_ = 0.0f, heading_ = 0.0f;
};

class BeyondMate final : public search::BeyondMate {
 public:
  BeyondMate(PesState& s, const Context& c, uint32_t man) : s_(s), c_(c), man_(man) {}
  bool AnswersTheFlag() override { return CallFromPesFrame<bool>(s_, pes_fn_1405A4830, c_.match_ai, man_, 0, 1); }
  bool BehindTheBall(float slack) override { return CallFromPesFrame<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, man_, slack); }
  search::Spot Place() override {
    const uint64_t body = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
    return {At<float>(body + kBodyPlace), At<float>(body + kBodyPlace + 8)};
  }

 private:
  PesState& s_;
  const Context& c_;
  const uint32_t man_;
};

class BeyondMan final : public search::BeyondMan {
 public:
  BeyondMan(PesState& s, uint64_t ctx_at, const Context& c, BeyondMoment& moment, uint32_t man, uint64_t team_arg, uint8_t held)
      : s_(s), ctx_at_(ctx_at), c_(c), moment_(moment), man_(man), team_arg_(team_arg), slot_(NumberInTeam(man)), held_(held) {}

  bool MayRunAtAll() override { return CallFromPesFrame<bool>(s_, pes_fn_140593430, c_.match_ai, c_.team, man_, kMayRunCheck); }
  bool IsAmongThoseWhoMayRun() override { return (At<int32_t>(c_.team + kTeamMayRun) >> slot_) & 1; }
  bool OrderLetsHimRun() override {
    const uint32_t order = At<uint32_t>(c_.team + kTeamOrders + 4 * slot_);
    return CallFromPesFrame<bool>(s_, pes_fn_140A40000, order, kSecondLine, man_, team_arg_);
  }
  int RoleNumberNow() override { return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side) + kTeamRolesNow + 4 * slot_); }
  bool RolesThreeAndFourStay() override { return held_ != 0; }
  bool IsHeldBack() override { return CallFromPesFrame<bool>(s_, pes_fn_140611BD0, ctx_at_, man_); }
  bool HasPlayingStyle(int style) override {
    const uint64_t styles = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489D0, Main(), c_.side);
    return CallFromPesFrame<bool>(s_, pes_fn_140A64030, man_, style, styles, c_.team);
  }
  float X() override {
    if (!body_) body_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
    return At<float>(body_ + kBodyPlace);
  }
  bool Past(float line, float along, float slack) override {
    return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, line, along, moment_.forward_byte(), slack);
  }
  bool BehindTheBall(float slack) override { return CallFromPesFrame<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, man_, slack); }
  float FromCarrier_m2() override { return CallFromPesFrame<float>(s_, pes_fn_14044E020, moment_.Around(), man_); }
  float FromCarrier_deg() override {
    return CallFromPesFrame<float>(s_, pes_fn_140439FE0, At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi), moment_.Carrier(), man_);
  }
  bool HasAMateBeside(const search::Numbers& numbers) override {
    const uint64_t list = CallFromPesFrame<uint64_t>(s_, pes_fn_140507740, At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi), man_);
    for (int place = 0; place < kTeamSize; ++place) {
      const uint32_t other = NearestTheGoal(list, c_.side, place);
      const uint64_t match = At<uint64_t>(Main() + kMainMatch);
      if (other >= pes::shape::kPlayers || At<uint8_t>(match + kMatchOnPitch + other) == 0 || other == man_) continue;
      BeyondMate mate(s_, c_, other);
      const search::Spot he{At<float>(body_ + kBodyPlace), At<float>(body_ + kBodyPlace + 8)};
      if (search::MateIsBeside(mate, he, numbers)) return true;
    }
    return false;
  }

 private:
  PesState& s_;
  const uint64_t ctx_at_;
  const Context& c_;
  BeyondMoment& moment_;
  const uint32_t man_;
  const uint64_t team_arg_, slot_;
  const uint8_t held_;
  uint64_t body_ = 0;
};

// (run, ctx, team, mask) -> true: this search answers, the mask holds its man and the run his spot
void BeyondSearch(PesState& s) {
  const uint64_t run = s.gpr[RCX], ctx_at = s.gpr[RDX], team_arg = s.gpr[R8], mask = s.gpr[R9];
  const Below below(s, 0x148);
  const Context& c = At<Context>(ctx_at);
  const search::Numbers numbers;
  AnswerOnReturn answered{s};
  BeyondMoment moment(s, c);
  if (!search::RunBeyondIsOn(moment, numbers)) return;
  const uint8_t held = CallFromPesFrame<uint8_t>(s, pes_fn_140611C20, ctx_at);
  pes::Vec3 spot{};
  int refused = 0;
  for (int place = 0; place < kTeamSize; ++place) {
    const uint32_t man = NearestTheGoal(moment.Around(), c.side, place);
    if (man >= pes::shape::kPlayers) continue;
    BeyondMan he(s, ctx_at, c, moment, man, team_arg, held);
    if (!search::MayRunBeyond(he, moment, numbers)) continue;
    if (!CallFromPesFrame<bool>(s, pes_fn_14060CFF0, ctx_at, team_arg, man)) continue;
    if (!CallFromPesFrame<bool>(s, pes_fn_14060D960, ctx_at, man, pes::shape::AddressOf(spot))) {
      if (++refused >= numbers.beyond_most_refused) return;
      continue;
    }
    At<uint32_t>(run + kRunBeyondMan) = man;
    At<uint32_t>(mask) |= 1u << NumberInTeam(man);
    At<pes::Vec3>(run + kRunAcrossSpot) = spot;
    answered.value = 1;
    return;
  }
}

// The third-man search's view of the moment.
class ThirdMoment final : public search::Moment {
 public:
  ThirdMoment(PesState& s, const Context& c) : s_(s), c_(c) {}

  bool ThereIsAPasser() override {
    passer_ = CallFromPesFrame<uint32_t>(s_, pes_fn_1405969B0, c_.match_ai, c_.side);
    return passer_ < pes::shape::kPlayers;
  }
  float BallHeight() override { return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall)) + 4); }
  search::Spot Ball() override {
    ReadSide();
    return {At<float>(ball_), At<float>(ball_ + 8)};
  }
  float Forward() override {
    ReadSide();
    return float(int8_t(forward_));
  }
  float EndOfPitch() override { return At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchFar); }
  bool PasserAnswersTheFlag(float seconds) override { return CallFromPesFrame<bool>(s_, pes_fn_140A4E250, c_.match_ai, passer_, seconds, 0); }
  float Heading_deg() override { return heading_; }
  float PasserFacing_deg() override { return facing_; }
  float Difference_deg(float one, float other) override { return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, one, other); }
  float PitchLine14() override { return line_14_; }
  float PitchLine1C() override { return At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchInsideLane); }

  // What is read once the moment holds.
  void ReadForTheTarget() {
    heading_ = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side) + kTeamHeading);
    match_ = At<uint64_t>(Main() + kMainMatch);
    facing_ = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), passer_) + kBodyFacing);
    line_14_ = At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchLine14);
  }
  void ReadSide() {
    if (ball_) return;
    forward_ = At<uint8_t>(c_.team + kTeamForward);
    ball_ = At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi) + kAnalysisBall;
  }
  uint32_t Passer() const { return passer_; }
  uint64_t BallAt() const { return ball_; }
  uint64_t Match() const { return match_; }
  uint8_t ForwardByte() const { return forward_; }

 private:
  PesState& s_;
  const Context& c_;
  uint64_t ball_ = 0, match_ = 0;
  uint32_t passer_ = 0;
  uint8_t forward_ = 0;
  float heading_ = 0.0f, facing_ = 0.0f, line_14_ = 0.0f;
};

class PassOpponent final : public search::Opponent {
 public:
  PassOpponent(PesState& s, const ThirdMoment& moment, uint32_t man, uint64_t target_place)
      : s_(s), moment_(moment), man_(man), target_(target_place) {}
  search::Spot Place() override {
    place_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man_) + kBodyPlace;
    return {At<float>(place_), At<float>(place_ + 8)};
  }
  float BearingFromBall_deg() override { return CallFromPesFrame<float>(s_, pes_fn_140439EF0, moment_.BallAt(), place_); }
  float Cuts(float speed) override {
    float pass_speed = speed;
    return CallFromPesFrame<float>(s_, pes_fn_14069CD40, moment_.BallAt(), target_, target_, place_, pes::shape::AddressOf(pass_speed), 1);
  }

 private:
  PesState& s_;
  const ThirdMoment& moment_;
  const uint32_t man_;
  const uint64_t target_;
  uint64_t place_ = 0;
};

class TargetMan final : public search::TargetMan {
 public:
  TargetMan(PesState& s, uint64_t ctx_at, const Context& c, ThirdMoment& moment, uint32_t man)
      : s_(s), ctx_at_(ctx_at), c_(c), moment_(moment), man_(man) {}

  bool IsThePasser() override { return man_ == moment_.Passer(); }
  bool IsAmongThoseWhoMayRun() override { return (At<int32_t>(c_.team + kTeamMayRun) >> NumberInTeam(man_)) & 1; }
  bool IsHeldBack() override { return CallFromPesFrame<bool>(s_, pes_fn_140611BD0, ctx_at_, man_); }
  bool HasPlayingStyle(int style) override {
    const uint64_t styles = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489D0, Main(), c_.side);
    return CallFromPesFrame<bool>(s_, pes_fn_140A64030, man_, style, styles, c_.team);
  }
  search::Spot Place() override {
    if (!place_) place_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man_) + kBodyPlace;
    return {At<float>(place_), At<float>(place_ + 8)};
  }
  float BearingFromBall_deg() override { return bearing_ = CallFromPesFrame<float>(s_, pes_fn_140439EF0, moment_.BallAt(), place_); }
  bool Past(float line, float along, float slack) override {
    return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, line, along, moment_.ForwardByte(), slack);
  }
  bool BehindTheBall(float slack) override { return CallFromPesFrame<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, man_, slack); }
  bool PasserIsClosedOff(float bearing, const search::Numbers& numbers) override {
    return CallFromPesFrame<bool>(s_, pes_fn_140A4E720, c_.match_ai, moment_.Passer(), bearing, numbers.third_lane_cone_deg, numbers.third_lane_length_m, 0, 1, 0.0f);
  }
  bool AnOpponentCutsThePass(const search::Numbers& numbers) override {
    const int other = uint32_t(c_.side) <= 1 ? c_.side == 0 : 0;
    bool cut = false;
    for (int number = 0; number < kTeamSize; ++number) {
      const uint32_t man = uint32_t(other * kTeamSize + number);
      if (man >= pes::shape::kPlayers || At<uint8_t>(moment_.Match() + kMatchOnPitch + man) == 0) continue;
      PassOpponent opponent(s_, moment_, man, place_);
      // Every opponent is asked, also after one of them cuts it.
      if (search::OpponentCuts(opponent, {At<float>(place_), At<float>(place_ + 8)}, bearing_, moment_, numbers)) cut = true;
    }
    return cut;
  }

 private:
  PesState& s_;
  const uint64_t ctx_at_;
  const Context& c_;
  ThirdMoment& moment_;
  const uint32_t man_;
  uint64_t place_ = 0;
  float bearing_ = 0.0f;
};

class RunningThirdMan final : public search::ThirdMan {
 public:
  RunningThirdMan(PesState& s, const Context& c, ThirdMoment& moment, uint32_t man, uint32_t target, uint64_t target_body, uint64_t list,
                  uint64_t team_arg, uint8_t held)
      : s_(s), c_(c), moment_(moment), man_(man), target_(target), target_body_(target_body), list_(list), team_arg_(team_arg),
        slot_(NumberInTeam(man)), held_(held) {}

  bool IsThePasser() override { return man_ == moment_.Passer(); }
  bool IsTheTarget() override { return man_ == target_; }
  bool MayRunAtAll() override { return CallFromPesFrame<bool>(s_, pes_fn_140593430, c_.match_ai, c_.team, man_, kMayRunCheck); }
  bool HasPlayingStyle(int style) override {
    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side);
    const uint64_t styles = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489D0, Main(), c_.side);
    return CallFromPesFrame<bool>(s_, pes_fn_140A64030, man_, style, styles, team);
  }
  bool OrderLetsHimRun() override {
    const uint32_t order = At<uint32_t>(c_.team + kTeamOrders + 4 * slot_);
    return CallFromPesFrame<bool>(s_, pes_fn_140A40000, order, kSecondLine, man_, team_arg_);
  }
  int RoleNumberNow() override { return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side) + kTeamRolesNow + 4 * slot_); }
  bool RoleFourStays() override { return held_ != 0; }
  search::Spot Place() override {
    if (!body_) body_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
    return {At<float>(body_ + kBodyPlace), At<float>(body_ + kBodyPlace + 8)};
  }
  search::Spot Target() override { return {At<float>(target_body_ + kBodyPlace), At<float>(target_body_ + kBodyPlace + 8)}; }
  bool Past(float line, float along, float slack) override {
    return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, line, along, moment_.ForwardByte(), slack);
  }
  float ToTarget_deg() override {
    return CallFromPesFrame<float>(s_, pes_fn_140439FE0, At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi), man_, target_);
  }
  float FromTarget_m2() override { return CallFromPesFrame<float>(s_, pes_fn_14044E020, list_, man_); }

 private:
  PesState& s_;
  const Context& c_;
  ThirdMoment& moment_;
  const uint32_t man_, target_;
  const uint64_t target_body_, list_, team_arg_, slot_;
  const uint8_t held_;
  uint64_t body_ = 0;
};

class ThirdSpot final : public search::SpotFinder {
 public:
  ThirdSpot(PesState& s, const Context& c, ThirdMoment& moment, uint32_t man, uint64_t body, uint64_t target_body)
      : s_(s), c_(c), moment_(moment), man_(man), body_(body), target_body_(target_body) {}

  int Rating(const search::Point& point, int kind) override {
    const int other = uint32_t(c_.side) <= 1 ? c_.side == 0 : 0;
    return CallFromPesFrame<int>(s_, pes_fn_140A510F0, c_.match_ai, other, pes::shape::AddressOf(point), kind);
  }
  search::Spot Man() override { return {At<float>(body_ + kBodyPlace), At<float>(body_ + kBodyPlace + 8)}; }
  search::Spot Target() override { return {At<float>(target_body_ + kBodyPlace), At<float>(target_body_ + kBodyPlace + 8)}; }
  bool Past(float line, float along, float slack) override {
    return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, line, along, moment_.ForwardByte(), slack);
  }
  float BearingFromMan_deg(const search::Point& point) override {
    return CallFromPesFrame<float>(s_, pes_fn_140439EF0, body_ + kBodyPlace, pes::shape::AddressOf(point));
  }
  bool WayIsClosed(const search::Numbers& numbers) override {
    return CallFromPesFrame<bool>(s_, pes_fn_140A4E720, c_.match_ai, man_, moment_.Heading_deg(), numbers.third_way_cone_deg, numbers.third_way_length_m, 0, 0,
                      numbers.third_way_extra);
  }
  bool MayGoTo(const search::Point& point) override {
    return CallFromPesFrame<bool>(s_, pes_fn_14060CA60, c_.match_ai, man_, pes::shape::AddressOf(point));
  }

 private:
  PesState& s_;
  const Context& c_;
  ThirdMoment& moment_;
  const uint32_t man_;
  const uint64_t body_, target_body_;
};

// (run, ctx, team, mask) -> true: the mask holds the third man, the run him, the target and his spot
void ThirdManSearch(PesState& s) {
  const uint64_t run = s.gpr[RCX], ctx_at = s.gpr[RDX], team_arg = s.gpr[R8], mask = s.gpr[R9];
  const Below below(s, 0x188);
  const Context& c = At<Context>(ctx_at);
  const search::Numbers numbers;
  AnswerOnReturn answered{s};
  ThirdMoment moment(s, c);
  if (!search::ThirdManIsOn(moment, numbers)) return;
  moment.ReadForTheTarget();
  const uint64_t ranked =
      CallFromPesFrame<uint64_t>(s, pes_fn_140A714E0, At<uint64_t>(c.match_ai + kAnalysisOfMatchAi), uint32_t(moment.ForwardByte()));

  uint32_t target = 255;
  float best_off = 1000.0f;  // above any angle
  for (int place = 0; place < kTeamSize; ++place) {
    const uint32_t man = NearestTheGoal(ranked, c.side, place);
    if (man >= pes::shape::kPlayers) continue;
    TargetMan he(s, ctx_at, c, moment, man);
    float off = 0.0f;
    const search::Target looks = search::LooksAsTarget(he, moment, off, numbers);
    if (looks == search::Target::kNoAndStopLooking) break;
    if (looks != search::Target::kYes || !(best_off > off)) continue;
    best_off = off;
    target = man;
  }
  if (target >= pes::shape::kPlayers) return;

  const uint64_t target_body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), target);
  const uint64_t analysis = At<uint64_t>(c.match_ai + kAnalysisOfMatchAi);
  const uint64_t around = analysis + kAnalysisAroundOurs + kAroundBytes * uint64_t(target);
  const uint8_t held = CallFromPesFrame<uint8_t>(s, pes_fn_140611C20, ctx_at);
  for (int place = 0; place < kTeamSize; ++place) {
    const uint32_t man = NearestTheGoal(around, c.side, place);
    if (man >= pes::shape::kPlayers) return;
    RunningThirdMan he(s, c, moment, man, target, target_body, around, team_arg, held);
    if (!search::MayBeTheThirdMan(he, moment, numbers)) continue;

    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
    const uint64_t spots = At<uint64_t>(c.match_ai + kAnalysisOfMatchAi) + kAnalysisSpots;
    ThirdSpot finder(s, c, moment, man, body, target_body);
    search::Point chosen{0.0f, -1.0f, 0.0f, {}};  // a height below 0: none
    float nearest_m2 = 10000.0f;              // above any distance that passes
    if (At<uint32_t>(spots) == 0) return;
    uint32_t index = 0;
    do {
      const search::Point point = At<search::Point>(spots + 4 + kSpotEntryBytes * index);
      float apart_m2 = 0.0f;
      if (search::MayRunTo(finder, point, moment, apart_m2, numbers) && nearest_m2 > apart_m2) {
        chosen = point;
        nearest_m2 = apart_m2;
      }
      index = uint8_t(index + 1);
    } while (index < At<uint32_t>(spots));
    if (0.0f > chosen.y) return;  // no spot: no other man is tried

    At<uint32_t>(run + kRunThirdMan) = man;
    At<uint32_t>(run + kRunTargetMan) = target;
    At<uint32_t>(mask) |= 1u << NumberInTeam(man);
    At<pes::Vec3>(run + kRunAcrossSpot) = {chosen.x, chosen.y, chosen.z};
    answered.value = 1;
    return;
  }
}

}  // namespace

PES_REPLACE_ANSWERS(14060FE20, ThirdManSearch, 1, {s.gpr[RCX] + kRunThirdMan, 8}, {s.gpr[RCX] + kRunAcrossSpot, 12}, {s.gpr[R9], 4})
PES_REPLACE_ANSWERS(140611140, BeyondSearch, 1, {s.gpr[RCX] + kRunBeyondMan, 4}, {s.gpr[RCX] + kRunAcrossSpot, 12}, {s.gpr[R9], 4})
PES_REPLACE_ANSWERS(140610A30, AcrossSearch, 1, {s.gpr[RCX] + kRunAcrossMan, 4}, {s.gpr[RCX] + kRunAcrossSpot, 12}, {s.gpr[R9], 4})
PES_REPLACE_ANSWERS(1406121E0, WideSearch, 1, {s.gpr[RCX] + kRunWideMan, 4}, {s.gpr[R9], 4})
PES_REPLACE_ANSWERS(14060F9F0, SetUpSearch, 4)
