// Where PES draws the offside line, marks who is beyond it, and where its judge punishes one of them: reads what line.hpp and offside.hpp ask for
// out of PES's match. Everything here knows PES's calling
// convention and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-duels-fouls.md 5, pes-re-offside.md.
#include <algorithm>
#include <cmath>
#include <iterator>

#include "../ball_flight/pes_memory.hpp"
#include "../pending_foul.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "line.hpp"
#include "offside.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(140A3E190) X(140A62EA0) X(140A627E0) X(140A62690) X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(141E532D0) X(141E532E0)          \
  X(140439E50) X(140458740) X(140A6C6D0) X(140A75740) X(140A907C0) X(140A90D80) X(140A53F90) X(140A60300) X(140A62F20) X(140A629C0) X(140A6C270)          \
  X(140A6C360) X(140A60530) X(140A7BEE0) X(140A57800)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::offside;
using pes::At;
using pes::Call;
using pes::ball_flight::BallTrack;
using pes::ball_flight::Vec3;

enum { RCX = 1 };

constexpr uint64_t kMatchMain = 0x1436F3DC8;
constexpr uint64_t kMainBall = 0x40, kMainMatch = 0x270, kMainSettings = 0x2C0, kMainPractice = 0x400, kMainField = 0x2AA8;
constexpr uint64_t kMatchPlay = 0x116C, kMatchFrame = 0x1198, kMatchOnPitch = 0x1748;
constexpr int kInPlay = 1;
constexpr uint64_t kSettingsOffsideOn = 0x6E;                    // a byte a side
constexpr uint64_t kPracticeOnline = 0x00, kPracticeKind = 0x08;  // INF; kind 0 of it knows no offside
constexpr uint64_t kFieldHalfLength = 0x00, kFieldHalfWidth = 0x04;
constexpr uint64_t kBallHeading = 0x2944;  // degrees

constexpr uint64_t kJudgeTeams = 0x3B8, kTeamsAnalysis = 0x18, kTeamsBallEvents = 0xE0;
constexpr uint64_t kEventKind = 0x00, kEventPlayer = 0x04, kEventFrame = 0x10;
constexpr uint32_t kDeadEventKinds[] = {5, 10, 13, 14};  // PES's numbers; INF: the ball is no longer played after these
constexpr uint64_t kTeamManForTheBall = 0x78;

constexpr uint64_t kAnalysisNearest = 0x2470C, kAnalysisSoonest = 0x24840, kAnalysisPassedTo = 0x2483C, kAnalysisOffside = 0x253C4;
constexpr int kPunishable = 3, kDegrees = 4;  // how far beyond the line: 0 far, 1, 2 under a metre; 3 is level, and onside

constexpr uint64_t kInfoUnknown20 = 0x20, kInfoTarget = 0x1414;  // PlayerInfo; +0x20 INF: he cannot play the ball now
constexpr uint64_t kMotionPosition = 0x55C, kMotionAim = 0x5D0;
constexpr int kKeeperComesOut = 62;
constexpr float kSlowest_mPerS = 0.6944444179534912f;  // PES's motion never reports less: 2.5 km/h

constexpr uint64_t kBodyAction = 0x01, kBodyClip = 0x1A, kBodyClipEnd = 0x22;
constexpr int8_t kSaves[] = {56, 57, 58, 60, 61};
constexpr int8_t kPlayingTheBall[] = {4, 5, 7, 8, 9, 10, 18};  // INF, from the kicks 8, 9 and 10 among them
constexpr int kSaveStep_frames = 2;

constexpr int kTeamSize = 11, kPlayers = 2 * kTeamSize, kNobody = 255;

// One of PES's two lists of both sides' men, the first to the ball first.
struct Ranking {
  struct Man {
    int32_t number;
    float value;
  };
  Man man[2][kTeamSize];
  uint8_t unknown_B0[2];
  uint8_t place[kPlayers];  // where a player stands in his side's

  float Of(int player) const { return man[player >= kTeamSize][place[player]].value; }
};
static_assert(offsetof(Ranking, place) == 0xB2);

uint64_t Main() { return At<uint64_t>(kMatchMain); }
uint64_t Match() { return At<uint64_t>(Main() + kMainMatch); }
bool IsPlayer(int number) { return number >= 0 && number < kPlayers; }
Point Flat(const Vec3& v) { return {v.x, v.z}; }
uint64_t AddressOf(const auto& v) { return reinterpret_cast<uint64_t>(&v); }
bool Among(const auto& numbers, auto n) { return std::find(std::begin(numbers), std::end(numbers), n) != std::end(numbers); }

struct Judge {
  uint64_t teams, analysis;
  explicit Judge(uint64_t at) : teams(At<uint64_t>(At<uint64_t>(at + kJudgeTeams))), analysis(At<uint64_t>(teams + kTeamsAnalysis)) {}

  const Ranking& Nearest() const { return At<Ranking>(analysis + kAnalysisNearest); }  // squared metres to the ball
  const Ranking& Soonest() const { return At<Ranking>(analysis + kAnalysisSoonest); }  // logic frames to it
  bool IsOffside(int player, int degree) const {
    return At<uint32_t[2][kDegrees]>(analysis + kAnalysisOffside)[player >= kTeamSize][degree] >> player & 1;
  }
  bool IsOffside(int player) const {
    for (int degree = 0; degree < kPunishable; ++degree)
      if (IsOffside(player, degree)) return true;
    return false;
  }
  float DistanceFromBall(int player) const { return std::sqrt(Nearest().Of(player)); }
};

const BallTrack& Ball() { return At<BallTrack>(At<uint64_t>(Main() + kMainBall)); }
uint64_t NewestEvent(PesState& s, const Judge& judge) { return Call<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(judge.teams + kTeamsBallEvents), 0); }
int BallOwner(PesState& s, const Judge& judge) { return Call<int32_t>(s, pes_fn_140A627E0, judge.teams, 0); }
int Goalkeeper(PesState& s, const Judge& judge, int side) { return Call<int32_t>(s, pes_fn_140A62690, judge.teams, side); }
uint64_t Motion(PesState& s, int player) { return Call<uint64_t>(s, pes_fn_140A48A10, Main(), player); }
uint64_t Info(PesState& s, int player) { return Call<uint64_t>(s, pes_fn_140A489F0, Main(), player); }
uint64_t Body(PesState& s, int player) { return Call<uint64_t>(s, pes_fn_140A48910, Main(), player); }

float Bearing(PesState& s, const Vec3& from, const Vec3& to) {
  float bearing;
  Call(s, pes_fn_140439E50, AddressOf(bearing), AddressOf(from), AddressOf(to));
  return bearing;
}

// Where PES's running gets a man in so many frames, at his speed of now.
struct Runner {
  uint64_t motion;
  Vec3 from;
  float speed;
  Runner(PesState& s, int player) : motion(Motion(s, player)), from(At<Vec3>(motion + kMotionPosition)) {
    Vec3 v;
    Call(s, pes_fn_140A6C6D0, motion, AddressOf(v), kSlowest_mPerS / Call<float>(s, pes_fn_141E532D0));
    speed = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
  }
  Vec3 After(PesState& s, int frames) const {
    Vec3 to;
    Call(s, pes_fn_140A75740, motion, AddressOf(to), frames, AddressOf(from), speed, 0);
    return to;
  }
};

bool WaysCross(PesState& s, const Vec3& a, const Vec3& a_to, const Vec3& b, const Vec3& b_to) {
  Vec3 where;
  return Call<bool>(s, pes_fn_140A90D80, AddressOf(where), AddressOf(a), AddressOf(a_to), AddressOf(b), AddressOf(b_to));
}

bool PassesWithin(PesState& s, const Vec3& from, const Vec3& to, const Vec3& of, float radius_m) {
  float enters, leaves;
  return Call<int32_t>(s, pes_fn_140A907C0, AddressOf(enters), AddressOf(leaves), AddressOf(from), AddressOf(to), AddressOf(of), radius_m) > 0;
}

bool IsOnThePitch(const Vec3& v) {
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  return !(std::abs(v.x) > At<float>(field + kFieldHalfLength)) && !(std::abs(v.z) > At<float>(field + kFieldHalfWidth));
}

// Whether the ball meets the save, or the man's way or the keeper's, before the save's clip ends or the ball leaves the pitch.
bool SaveMeetsTheBall(PesState& s, const Runner& keeper, const Runner& man, int frames) {
  const BallTrack& ball = Ball();
  const Vec3& now = ball.sample[0].position;
  for (; frames < pes::ball_flight::kTrackSteps; frames += kSaveStep_frames) {
    const Vec3 keeper_to = keeper.After(s, frames), man_to = man.After(s, frames);
    const Vec3& ball_to = ball.sample[frames].position;
    if (!IsOnThePitch(ball_to)) return false;
    if (PassesWithin(s, now, ball_to, keeper_to, kKeepersReach_m)) return true;
    if (WaysCross(s, keeper.from, keeper_to, now, ball_to) || WaysCross(s, man.from, man_to, now, ball_to)) return true;
  }
  return true;
}

bool DisturbsTheKeeper(PesState& s, const Judge& judge, int player) {
  const int number = Goalkeeper(s, judge, player < kTeamSize);
  if (!IsPlayer(number)) return false;
  const uint64_t body = Body(s, number);
  if (!Among(kSaves, At<int8_t>(body + kBodyAction))) return false;
  const uint64_t ball = At<uint64_t>(Main() + kMainBall);
  const Vec3 now = Ball().sample[0].position, keeper_at = At<Vec3>(Motion(s, number) + kMotionPosition);
  if (SaveIsOver(Flat(now), Flat(keeper_at), At<float>(ball + kBallHeading), Bearing(s, now, keeper_at))) return false;
  const int clip_left = std::max<int16_t>(0, int16_t(At<uint16_t>(body + kBodyClipEnd) - At<uint16_t>(body + kBodyClip)));
  const Runner keeper(s, number), man(s, player);
  return SaveMeetsTheBall(s, keeper, man, clip_left) &&
         StandsInHisSight(Flat(man.from), Flat(keeper.from), Bearing(s, keeper.from, man.from), Bearing(s, keeper.from, now));
}

// The first of his mates on the soonest list who is not offside himself; nobody when the list ends before.
int FirstOnsideMate(const Judge& judge, int player) {
  const auto& side = judge.Soonest().man[player >= kTeamSize];
  for (int i = 1; i < kTeamSize; ++i) {
    const int mate = side[i].number;
    if (!IsPlayer(mate) || !At<uint8_t>(Match() + kMatchOnPitch + mate)) return kNobody;
    if (!judge.IsOffside(mate)) return mate;
  }
  return kNobody;
}

// Frames until the other side's first man is at the ball; a keeper who stays on his line does not count, the next one does.
float RivalsFrames(PesState& s, const Judge& judge, int side) {
  const auto& theirs = judge.Soonest().man[side];
  const int first = theirs[0].number;
  const bool keeper_stays = first == Goalkeeper(s, judge, side) && At<int32_t>(Motion(s, first) + kMotionAim) != kKeeperComesOut;
  return theirs[keeper_stays].value;
}

bool GoesForTheBall(PesState& s, const Judge& judge, int player) {
  const int side = player >= kTeamSize;
  const int sent = At<int32_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamManForTheBall);
  const BallTrack& ball = Ball();
  const float height = ball.sample[0].position.y, distance = judge.DistanceFromBall(player);
  if (player != sent && FarFromTheBall(distance, height)) return false;
  if (judge.Soonest().man[side][0].number != player) return false;
  const int mate = FirstOnsideMate(judge, player);
  if (mate == kNobody || LeavesItToAMate(judge.DistanceFromBall(mate), distance)) return false;

  const uint64_t motion = Motion(s, player);
  const float heading = Call<float>(s, pes_fn_140458740, motion, kSlowest_mPerS / Call<float>(s, pes_fn_141E532D0));
  if (!RunsWhereHeIsSent(heading, Bearing(s, At<Vec3>(motion + kMotionPosition), At<Vec3>(Info(s, player) + kInfoTarget)))) return false;

  if (player != sent) {
    if (IsInTheAir(height)) return false;
    if (IsPlayer(sent) && (At<uint32_t>(Info(s, sent) + kInfoUnknown20) || Among(kPlayingTheBall, At<int8_t>(Body(s, sent) + kBodyAction)))) return false;
  }
  if (IsHighBall(ball.crest.y) && ball.closed != 1) return WinsHighBall(judge.Soonest().Of(player), RivalsFrames(s, judge, !side), player == sent);
  return WinsLowBall(distance, std::sqrt(judge.Nearest().man[!side][0].value));
}

bool TakesPart(PesState& s, const Judge& judge, int player) {
  if (At<int32_t>(Match() + kMatchPlay) != kInPlay) return false;
  const uint64_t event = NewestEvent(s, judge);
  if (Call<int32_t>(s, pes_fn_140A62EA0, judge.teams, At<uint64_t>(event + kEventPlayer)) == player) return true;  // he played it
  const int owner = BallOwner(s, judge);
  if (IsPlayer(owner) && owner != player) return false;
  if (Among(kDeadEventKinds, At<uint32_t>(event + kEventKind))) return false;
  if (DisturbsTheKeeper(s, judge, player)) return true;
  const uint32_t since = At<uint32_t>(Match() + kMatchFrame) - At<uint32_t>(event + kEventFrame);
  return since > Call<uint32_t>(s, pes_fn_141E532E0) / 2 && GoesForTheBall(s, judge, player);
}

// Whether anybody is about to play the ball. If nobody is known to, there is no offside to look for.
bool SomebodyPlays(PesState& s, const Judge& judge) {
  if (IsPlayer(BallOwner(s, judge)) || IsPlayer(At<int32_t>(judge.analysis + kAnalysisPassedTo))) return true;
  const Ranking& nearest = judge.Nearest();
  return IsPlayer((nearest.man[1][0].value > nearest.man[0][0].value ? nearest.man[0] : nearest.man[1])[0].number);
}

bool IsCalledAgainst(int side) {
  const uint64_t practice = At<uint64_t>(Main() + kMainPractice);
  if (practice && At<uint8_t>(practice + kPracticeOnline) && !At<uint32_t>(practice + kPracticeKind)) return false;
  return At<uint8_t>(At<uint64_t>(Main() + kMainSettings) + kSettingsOffsideOn + side) != 0;
}

int ManToPunish(PesState& s, const Judge& judge) {
  if (!SomebodyPlays(s, judge)) return kNobody;
  int found = kNobody;
  for (int side = 0; side < 2; ++side) {
    if (!IsCalledAgainst(side)) continue;
    for (int degree = 0; degree < kPunishable; ++degree) {
      for (int player = side * kTeamSize; player < (side + 1) * kTeamSize; ++player)
        if (judge.IsOffside(player, degree) && TakesPart(s, judge, player)) {
          found = player;
          break;
        }
      if (found != kNobody) break;  // PES's: once one of the home side is found, only the away side's farthest can take his place
    }
  }
  return found;
}

uint64_t OffsideSnapshot(uint64_t analysis) { return analysis + 0x254FC; }

void KeepOffside(PesState& s, uint64_t at, const Judge& judge, int player) {
  constexpr uint64_t kAnalysisOffsideFrame = 0x253BC, kAnalysisOffsideLine = 0x254EC;
  constexpr int kPlain = 1;
  const int side = player >= kTeamSize;
  int degree = 0;
  while (degree < kDegrees && !judge.IsOffside(player, degree)) ++degree;
  const pes::WhenOffside when = {.frame = At<uint32_t>(judge.analysis + kAnalysisOffsideFrame + 4 * side), .moment = OffsideSnapshot(judge.analysis),
                                 .line = At<float>(judge.analysis + kAnalysisOffsideLine + 4 * side), .degree = degree};
  const Vec3 spot = At<Vec3>(Motion(s, player) + kMotionPosition);
  pes::KeepFoul(s, at, {.fouler = player, .victim = kNobody, .restart = pes::kFreeKick, .kind = pes::kOffsideFoul, .level = kPlain,
                        .spot = {spot.x, spot.y, spot.z}, .offside = &when});
}

// (judge), once a tick: finds an offside to punish, or drops the one that waits when the other side has the ball safely (INF).
void CallOffside(PesState& s) {
  constexpr uint64_t kJudgePending = 0x08, kJudgeHold = 0x10, kJudgeFoul = 0x14;
  const uint64_t at = s.gpr[RCX];
  const Judge judge(at);
  if (!At<uint8_t>(at + kJudgePending)) {
    if (const int player = ManToPunish(s, judge); player != kNobody) KeepOffside(s, at, judge, player);
    return;
  }
  const int32_t anybody = kNobody;
  if (At<pes::PendingFoul>(at + kJudgeFoul).kind == pes::kOffsideFoul && Call<bool>(s, pes_fn_140A53F90, judge.teams, AddressOf(anybody)))
    At<uint32_t>(at + kJudgeHold) = 0, At<uint8_t>(at + kJudgePending) = 0;
}

// --- PES's analysis of the match: the line every tick, the marks at every ball event.

struct Analysis {
  uint64_t context, results;
  explicit Analysis(uint64_t at) : context(At<uint64_t>(at + 0x08)), results(At<uint64_t>(at + 0x508)) {}
  uint64_t Match() const { return At<uint64_t>(context); }
  uint64_t Field() const { return At<uint64_t>(context + 0x10); }
  uint64_t Ball() const { return At<uint64_t>(context + 0x20); }
  uint64_t Events() const { return At<uint64_t>(context + 0x38); }
  uint64_t Motion(int player) const { return At<uint64_t>(context + 0x40 + 8 * player); }
  uint64_t Body(int player) const { return At<uint64_t>(context + 0x1A0 + 8 * player); }
  uint64_t Squad(int side) const { return At<uint64_t>(context + 0x250 + 8 * side); }
  uint64_t Team(int side) const { return At<uint64_t>(context + 0x260 + 8 * side); }
  float Forward(int side) const { return At<int8_t>(Team(side) + 0x254); }
  bool IsOnThePitch(int player) const { return uint32_t(player) <= 21 && At<uint8_t>(Match() + kMatchOnPitch + player) != 0; }
  float& Line(int side) const { return At<float>(results + 0x44 + 0x14 * side); }
};
constexpr uint64_t kResultsLines = 0x44, kResultsMarks = 0x253BC;

struct Marks {
  uint32_t frame[2];
  uint32_t beyond[2][kDegrees];  // a bit a player
  Vec3 foremost[2][kTeamSize];
  float line[2];
};
static_assert(offsetof(Marks, beyond) == 0x08 && offsetof(Marks, foremost) == 0x28 && offsetof(Marks, line) == 0x130);

struct Figure {
  BodyPoint point[11];
  Figure(PesState& s, uint64_t motion, uint64_t body) {
    constexpr uint64_t kTrunk[] = {0xC4, 0x70}, kUpperArms[] = {0x94, 0xA0}, kLowerArms[] = {0x7C, 0x88};  // INF: which is which
    int n = 0;
    const auto add = [&](Part part, uint64_t address) { point[n++] = {part, At<Place>(address)}; };
    const auto tip = [&](Part part, void (*of)(PesState&), int which) {
      Place at;
      Call(s, of, body, AddressOf(at), which);
      point[n++] = {part, at};
    };
    add(Part::kFeet, motion + kMotionPosition);
    for (const uint64_t p : kTrunk) add(Part::kTrunk, body + p);
    for (const uint64_t p : kUpperArms) add(Part::kArm, body + p);
    for (const int which : {0, 1}) tip(Part::kToe, pes_fn_140A6C270, which);
    for (const int which : {0, 1}) tip(Part::kHand, pes_fn_140A6C360, which);
    for (const uint64_t p : kLowerArms) add(Part::kArm, body + p);
  }
};

bool Defends(const Analysis& analysis, int player) {
  constexpr uint8_t kAway = 88;  // INF: PES's number for a man who is off the pitch
  const uint64_t body = analysis.Body(player);
  if (!analysis.IsOnThePitch(player) || At<uint8_t>(body + 0x01) == kAway) return false;
  return At<uint8_t>(body + 0x03) != kAway || !(std::abs(At<Vec3>(analysis.Motion(player) + kMotionPosition).z) > At<float>(analysis.Field() + kFieldHalfWidth));
}

// (analysis)
void DrawTheLines(PesState& s) {
  const Analysis analysis(s.gpr[RCX]);
  const float half_length = At<float>(analysis.Field() + kFieldHalfLength), ball_x = At<float>(Call<uint64_t>(s, pes_fn_140A57800, analysis.Ball()));
  for (const int side : {0, 1}) {
    const float forward = analysis.Forward(side);
    float hindmost[kTeamSize];
    size_t men = 0;
    for (int player = side * kTeamSize; player < (side + 1) * kTeamSize; ++player)
      if (Defends(analysis, player)) hindmost[men++] = Hindmost(Figure(s, analysis.Motion(player), analysis.Body(player)).point, forward);
    analysis.Line(side) = forward ? OffsideLine({hindmost, men}, half_length, ball_x, forward) : 0;
  }
}

constexpr uint32_t kEventsOfARestart[] = {1, 2, 3, 4};  // kick-off, throw-in, goal kick, corner: nobody is offside from them
constexpr uint32_t kOutOfPlayEvent = 14, kPlayedOnPurpose[] = {1, 2, 3, 4, 5, 6, 7, 8, 11, 12, 16};

// Whether this ball event decides anew who is offside.
bool DecidesAnew(PesState& s, const Analysis& analysis, uint64_t event, const Marks& marks) {
  constexpr uint64_t kMatchRestart = 0x1554, kEventVariant = 0x1C, kFieldOwnBoxLine = 0x18, kTeamHolds = 0x4BD4;
  constexpr uint32_t kEvent16 = 16, kLooseBalls[] = {10, 13};  // INF: a keeper's hands, a deflection
  if (At<int32_t>(analysis.Match() + kMatchPlay) != kInPlay && Among(kEventsOfARestart, At<uint32_t>(analysis.Match() + kMatchRestart))) return false;
  const uint32_t kind = At<uint32_t>(event);
  const uint64_t who = event + kEventPlayer;
  if (!Call<bool>(s, pes_fn_140A60530, who) || (kind == kEvent16 && At<int32_t>(event + kEventVariant) == 2) || kind == kOutOfPlayEvent) return false;
  const int side = At<int32_t>(who), place = Call<int32_t>(s, pes_fn_140A629C0, analysis.Squad(side), At<uint64_t>(who));
  const int player = side * kTeamSize + place;
  const bool holds = At<int32_t>(analysis.Team(side) + kTeamHolds + (place < kTeamSize ? 4 * place : 0)) != 0;  // INF
  if (!holds && Among(kLooseBalls, kind) &&
      analysis.Forward(side) * At<float>(analysis.Motion(player) + kMotionPosition) < -At<float>(analysis.Field() + kFieldOwnBoxLine))
    return false;
  constexpr int kBits = 32;  // PES tests some bit even for a man who is no longer on the pitch
  for (int degree = 0; degree < kPunishable; ++degree)
    if (marks.beyond[side][degree] >> (player % kBits) & 1) return false;  // an offside man played it: that is for the judge
  return true;
}

// Marks the mates of the man who touched the ball last.
void MeasureAttackers(PesState& s, const Analysis& analysis, Marks& marks) {
  constexpr uint64_t kEventsLastPlayer = 0x180700;
  const uint64_t who = At<uint64_t>(analysis.Events() + kEventsLastPlayer);
  const int side = int32_t(who);
  if (side > 1) return;
  const float forward = analysis.Forward(side), line = analysis.Line(!side);
  if (!forward) return;
  for (int place = 0; place < kTeamSize; ++place) {
    const int player = side * kTeamSize + place;
    const uint64_t he = Call<uint64_t>(s, pes_fn_140A62F20, analysis.Squad(side), player);
    if (Call<bool>(s, pes_fn_140A60300, AddressOf(he), AddressOf(who)) || !analysis.IsOnThePitch(player)) continue;
    const Attacker man = MeasureAttacker(Figure(s, analysis.Motion(player), analysis.Body(player)).point, line, forward);
    if (man.degree != kOnside) marks.beyond[side][man.degree] |= 1u << player;
    marks.foremost[side][place] = {man.foremost.x, man.foremost.y, man.foremost.z};
  }
  marks.line[side] = line;
}

// (analysis), at every ball event
void MarkOffside(PesState& s) {
  if (!At<uint64_t>(At<uint64_t>(s.gpr[RCX] + 0x08)) || !At<uint64_t>(s.gpr[RCX] + 0x508)) return;  // no match yet
  const Analysis analysis(s.gpr[RCX]);
  Marks& marks = At<Marks>(analysis.results + kResultsMarks);
  const uint64_t event = Call<uint64_t>(s, pes_fn_140A3E190, analysis.Events(), 0);
  if (!DecidesAnew(s, analysis, event, marks)) return;
  const int side = At<int32_t>(event + kEventPlayer);
  std::fill_n(marks.beyond[side], kDegrees, 0);
  if (Among(kPlayedOnPurpose, At<uint32_t>(event))) std::fill_n(marks.beyond[!side], kDegrees, 0);

  MeasureAttackers(s, analysis, marks);
  if (marks.beyond[side][kFar] || marks.beyond[side][pes::offside::kBeyond] || marks.beyond[side][kTight])
    Call(s, pes_fn_140A7BEE0, analysis.results + 0x25378, analysis.Ball(), analysis.Match(), analysis.context + 0x250, analysis.context + 0x40,
         analysis.context + 0xF0, analysis.context + 0x1A0, analysis.context + 0x260);  // the moment, for the replay
  marks.frame[side] = At<uint32_t>(analysis.Match() + kMatchFrame);
}

constexpr uint64_t kJudgeBytes = 0x3C0, kJudgeRecord = 0x3C0, kRecordBytes = 0xD10, kSnapshotBytes = 996;
uint64_t ResultsOf(uint64_t analysis) { return At<uint64_t>(analysis + 0x508); }

}  // namespace

PES_REPLACE(14050DF20, CallOffside, {s.gpr[RCX], kJudgeBytes}, {pes::At<uint64_t>(s.gpr[RCX] + kJudgeRecord), kRecordBytes})
PES_REPLACE(14045CF30, DrawTheLines, {ResultsOf(s.gpr[RCX]) + kResultsLines, 0x18})
PES_REPLACE(1404621D0, MarkOffside, {ResultsOf(s.gpr[RCX]) + kResultsMarks, sizeof(Marks)}, {OffsideSnapshot(ResultsOf(s.gpr[RCX])), kSnapshotBytes})
