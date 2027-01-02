// The tick of PES's judge: a pending foul, the advantage, the whistle, the ball out of play. Reads what advantage.hpp asks for out of PES's match. Everything here knows PES's calling
// convention and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-duels-fouls.md 3.
#include <algorithm>
#include <cmath>

#include "../angles.hpp"
#include "../pending_foul.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "advantage.hpp"
#include "chance.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(14050CD70) X(140A489D0) X(140A3AF90) X(140A73E20) X(140A48A30) X(140A62780) X(140439E50) X(140A6E3F0) X(141E532D0) X(140A81B70) X(140A81B30) X(140A3E190) X(140A48910) X(140A6E0F0)          \
  X(140A60530) X(140A48A10) X(140A57800) X(140A6CBD0) X(140A6A3B0) X(14050E110) X(14050E020) X(14050E320) X(14050EC90) X(14050B2D0)          \
  X(14050B0E0) X(1405B89F0) X(14050DF20) X(140A627E0) X(140A62EA0) X(140A489F0) X(141E532E0) X(14050A9D0) X(1414DAB90) X(140A6CF70)        \
  X(140456EA0) X(140A92D40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::referee;
using pes::At;
using pes::Call;
using pes::CallFromPesFrame;

enum { RCX = 1, RSP = 4 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainBall = 0x40, kMainMatch = 0x270, kMainShootOut = 0x310, kMainField = 0x2AA8;
constexpr uint64_t kMatchPeriod = 0x1168, kMatchFrame = 0x1198, kMatchOnPitch = 0x1748;
constexpr int kPeriodShootOut = 9;
constexpr uint64_t kFieldHalfLength = 0x00, kFieldHalfGoal = 0x08, kFieldGoalHeight = 0x0C;
constexpr uint64_t kBallCrossedAt = 0x27B8, kBallState = 0x2920;  // x where it went over the goal line
constexpr int kBallState4 = 4;
constexpr uint64_t kJudgeHoldLeft = 0x10, kJudgeFouler = 0x14, kJudgeVictim = 0x18, kJudgeFoulKind = 0x28, kJudgeDiver = 0x48, kJudgeTeams = 0x3B8;
constexpr uint64_t kJudgeBytes = 0x3C0;
constexpr uint64_t kJudgePending = 0x08, kJudgeAdvantage = 0x0C;  // is there one; logic frames the advantage still lasts
constexpr uint64_t kJudgeFoul = 0x14, kJudgeWavedOn = 0x58;       // two records of a foul: the pending one, and the one the advantage is for
constexpr uint64_t kFoulFouler = 0x00, kFoulVictim = 0x04, kFoulKind = 0x14, kFoulOffsideDegree = 0x3C;
constexpr uint64_t kJudgeUnknownA0 = 0xA0;                        // INF: a player, 255 for nobody
constexpr uint64_t kJudgeOthersHaveIt = 0xC4, kJudgeBallOut = 0xCC;
constexpr uint64_t kRecordCalledBack = 0x50;
constexpr uint64_t kAnalysisSpares = 0x251F8;                     // two bytes: a goalkeeper has the ball safe (INF)
constexpr uint64_t kTeamAttacks = 0x254, kTeamManForTheBall = 0x78;
constexpr uint64_t kInfoState = 0x20, kEventFrame = 0x10;
constexpr int kAiShoots = 10, kInfoState25 = 25;
// The match's record: the whistle and the moments PES keeps for its replays.
constexpr uint64_t kJudgeRecord = 0x3C0;
constexpr uint64_t kRecordBytes = 0xD10;
// What a whistle writes besides, by PES's own functions: a word of its packer's, and a flag of the mode's controller.
constexpr uint64_t kPackersWord = 0x15B42757C, kModeController = 0x143704E38, kControllerWhistle = 0x82;
constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsBallEvents = 0xE0, kAnalysisBallExpected = 0x2482C;
constexpr uint64_t kTeamPlaceKinds = 0x4C00;
constexpr int kGoalkeeper = 0, kVictimState3 = 3;  // INF: he holds the ball
constexpr uint64_t kEventPlayer = 0x04, kEventBall = 0x50;  // his side first
constexpr uint64_t kAiState = 1;
constexpr uint8_t kAiState17 = 17;
constexpr uint64_t kMotionX = 0x55C, kMotionZ = 0x564;
constexpr int kTeamSize = 11, kPlayers = 2 * kTeamSize, kNobody = 255;

uint64_t Main() { return At<uint64_t>(kMatchMain); }
bool IsPlayer(int number) { return number >= 0 && number < kPlayers; }
int SideOf(int number) { return IsPlayer(number) && number >= kTeamSize; }
Point PointAt(uint64_t vector) { return {At<float>(vector), At<float>(vector + 8)}; }

// A yellow card PES keeps for the next stoppage when a foul is waved on.
struct LateCard {
  uint8_t waits;
  int32_t fouler, victim;
  int32_t foulers_pad, victims_pad;
  uint32_t moment;  // of the replay
  uint32_t frame;
};
constexpr uint64_t kJudgeLateCard = 0xA8;
static_assert(sizeof(LateCard) == 0x1C);

struct Judge {
  uint64_t at;
  int Fouler() const { return At<int32_t>(at + kJudgeFouler); }
  int Victim() const { return At<int32_t>(at + kJudgeVictim); }
  int FoulKindNumber() const { return At<int32_t>(at + kJudgeFoulKind); }
  uint64_t Teams() const { return At<uint64_t>(at + kJudgeTeams); }
};

void ForgetLateCard(const Judge& judge) {
  LateCard& card = At<LateCard>(judge.at + kJudgeLateCard);
  card.waits = 0, card.fouler = card.victim = 255;
  card.foulers_pad = card.victims_pad = 24, card.moment = card.frame = 0;
}

bool OnTheGoalkeeper(PesState& s, const Judge& judge) {
  const int side = !SideOf(judge.Fouler()), place = IsPlayer(judge.Victim()) ? judge.Victim() % kTeamSize : 0;
  const uint64_t squad = Call<uint64_t>(s, pes_fn_140A489D0, Main(), side);
  const uint64_t man = Call<uint64_t>(s, pes_fn_140A3AF90, squad, judge.Victim());
  if (At<int32_t>(Call<uint64_t>(s, pes_fn_140A73E20, man)) != kVictimState3) return false;
  return At<int32_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamPlaceKinds + 4 * place) == kGoalkeeper;
}

// --- Has the fouled side a chance?

uint64_t Team(PesState& s, int side) { return Call<uint64_t>(s, pes_fn_140A48A30, Main(), side); }
bool IsOnThePitch(int player) { return At<uint8_t>(At<uint64_t>(Main() + kMainMatch) + kMatchOnPitch + player) != 0; }
int Action(PesState& s, int player) { return At<int8_t>(Call<uint64_t>(s, pes_fn_140A48910, Main(), player) + kAiState); }
uint64_t Motion(PesState& s, int player) { return Call<uint64_t>(s, pes_fn_140A48A10, Main(), player); }
int ManOnTheBall(PesState& s, uint64_t teams) { return Call<int32_t>(s, pes_fn_140A627E0, teams, 0); }
// Who is on the ball, or else the one PES sends for it.
int ManWithTheBall(PesState& s, uint64_t teams, uint64_t team) {
  const int owner = ManOnTheBall(s, teams);
  return IsPlayer(owner) ? owner : At<int32_t>(team + kTeamManForTheBall);
}

struct Vec3 {
  float x = 0, y = 0, z = 0;
};
Vec3 InAMoment(PesState& s, int player, float seconds) {
  constexpr uint64_t kMotionSpeed = 0x574;
  constexpr float kRounding = 0.5f;
  const float frames = float(int64_t(Call<float>(s, pes_fn_141E532D0) * seconds + kRounding));
  const uint64_t motion = Motion(s, player);
  const Vec3 &at = At<Vec3>(motion + kMotionX), &speed = At<Vec3>(motion + kMotionSpeed);
  return {frames * speed.x + at.x, frames * speed.y + at.y, frames * speed.z + at.z};
}
float Bearing(PesState& s, const Vec3& from, const Vec3& to) {
  float bearing;
  Call(s, pes_fn_140439E50, reinterpret_cast<uint64_t>(&bearing), reinterpret_cast<uint64_t>(&from), reinterpret_cast<uint64_t>(&to));
  return bearing;
}

// PES's 0x14050F0D0, which asks for the side's team and the man with the ball itself.
Numbers CountInFront(PesState& s, uint64_t teams, int side, Point ball) {
  constexpr int kUnableA = 0x11, kUnableB = 0x57;  // INF: he is falling, or lies
  const uint64_t team = Team(s, side);
  const float forward = float(At<int8_t>(team + kTeamAttacks));
  const int man = ManWithTheBall(s, teams, team);
  Numbers count;
  for (int player = 0; player < kPlayers; ++player) {
    // PES leaves out the goalkeepers' place, and looks both sides up in the fouled side's formation.
    if (!IsOnThePitch(player) || At<int32_t>(team + kTeamPlaceKinds + 4 * (player % kTeamSize)) == kGoalkeeper) continue;
    const uint64_t motion = Motion(s, player);
    const Vec3& at = At<Vec3>(motion + kMotionX);
    const bool is_ours = SideOf(player) == side;
    if (is_ours ? !CountsAsAttacker({at.x, at.z}, ball, forward, player == man) : !CountsAsDefender({at.x, at.z}, ball, forward)) continue;
    const int action = Action(s, player);
    if (action == kUnableA || action == kUnableB) continue;
    ++(is_ours ? count.attackers : count.defenders);
    if (is_ours || !IsPlayer(man)) continue;
    if (!(at.x * forward > At<float>(Motion(s, man) + kMotionX) * forward)) continue;
    Vec3 goal;
    Call(s, pes_fn_140A62780, reinterpret_cast<uint64_t>(&goal), teams, !side);
    const Vec3 from = InAMoment(s, man, kSeenAhead_s);
    const float to_him = Bearing(s, from, at), to_goal = Bearing(s, from, goal);
    if (StandsInTheWay(to_him, to_goal) && Call<bool>(s, pes_fn_140A6E3F0, action)) ++count.in_the_way;
  }
  return count;
}

bool IsLaneFree(PesState& s, uint64_t teams, int side, int man, float forward, const Vec3& ball, bool already_waved_on) {
  constexpr uint64_t kAnalysisNeighbours = 0x22E4C, kNeighboursOfAMan = 200, kNeighboursOfASide = 0x58, kTeamHeading = 0x250;
  constexpr int kUnable[] = {0x11, 0x14, 0x50, 0x52, 0x57};
  constexpr float kTurn = 6.28318548f, kDegrees = 57.2957764f;
  struct Neighbour {
    int32_t player;
    float squared_distance;
  };
  // PES asks both and uses neither.
  Call<float>(s, pes_fn_141E532D0);
  Motion(s, man);
  const uint64_t team = Team(s, side);
  const float half_length = At<float>(At<uint64_t>(Main() + kMainField) + kFieldHalfLength);
  const Vec3 goal = {forward == 1 ? half_length : -half_length, 0, 0};
  const bool is_near = IsNearGoal({ball.x, ball.z}, goal.x);
  float heading = At<float>(team + kTeamHeading);
  if (is_near) {
    heading = 0;
    if (!(ball.z == 0 && goal.x == ball.x)) {
      heading = Call<float>(s, pes_fn_140A92D40, goal.x - ball.x, 0.0f - ball.z);
      if (0 > heading) heading += kTurn;
      heading *= kDegrees;
    }
  }
  heading = pes::Wrapped(heading);
  const int32_t own_side = side;
  const int other = Call<int32_t>(s, pes_fn_140456EA0, reinterpret_cast<uint64_t>(&own_side));
  const auto* opponents = &At<Neighbour>(At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisNeighbours + man * kNeighboursOfAMan + other * kNeighboursOfASide);
  bool is_free = true;  // PES looks on after the first in the way
  for (int nth = 0; nth < kTeamSize; ++nth) {
    const auto [player, squared_distance] = opponents[nth];
    if (!IsPlayer(player) || !IsOnThePitch(player)) continue;
    if (squared_distance > LaneLooksAt_m(already_waved_on) * LaneLooksAt_m(already_waved_on)) break;
    const Vec3 he = InAMoment(s, player, kDefenderSeenAhead_s);
    const float to_him = Bearing(s, ball, he);
    if (std::ranges::find(kUnable, Action(s, player)) != std::end(kUnable)) continue;
    if (pes::AngleBetween(to_him, heading) < LaneHalfAngle(is_near)) is_free = false;
  }
  return is_free;
}

bool HasAChance(PesState& s, uint64_t judges_teams, int side, bool clear, bool already_waved_on) {
  constexpr uint64_t kAnalysisOffsideLine = 0x44, kAnalysisLineBytes = 0x14, kTeamAttackRuns = 0xB6E0, kFieldBoxLine = 0x18, kFieldBoxHalfWidth = 0x1C;
  const uint64_t teams = At<uint64_t>(judges_teams), analysis = At<uint64_t>(teams + kTeamsAnalysis), team = Team(s, side), field = At<uint64_t>(Main() + kMainField);
  const float forward = float(At<int8_t>(team + kTeamAttacks));
  const Vec3& ball = At<Vec3>(analysis + kAnalysisBallExpected);
  const Place place = {.ball = {ball.x, ball.z}, .forward = forward, .offside_line = At<float>(analysis + kAnalysisOffsideLine + !side * kAnalysisLineBytes),
                       .box_line = At<float>(field + kFieldBoxLine), .box_half_width = At<float>(field + kFieldBoxHalfWidth)};
  if (!At<uint8_t>(team + kTeamAttackRuns) && IsTooFarBack(place)) return false;  // INF: an attack the team has planned

  Look look = {.count = CountInFront(s, teams, side, place.ball)};
  const int man = ManWithTheBall(s, teams, team);
  look.has_man = IsPlayer(man);
  // PES looks down the lane before it knows whether it will matter.
  look.is_lane_free = look.has_man && IsLaneFree(s, teams, side, man, forward, ball, already_waved_on);
  if (!look.count.attackers && !look.count.defenders && look.has_man) {
    look.count = CountInFront(s, teams, side, PointAt(Motion(s, man) + kMotionX));
    if (!look.count.attackers && !look.count.defenders) return false;
    look.is_up_front = true;
  }
  look.is_up_front = look.is_up_front || IsUpFront(place);
  if (IsOpen(look)) return true;
  if (!AreFewEnough(look, clear, already_waved_on)) return false;
  const uint64_t event = Call<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(teams + kTeamsBallEvents), 0);
  const Touch touch = KindOfTouch(At<uint32_t>(event));
  bool nobody_or_ours = false;
  if (touch == Touch::kDribble) {
    const int owner = ManOnTheBall(s, teams);
    nobody_or_ours = !IsPlayer(owner) || SideOf(owner) == side;
  }
  return HasTheBall(touch, At<int32_t>(event + kEventPlayer) == side, nobody_or_ours);
}

// The man of a side who goes for the ball: the one PES sends, or else the nearest who can. An offside one only when asked for.
int ManForTheBall(PesState& s, uint64_t judges_teams, int side, bool may_be_offside) {
  constexpr uint64_t kAnalysisNearest = 0x2470C, kAnalysisOffside = 0x253C4, kRankingOfASide = 0x58, kTeamHolds = 0x4BD4, kMotionCommand = 0x5D0;
  constexpr int kCanGo[] = {3, 4, 5, 18, 20, 22, 24, 52, 62};  // INF: what he is about to do leaves him free
  constexpr int kUnableA = 0x11, kUnableB = 0x57, kDegrees = 3;
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(judges_teams) + kTeamsAnalysis), team = Team(s, side);
  const auto is_offside = [&](int player) {
    for (int degree = 0; degree < kDegrees; ++degree)
      if (At<uint32_t>(analysis + kAnalysisOffside + 0x10 * SideOf(player) + 4 * degree) >> player & 1) return true;
    return false;
  };
  if (const int sent = At<int32_t>(team + kTeamManForTheBall); IsPlayer(sent) && (may_be_offside || !is_offside(sent))) return sent;
  for (int nth = 0; nth < kTeamSize; ++nth) {
    const int player = At<int32_t>(analysis + kAnalysisNearest + side * kRankingOfASide + 8 * nth);
    if (!IsPlayer(player) || !IsOnThePitch(player) || (!may_be_offside && is_offside(player))) continue;
    const bool holds = At<int32_t>(team + kTeamHolds + 4 * (player % kTeamSize)) != 0;  // INF
    if (!holds && std::ranges::find(kCanGo, At<int32_t>(Motion(s, player) + kMotionCommand)) == std::end(kCanGo)) continue;
    if (const int action = Action(s, player); action != kUnableA && action != kUnableB) return player;
  }
  return kNobody;
}

// Whether the foul is mild enough for what play promises. A yellow card is kept for the next stoppage.
bool MildEnough(PesState& s, const Judge& judge, bool already_waved_on) {
  constexpr uint8_t kDown[] = {0x10, 0x11, 0x50, 0x52, 0x57};  // his action: staggering, falling and the like
  constexpr uint64_t kManCards = 0x00;  // INF
  pes::PendingFoul& foul = At<pes::PendingFoul>(judge.at + kJudgeFoul);
  const Severity severity = Severity(foul.level);
  const bool is_penalty = foul.restart == pes::kPenalty;
  // PES asks about the fouler's cards only for a yellow, about the victim only for less than that.
  bool is_booked = false, is_down = false;
  if (!is_penalty && severity == Severity::kYellow) {
    const uint64_t squad = Call<uint64_t>(s, pes_fn_140A489D0, Main(), SideOf(foul.fouler));
    const uint64_t man = Call<uint64_t>(s, pes_fn_140A3AF90, squad, foul.fouler);
    is_booked = At<uint8_t>(Call<uint64_t>(s, pes_fn_1414DAB90, man) + kManCards) != 0;
  } else if (!is_penalty && severity != Severity::kRed) {
    const uint8_t action = At<uint8_t>(Call<uint64_t>(s, pes_fn_140A48910, Main(), foul.victim) + kAiState);
    is_down = std::ranges::find(kDown, action) != std::end(kDown);
  }
  const Asks asks = WhatWavingOnTakes(severity, is_penalty, is_booked, is_down);
  if (asks == Asks::kNever || asks == Asks::kAnything) return asks == Asks::kAnything;
  if (!HasAChance(s, judge.Teams(), SideOf(foul.victim), asks == Asks::kClearChance, already_waved_on)) return false;
  if (severity == Severity::kYellow) {
    LateCard& card = At<LateCard>(judge.at + kJudgeLateCard);
    // Field by field: PES leaves the bytes between them as they are.
    card.waits = 1, card.fouler = foul.fouler, card.victim = foul.victim;
    card.foulers_pad = foul.foulers_pad, card.victims_pad = foul.victims_pad, card.frame = foul.frame;
    const uint64_t kept = Call<uint64_t>(s, pes_fn_140A81B70, pes::KeptMoments(judge.at), foul.moment);
    card.moment = kept ? Call<uint32_t>(s, pes_fn_140A81B30, pes::KeptMoments(judge.at), kept) : pes::KeepThisMoment(s, judge.at, pes_fn_140A81B30);
    if (!kept) foul.moment = card.moment;
  }
  return true;
}

Chase ChaseOf(PesState& s, const Judge& judge, int fouled, int fouling, uint64_t event) {
  const uint64_t him = Call<uint64_t>(s, pes_fn_140A48A10, Main(), fouled), other = Call<uint64_t>(s, pes_fn_140A48A10, Main(), fouling);
  const Point ball = PointAt(Call<uint64_t>(s, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall)));
  float touched[4] = {};
  Call(s, pes_fn_140A6CBD0, event + kEventBall, reinterpret_cast<uint64_t>(touched));
  return {.fouled = PointAt(him + kMotionX),
          .fouling = PointAt(other + kMotionX),
          .ball = ball,
          .ball_when_touched = {touched[0], touched[2]},
          .ball_expected = PointAt(At<uint64_t>(At<uint64_t>(judge.Teams()) + kTeamsAnalysis) + kAnalysisBallExpected)};
}

bool PlaysAdvantage(PesState& s, const Judge& judge) {
  const PendingFoul foul = {.kind = FoulKind(judge.FoulKindNumber()),
                            .hold = Call<uint16_t>(s, pes_fn_14050CD70, judge.at),
                            .hold_left = At<uint32_t>(judge.at + kJudgeHoldLeft),
                            .on_a_diver = At<uint8_t>(judge.at + kJudgeDiver) != 0};
  if (!MayWaveOn(foul)) return false;
  if (foul.kind == FoulKind::kDirect && OnTheGoalkeeper(s, judge)) return false;
  if (!MildEnough(s, judge, false)) return false;

  const uint64_t event = Call<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(At<uint64_t>(judge.Teams()) + kTeamsBallEvents), 0);
  const int side = SideOf(judge.Fouler());
  const int fouled = ManForTheBall(s, judge.Teams(), !side, false), fouling = ManForTheBall(s, judge.Teams(), side, false);
  if (!IsPlayer(fouled)) return false;
  if (!IsPlayer(fouling)) return true;
  const uint8_t ai_state = At<uint8_t>(Call<uint64_t>(s, pes_fn_140A48910, Main(), fouled) + kAiState);
  if (ai_state == kAiState17 || Call<bool>(s, pes_fn_140A6E0F0, int8_t(ai_state))) return false;  // he is in no state to use it

  const LastBallEvent last = KindOfBallEvent(At<uint32_t>(event));
  const bool theirs = last == LastBallEvent::kNeutral ||
                      (last == LastBallEvent::kPlayed && Call<bool>(s, pes_fn_140A60530, event + kEventPlayer) && At<int32_t>(event + kEventPlayer) != side);
  if (!theirs) {
    ForgetLateCard(judge);
    return false;
  }
  return FouledSideIsNearer(ChaseOf(s, judge, fouled, fouling, event));
}

uint64_t Match() { return At<uint64_t>(Main() + kMainMatch); }
uint64_t Ball() { return At<uint64_t>(Main() + kMainBall); }
float AttacksTowards(PesState& s, int side) { return At<int8_t>(Team(s, side) + kTeamAttacks); }
uint64_t NewestEvent(PesState& s, uint64_t teams) { return Call<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(teams + kTeamsBallEvents), 0); }

// A foul as the judge keeps it.
struct Foul {
  uint64_t at;
  int Side() const { return SideOf(At<int32_t>(at + kFoulFouler)); }
  int VictimsSide() const { return SideOf(At<int32_t>(at + kFoulVictim)); }
  FoulKind Kind() const { return FoulKind(At<int32_t>(at + kFoulKind)); }
};

// Whether the ball, left alone, goes into the goal this side attacks.
bool HeadsForGoal(PesState& s, int side) {
  constexpr int kSamples = 250;
  const float towards = AttacksTowards(s, side);
  const uint64_t field = At<uint64_t>(Main() + kMainField), ball = Ball();
  for (int tick = 0; tick < kSamples; ++tick) {
    // PES asks for the place anew for each of its numbers.
    const auto at = [&] { return At<Vec3>(Call<uint64_t>(s, pes_fn_140A6CF70, ball, tick)); };
    if (!(towards * at().x > At<float>(field + kFieldHalfLength))) continue;
    return std::abs(at().z) < At<float>(field + kFieldHalfGoal) && at().y < At<float>(field + kFieldGoalHeight);
  }
  return false;
}

bool Waits(PesState& s, const Judge& judge, const Foul& foul) {
  if (!WhistleMayWait(foul.Kind(), At<int32_t>(foul.at + kFoulOffsideDegree))) return false;
  const uint64_t match = Match(), teams = At<uint64_t>(judge.Teams()), event = NewestEvent(s, teams);
  if (IsStillSettling(At<uint32_t>(match + kMatchFrame) - At<uint32_t>(event + kEventFrame))) return true;
  const int side = !foul.Side();
  constexpr uint32_t kShot = 5;
  if (HeadsForGoal(s, side) || At<uint32_t>(event) == kShot) return true;
  int man = ManOnTheBall(s, teams);
  if (!IsPlayer(man)) man = At<int32_t>(Team(s, side) + kTeamManForTheBall);
  if (!IsPlayer(man)) return false;
  const uint64_t info = Call<uint64_t>(s, pes_fn_140A489F0, Main(), man), ai = Call<uint64_t>(s, pes_fn_140A48910, Main(), man);
  return At<uint8_t>(ai + kAiState) == kAiShoots || At<int32_t>(info + kInfoState) == kInfoState25;
}

bool KeeperHasIt(uint64_t teams, int owner, int side) {
  const uint64_t spares = At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisSpares;
  return At<int32_t>(Ball() + kBallState) == kBallState4 && (At<uint8_t>(spares) || At<uint8_t>(spares + 1)) && IsPlayer(owner) && SideOf(owner) == side;
}

float DistanceTo(Point p, uint64_t man) {
  const Point at = PointAt(man + kMotionX);
  const float x = at.x - p.x, z = at.z - p.z;
  return std::sqrt(z * z + x * x);
}

// Whether the advantage waved on is still one.
bool StillAnAdvantage(PesState& s, const Judge& judge, const Foul& foul) {
  const uint64_t teams = At<uint64_t>(judge.Teams());
  const int side = foul.Side(), owner = ManOnTheBall(s, teams);
  if (IsPlayer(owner) && SideOf(owner) == side) {
    At<uint8_t>(judge.at + kJudgeOthersHaveIt) = 1;
    return false;
  }
  if (KeeperHasIt(teams, owner, !side)) return true;
  if (!MildEnough(s, judge, true)) return false;
  const uint64_t event = NewestEvent(s, teams);
  const uint32_t number = At<uint32_t>(event);
  constexpr uint32_t kLastOfAPlayer = 7;
  if (Call<bool>(s, pes_fn_140A60530, event + kEventPlayer) && At<int32_t>(event + kEventPlayer) == side && number >= 1 && number <= kLastOfAPlayer) return false;
  const int fouled = ManForTheBall(s, judge.Teams(), !side, true), fouling = ManForTheBall(s, judge.Teams(), side, true);
  if (!IsPlayer(fouled)) return false;
  if (!IsPlayer(fouling)) return true;
  const uint64_t him = Call<uint64_t>(s, pes_fn_140A48A10, Main(), fouled), other = Call<uint64_t>(s, pes_fn_140A48A10, Main(), fouling);
  const Point ball = PointAt(Call<uint64_t>(s, pes_fn_140A57800, Ball())), expected = PointAt(At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisBallExpected);
  const Race race = {.fouled_to_ball = DistanceTo(ball, him),
                     .fouling_to_ball = DistanceTo(ball, other),
                     .fouled_to_expected = DistanceTo(expected, him),
                     .fouling_to_expected = DistanceTo(expected, other)};
  if (race.fouling_to_ball >= race.fouled_to_ball) return true;
  Team(s, !side);  // PES asks, and does not use it
  return !LooksAtTheRace(number) || !OtherSideWinsIt(race, At<uint32_t>(judge.at + kJudgeAdvantage));
}

struct Tick {
  PesState& s;
  Judge judge;
  uint64_t record = At<uint64_t>(judge.at + kJudgeRecord);
  Foul pending{judge.at + kJudgeFoul}, waved_on{judge.at + kJudgeWavedOn};
  uint8_t& is_pending = At<uint8_t>(judge.at + kJudgePending);
  uint32_t& advantage = At<uint32_t>(judge.at + kJudgeAdvantage);  // logic frames it still lasts
  uint32_t& hold = At<uint32_t>(judge.at + kJudgeHoldLeft);

  void Whistle(const Foul& foul) {
    CallFromPesFrame(s, pes_fn_14050EC90, judge.at, foul.at);
    At<uint8_t>(record + kRecordCalledBack) = foul.at == waved_on.at;
  }
  void Forget() { advantage = hold = 0, is_pending = 0; }

  // The ball went over a side's goal line; a goal for the fouled side beats the foul.
  void OverTheGoalLine() {
    if (const uint64_t shoot_out = At<uint64_t>(Main() + kMainShootOut); shoot_out && Match() && At<int32_t>(Match() + kMatchPeriod) == kPeriodShootOut) {
      if (const uint32_t side = CallFromPesFrame<uint32_t>(s, pes_fn_140A6A3B0, shoot_out); side < 2) CallFromPesFrame(s, pes_fn_14050E110, judge.at, side);
      return;
    }
    const auto attacked_by = [&](int side) {
      return AttacksTowards(s, side) * At<float>(Ball() + kBallCrossedAt) > At<float>(At<uint64_t>(Main() + kMainField) + kFieldHalfLength);
    };
    if (!advantage && !is_pending) return CallFromPesFrame(s, pes_fn_14050E110, judge.at, int(!attacked_by(0)));
    const bool was_waved_on = advantage != 0;  // kept: the whistle clears the advantage
    const Foul& foul = was_waved_on ? waved_on : pending;
    const int side = !foul.Side();
    if (attacked_by(side)) {
      CallFromPesFrame(s, pes_fn_14050E110, judge.at, side);
      return Forget();
    }
    Whistle(foul);
    if (!was_waved_on && pending.Kind() == FoulKind::kOffside) CallFromPesFrame(s, pes_fn_14050B2D0, judge.at);
  }

  void Out(void (*restart)(PesState&)) {
    if (advantage) Whistle(waved_on);
    else if (is_pending) Whistle(pending);
    else CallFromPesFrame(s, restart, judge.at);
  }

  void InPlay() {
    CallFromPesFrame(s, pes_fn_1405B89F0, judge.at);  // a dive
    CallFromPesFrame(s, pes_fn_14050DF20, judge.at);  // an offside
    bool just_waved_on = false;
    if (is_pending) {
      if (advantage) {  // another foul ends it
        advantage = hold = 0;
        is_pending = 1;
      } else if (PlaysAdvantage(s, judge)) {
        advantage = Call<uint32_t>(s, pes_fn_141E532E0) * kLasts_s;
        CallFromPesFrame(s, pes_fn_14050B0E0, waved_on.at, pending.at);
        hold = 0, is_pending = 0;
        just_waved_on = true;
      }
    }
    if (advantage) return Advantage(just_waved_on);
    if (!is_pending) return;
    const bool waits = Waits(s, judge, pending);  // PES asks at every tick, also while the whistle is held
    if (hold) --hold;
    if (hold || waits) return;
    Whistle(pending);
    if (!IsPlayer(At<int32_t>(judge.at + kJudgeUnknownA0))) MarkWhistled();
  }

  void MarkWhistled() { CallFromPesFrame(s, pes_fn_14050A9D0, record, 1); }

  void Advantage(bool just_waved_on) {
    const uint64_t teams = At<uint64_t>(judge.Teams());
    const int owner = ManOnTheBall(s, teams), side = !waved_on.Side();
    const uint64_t event = NewestEvent(s, teams);
    constexpr uint32_t kLastPlayed = 5;
    const bool just_played = At<uint32_t>(event) >= 1 && At<uint32_t>(event) <= kLastPlayed && At<uint32_t>(Match() + kMatchFrame) - At<uint32_t>(event + kEventFrame) == 1 &&
                             SideOf(Call<int32_t>(s, pes_fn_140A62EA0, teams, At<uint64_t>(event + kEventPlayer))) == side;
    const uint32_t ticks_per_second = just_played ? Call<uint32_t>(s, pes_fn_141E532E0) : 0;
    advantage = TimeLeft(advantage, ticks_per_second, IsPlayer(owner) && SideOf(owner) == waved_on.VictimsSide(), just_played);
    if (!StillAnAdvantage(s, judge, waved_on)) {
      if (Waits(s, judge, waved_on)) return;
      Whistle(waved_on);
      MarkWhistled();
    } else if (!just_waved_on) {
      ManOnTheBall(s, teams);  // PES asks twice, and goes by the second answer
      const int now = ManOnTheBall(s, teams);
      if (!advantage || KeeperHasIt(teams, now, side)) Forget();
    }
  }
};

// (judge)
void Update(PesState& s) {
  constexpr uint64_t kBelowTheReturnAddress = 0x38;  // three registers and 0x20 bytes: a goal's record keeps what lies on the stack (restart)
  Tick tick{s, {s.gpr[RCX]}};
  s.gpr[RSP] -= kBelowTheReturnAddress;
  uint32_t& ball_out = At<uint32_t>(tick.judge.at + kJudgeBallOut);
  enum { kGoalLine = 1, kBehindTheGoalLine = 2, kTouchLine = 3 };
  switch (ball_out) {
    case kGoalLine: tick.OverTheGoalLine(); break;
    case kBehindTheGoalLine: tick.Out(pes_fn_14050E020); break;
    case kTouchLine: tick.Out(pes_fn_14050E320); break;
    default: tick.InPlay();
  }
  s.gpr[RSP] += kBelowTheReturnAddress;
  ball_out = 0;
}

}  // namespace

PES_REPLACE(14050B490, Update, {s.gpr[RCX], kJudgeBytes}, {pes::At<uint64_t>(s.gpr[RCX] + kJudgeRecord), kRecordBytes},
            {kPackersWord, 4}, {pes::At<uint64_t>(kModeController) + kControllerWhistle, 1})
