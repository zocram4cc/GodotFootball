// Where PES's judge looks for an offside to punish: reads what offside.hpp asks for out of PES's match. Everything here knows PES's calling
// convention and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-duels-fouls.md 5, pes-re-offside.md.
#include <algorithm>
#include <cmath>
#include <iterator>

#include "../ball_flight/pes_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "offside.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(140A3E190) X(140A62EA0) X(140A627E0) X(140A62690) X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(141E532D0) X(141E532E0)          \
  X(140439E50) X(140458740) X(140A6C6D0) X(140A75740) X(140A907C0) X(140A90D80)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::offside;
using pes::At;
using pes::Call;
using pes::ball_flight::BallTrack;
using pes::ball_flight::Vec3;

enum { RAX = 0, RCX = 1 };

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
  return std::abs(v.x) <= At<float>(field + kFieldHalfLength) && std::abs(v.z) <= At<float>(field + kFieldHalfWidth);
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

// (judge) -> the player's number, 255 for nobody
void Offside(PesState& s) {
  const int player = ManToPunish(s, Judge(s.gpr[RCX]));
  s.gpr[RAX] = uint32_t(player);
}

}  // namespace

PES_REPLACE_ANSWERS(1405B6490, Offside, 4)
