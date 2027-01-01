// The searches for particular cases that the second-line run's mask asks (see ../second_line_run). Only this file reads PES. See README.md.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../team_shape.hpp"
#include "../types.hpp"
#include "across.hpp"
#include "beyond.hpp"
#include "set_up.hpp"
#include "wide.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48A30) X(140A489D0) X(140A48A10) X(140A714E0) X(140611C20) X(140A40000) X(140A63FE0) X(140A4C720) X(14060CA60) \
  X(140A50250) X(1405A4830) X(140596C30) X(140593430) X(140A64030) \
  X(140A3E190) X(140A62EA0) X(141E532D0) X(140A6CBD0) X(140A92D40) X(14043A0A0) X(140611BD0) X(140A4C9A0) X(140439F90) X(14060D4D0) \
  X(140A627E0) X(140A57800) X(1404AB8E0) X(14044E020) X(140439FE0) X(140507740) X(14060CFF0) X(14060D960)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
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
    team = Call<uint64_t>(s, pes_fn_140A48A30, Main(), side);
    styles = Call<uint64_t>(s, pes_fn_140A489D0, Main(), side);
    forward = At<uint8_t>(team + kTeamForward);
    const int other = uint32_t(side) <= 1 ? side == 0 : 0;
    their_line = At<float>(analysis + kAnalysisTheirLine + kAnalysisLineBytes * other);
    named = At<uint32_t>(team + kTeamNamedMan);
    end = At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchFar);
    our_line = At<float>(analysis + kAnalysisLineX + kAnalysisLineBytes * int64_t(side));
    held = Call<uint8_t>(s, pes_fn_140611C20, ctx_at);
    list = Call<uint64_t>(s, pes_fn_140A714E0, analysis, uint32_t(forward));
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
    return Call<bool>(a_.s, pes_fn_140A40000, order, kSecondLine, man_, a_.team_arg);
  }
  bool HisRunTimerIsOver() override { return !(At<uint32_t>(a_.c.run_timers + 4 * slot_) > 0); }
  int RoleNumber() override {
    const uint64_t team = Call<uint64_t>(a_.s, pes_fn_140A48A30, Main(), a_.c.side);
    return At<int32_t>(team + kTeamRoles + (slot_ < kTeamSize ? 4 * slot_ : 0));
  }
  bool IsHolePlayer() override { return Call<bool>(a_.s, pes_fn_140A63FE0, uint32_t(slot_), kHolePlayer, a_.styles, a_.team); }
  bool RolesThreeAndFourStay() override { return a_.held != 0; }
  search::Spot Place() override {
    if (!body_) body_ = Call<uint64_t>(a_.s, pes_fn_140A48A10, Main(), man_);
    return {At<float>(body_ + kBodyPlace), At<float>(body_ + kBodyPlace + 8)};
  }
  search::Spot Ball() override { return {At<float>(a_.analysis + kAnalysisBall), At<float>(a_.analysis + kAnalysisBall + 8)}; }
  float Forward() override { return float(int8_t(a_.forward)); }
  float EndOfPitch() override { return a_.end; }
  float TheirLine() override { return a_.their_line; }
  float OurLine() override { return a_.our_line; }
  bool Past(float line, float along, float slack) override { return Call<bool>(a_.s, pes_fn_140A4C720, line, along, a_.forward, slack); }
  bool MayGoTo(const search::Spot& spot) override {
    const pes::Vec3 place{spot.x, 0.0f, spot.z};
    return Call<bool>(a_.s, pes_fn_14060CA60, a_.c.match_ai, man_, pes::shape::AddressOf(place));
  }

 private:
  SetUpSide& a_;
  const uint32_t man_;
  const uint64_t slot_;
  uint64_t body_ = 0;
};

// (ctx, team) -> bit n: the side's man n goes
void SetUpSearch(PesState& s) {
  const uint64_t ctx_at = s.gpr[RCX], team_arg = s.gpr[RDX];
  SetUpSide side(s, ctx_at, team_arg);
  const search::Numbers numbers;
  uint32_t men = 0;
  for (int place = 0; place < kTeamSize; ++place) {
    const uint32_t man = NearestTheGoal(side.list, side.c.side, place);
    if (man >= pes::shape::kPlayers) continue;
    SetUpMan he(side, man);
    if (search::GoesOnTheSetUp(he, numbers)) men |= 1u << NumberInTeam(man);
  }
  s.gpr[RAX] = men;
}

class WideMoment final : public search::WideMoment {
 public:
  WideMoment(PesState& s, const Context& c) : s_(s), c_(c) {}

  bool CarriersGradeIsAboveZero() override {
    if (Call<int>(s_, pes_fn_140A50250, c_.match_ai, c_.side, 1) <= 0) return false;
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
    if (!Call<bool>(s_, pes_fn_1405A4830, c_.match_ai, man, 0, 1)) return false;
    pes::Vec3 place{};
    Call(s_, pes_fn_140596C30, pes::shape::AddressOf(place), c_.match_ai, man);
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

  bool MayRunAtAll() override { return Call<bool>(s_, pes_fn_140593430, c_.match_ai, c_.team, man_, kMayRunCheck); }
  bool HasPlayingStyle(int style) override {
    const uint64_t styles = Call<uint64_t>(s_, pes_fn_140A489D0, Main(), c_.side);
    return Call<bool>(s_, pes_fn_140A64030, man_, style, styles, c_.team);
  }
  bool OrderLetsHimRun() override {
    const uint32_t order = At<uint32_t>(c_.team + kTeamOrders + 4 * NumberInTeam(man_));
    return Call<bool>(s_, pes_fn_140A40000, order, kSecondLine, man_, team_arg_);
  }
  search::Spot Place() override {
    const uint64_t body = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
    return {At<float>(body + kBodyPlace), At<float>(body + kBodyPlace + 8)};
  }
  bool MayGoTo(const search::Spot& spot) override {
    const pes::Vec3 place{spot.x, 0.0f, spot.z};
    return Call<bool>(s_, pes_fn_14060CA60, c_.match_ai, man_, pes::shape::AddressOf(place));
  }

 private:
  PesState& s_;
  const Context& c_;
  const uint32_t man_;
  const uint64_t team_arg_;
};

// (run, ctx, team, mask) -> true: this search answers, the mask holds its man
void WideSearch(PesState& s) {
  const uint64_t run = s.gpr[RCX], ctx_at = s.gpr[RDX], team_arg = s.gpr[R8], mask = s.gpr[R9];
  const Context& c = At<Context>(ctx_at);
  const search::Numbers numbers;
  s.gpr[RAX] = 0;
  WideMoment moment(s, c);
  if (!search::WideRunIsOn(moment, numbers)) return;
  const uint64_t list = Call<uint64_t>(s, pes_fn_140A714E0, moment.Analysis(), uint32_t(At<uint8_t>(c.team + kTeamForward)));
  const search::Spot wanted = search::WideSpot(moment, numbers);
  for (int place = 0; place < kTeamSize; ++place) {
    const uint32_t man = NearestTheGoal(list, c.side, place);
    if (man >= pes::shape::kPlayers) continue;
    WideMan he(s, c, man, team_arg);
    if (!search::GoesWide(he, moment, wanted, numbers)) continue;
    At<uint32_t>(run + kRunWideMan) = man;
    At<uint32_t>(mask) |= 1u << NumberInTeam(man);
    s.gpr[RAX] = 1;
    return;
  }
}

class AcrossMoment final : public search::AcrossMoment {
 public:
  AcrossMoment(PesState& s, const Context& c) : s_(s), c_(c) {}

  bool OurManHasKicked() override {
    event_ = Call<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(c_.match_ai + kEventsOfMatchAi), 0);
    if (At<int32_t>(event_) != kKickEvent) return false;
    kicker_ = Call<uint32_t>(s_, pes_fn_140A62EA0, c_.match_ai, At<uint64_t>(event_ + kEventKicker));
    return kicker_ < pes::shape::kPlayers && int(kicker_ >= kTeamSize) == c_.side;
  }
  int FramesSinceTheKick() override {
    return int32_t(At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchFrame) - At<uint32_t>(event_ + kEventFrame));
  }
  float FramesASecond() override { return Call<float>(s_, pes_fn_141E532D0); }
  search::Spot PlayedTo() override {
    if (!to_read_) {
      Call(s_, pes_fn_140A6CBD0, event_ + kEventTarget, pes::shape::AddressOf(to_));
      analysis_ = At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi);
      to_read_ = true;
    }
    return {to_.x, to_.z};
  }
  search::Spot Ball() override { return {At<float>(analysis_ + kAnalysisBall), At<float>(analysis_ + kAnalysisBall + 8)}; }
  float Heading_deg() override {
    if (!heading_read_) {
      heading_ = At<float>(Call<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side) + kTeamHeading);
      heading_read_ = true;
    }
    return heading_;
  }
  float BearingOf_rad(float x, float z) override { return Call<float>(s_, pes_fn_140A92D40, x, z); }
  float Difference_deg(float one, float other) override { return Call<float>(s_, pes_fn_14043A0A0, one, other); }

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
  bool MayRunAtAll() override { return Call<bool>(s_, pes_fn_140593430, c_.match_ai, c_.team, man_, kMayRunCheck); }
  bool IsAmongThoseWhoMayRun() override { return (At<int32_t>(c_.team + kTeamMayRun) >> slot_) & 1; }
  bool OrderLetsHimRun() override {
    const uint32_t order = At<uint32_t>(c_.team + kTeamOrders + 4 * slot_);
    return Call<bool>(s_, pes_fn_140A40000, order, kSecondLine, man_, a_.team_arg);
  }
  int RoleNumberNow() override { return At<int32_t>(Call<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side) + kTeamRolesNow + 4 * slot_); }
  bool RolesThreeAndFourStay() override { return a_.held != 0; }
  bool IsHeldBack() override { return Call<bool>(s_, pes_fn_140611BD0, a_.ctx_at, man_); }
  bool HasPlayingStyle(int style) override {
    const uint64_t styles = Call<uint64_t>(s_, pes_fn_140A489D0, Main(), c_.side);
    return Call<bool>(s_, pes_fn_140A64030, man_, style, styles, c_.team);
  }
  search::Spot Place() override {
    if (!body_) body_ = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
    return {At<float>(body_ + kBodyPlace), At<float>(body_ + kBodyPlace + 8)};
  }
  float Forward() override { return float(int8_t(a_.forward)); }
  float EndOfPitch() override { return At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchFar); }
  bool Past(float line, float along, float slack) override { return Call<bool>(s_, pes_fn_140A4C720, line, along, a_.forward, slack); }
  bool BehindTheBall(float slack) override { return Call<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, man_, slack); }
  float TowardGoal_deg() override { return Call<float>(s_, pes_fn_140439F90, a_.analysis, a_.forward, man_); }
  int Rank() override {
    return At<uint8_t>(Call<uint64_t>(s_, pes_fn_140A714E0, a_.analysis, uint32_t(a_.forward)) + man_ + kRanksOfMen);
  }
  float OwnLine() override { return a_.own_line; }
  bool TakesTheRun() override { return Call<bool>(s_, pes_fn_14060D4D0, c_.match_ai, man_, a_.run + kRunAcrossSpot); }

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
  const Context& c = At<Context>(ctx_at);
  const search::Numbers numbers;
  s.gpr[RAX] = 0;
  AcrossMoment moment(s, c);
  if (!search::IsPlayedAcross(moment, numbers)) return;
  AcrossSide side{};
  side.ctx_at = ctx_at;
  side.team_arg = team_arg;
  side.run = run;
  side.forward = At<uint8_t>(c.team + kTeamForward);
  side.end = At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchFar);
  side.analysis = At<uint64_t>(c.match_ai + kAnalysisOfMatchAi);
  side.list = Call<uint64_t>(s, pes_fn_140A714E0, side.analysis, uint32_t(side.forward));
  side.held = Call<uint8_t>(s, pes_fn_140611C20, ctx_at);
  side.own_line = At<float>(side.analysis + kAnalysisOwnLine + kAnalysisLineBytes * int64_t(c.side));
  for (int place = 0; place < kTeamSize; ++place) {
    const uint32_t man = NearestTheGoal(side.list, c.side, place);
    if (man >= pes::shape::kPlayers) continue;
    AcrossMan he(s, c, side, man, moment.Kicker());
    if (!search::ComesInFromTheFarSide(he, moment, numbers)) continue;
    At<uint32_t>(run + kRunAcrossMan) = man;
    At<uint32_t>(mask) |= 1u << NumberInTeam(man);
    s.gpr[RAX] = 1;
    return;
  }
}

class BeyondMoment final : public search::BeyondMoment {
 public:
  BeyondMoment(PesState& s, const Context& c) : s_(s), c_(c) {}

  bool ThereIsAManOnTheBall() override {
    carrier_ = Call<uint32_t>(s_, pes_fn_140A627E0, c_.match_ai, 0);
    return carrier_ < pes::shape::kPlayers;
  }
  float BallHeight() override {
    return At<float>(Call<uint64_t>(s_, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall)) + 4);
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
    facing_ = At<float>(Call<uint64_t>(s_, pes_fn_140A48A10, Main(), carrier_) + kBodyFacing);
    float out[4] = {};
    const uint64_t body = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), carrier_);
    pointing_ = At<float>(Call<uint64_t>(s_, pes_fn_1404AB8E0, body, pes::shape::AddressOf(out)));
    heading_ = At<float>(Call<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side) + kTeamHeading);
    around_ = At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi) + kAnalysisAroundMen + kAroundBytes * (int64_t(int32_t(carrier_)) + 7);
  }
  float CarrierFacing_deg() override { return facing_; }
  float CarrierPointing_deg() override { return pointing_; }
  float Heading_deg() override { return heading_; }
  float Difference_deg(float one, float other) override { return Call<float>(s_, pes_fn_14043A0A0, one, other); }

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
  bool AnswersTheFlag() override { return Call<bool>(s_, pes_fn_1405A4830, c_.match_ai, man_, 0, 1); }
  bool BehindTheBall(float slack) override { return Call<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, man_, slack); }
  search::Spot Place() override {
    const uint64_t body = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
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

  bool MayRunAtAll() override { return Call<bool>(s_, pes_fn_140593430, c_.match_ai, c_.team, man_, kMayRunCheck); }
  bool IsAmongThoseWhoMayRun() override { return (At<int32_t>(c_.team + kTeamMayRun) >> slot_) & 1; }
  bool OrderLetsHimRun() override {
    const uint32_t order = At<uint32_t>(c_.team + kTeamOrders + 4 * slot_);
    return Call<bool>(s_, pes_fn_140A40000, order, kSecondLine, man_, team_arg_);
  }
  int RoleNumberNow() override { return At<int32_t>(Call<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side) + kTeamRolesNow + 4 * slot_); }
  bool RolesThreeAndFourStay() override { return held_ != 0; }
  bool IsHeldBack() override { return Call<bool>(s_, pes_fn_140611BD0, ctx_at_, man_); }
  bool HasPlayingStyle(int style) override {
    const uint64_t styles = Call<uint64_t>(s_, pes_fn_140A489D0, Main(), c_.side);
    return Call<bool>(s_, pes_fn_140A64030, man_, style, styles, c_.team);
  }
  float X() override {
    if (!body_) body_ = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
    return At<float>(body_ + kBodyPlace);
  }
  bool Past(float line, float along, float slack) override {
    return Call<bool>(s_, pes_fn_140A4C720, line, along, moment_.forward_byte(), slack);
  }
  bool BehindTheBall(float slack) override { return Call<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, man_, slack); }
  float FromCarrier_m2() override { return Call<float>(s_, pes_fn_14044E020, moment_.Around(), man_); }
  float FromCarrier_deg() override {
    return Call<float>(s_, pes_fn_140439FE0, At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi), moment_.Carrier(), man_);
  }
  bool HasAMateBeside(const search::Numbers& numbers) override {
    const uint64_t list = Call<uint64_t>(s_, pes_fn_140507740, At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi), man_);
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
  const Context& c = At<Context>(ctx_at);
  const search::Numbers numbers;
  s.gpr[RAX] = 0;
  BeyondMoment moment(s, c);
  if (!search::RunBeyondIsOn(moment, numbers)) return;
  const uint8_t held = Call<uint8_t>(s, pes_fn_140611C20, ctx_at);
  pes::Vec3 spot{};
  int refused = 0;
  for (int place = 0; place < kTeamSize; ++place) {
    const uint32_t man = NearestTheGoal(moment.Around(), c.side, place);
    if (man >= pes::shape::kPlayers) continue;
    BeyondMan he(s, ctx_at, c, moment, man, team_arg, held);
    if (!search::MayRunBeyond(he, moment, numbers)) continue;
    if (!Call<bool>(s, pes_fn_14060CFF0, ctx_at, team_arg, man)) continue;
    if (!Call<bool>(s, pes_fn_14060D960, ctx_at, man, pes::shape::AddressOf(spot))) {
      if (++refused >= numbers.beyond_most_refused) return;
      continue;
    }
    At<uint32_t>(run + kRunBeyondMan) = man;
    At<uint32_t>(mask) |= 1u << NumberInTeam(man);
    At<pes::Vec3>(run + kRunAcrossSpot) = spot;
    s.gpr[RAX] = 1;
    return;
  }
}

}  // namespace

PES_REPLACE_ANSWERS(140611140, BeyondSearch, 1, {s.gpr[RCX] + kRunBeyondMan, 4}, {s.gpr[RCX] + kRunAcrossSpot, 12}, {s.gpr[R9], 4})
PES_REPLACE_ANSWERS(140610A30, AcrossSearch, 1, {s.gpr[RCX] + kRunAcrossMan, 4}, {s.gpr[RCX] + kRunAcrossSpot, 12}, {s.gpr[R9], 4})
PES_REPLACE_ANSWERS(1406121E0, WideSearch, 1, {s.gpr[RCX] + kRunWideMan, 4}, {s.gpr[R9], 4})
PES_REPLACE_ANSWERS(14060F9F0, SetUpSearch, 4)
