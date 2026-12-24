// Where PES's judge looks for a dive, once a tick while no foul is pending: reads what dive.hpp asks for out of PES's match. Everything here knows
// PES's calling convention and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-duels-fouls.md 2.8.
#include <cmath>

#include "../pending_foul.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "dive.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(140A3F570) X(140A627E0) X(140A3E190) X(140A62EA0) X(140A48910) X(140A48A10) X(140A48A30) X(140A72E70) X(140A6E300) X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::dive;
using pes::At;
using pes::Call;
using pes::Position;

enum { RCX = 1 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainSettings = 0x2C0, kMainPractice = 0x400, kMainField = 0x2AA8;
constexpr uint64_t kPracticeOnline = 0x00, kPracticeKind = 0x08;  // INF; kind 0 of it knows no fouls of this sort
constexpr uint64_t kJudgeTeams = 0x3B8, kJudgeRecord = 0x3C0, kJudgeBytes = 0x3C0, kRecordBytes = 0xD10;
constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsBallEvents = 0xE0, kEventPlayer = 0x04, kTeamAttacks = 0x254;
constexpr uint64_t kAnalysisNeighbours = 0x22E4C, kNeighboursOfAMan = 200, kNeighboursOfASide = 0x58;  // {player, distance}, nearest first
constexpr uint64_t kMotionPosition = 0x55C;
constexpr uint64_t kBodyAction = 0x01, kBodyFalls = 0x03, kBodyClip = 0x1A, kBodyClipContact = 0x1C, kBodyContactPoint = 0x64;
constexpr int kActionSlide = 11, kActionSlideOn = 12, kActionTackle = 13, kActionDive = 15, kActionSave56 = 56, kActionSave61 = 61;
constexpr uint32_t kFieldOwnBox = 1 << 10, kFieldTheirBox = 1 << 11;  // of 0x140A72E70's answer
constexpr int kTeamSize = 11, kPlayers = 2 * kTeamSize, kNobody = 255, kYellow = 3, kPlainFoul = 1;

uint64_t Main() { return At<uint64_t>(kMatchMain); }
bool IsPlayer(int number) { return number >= 0 && number < kPlayers; }
uint64_t Body(PesState& s, int player) { return Call<uint64_t>(s, pes_fn_140A48910, Main(), player); }
const Position& PositionOf(PesState& s, int player) { return At<Position>(Call<uint64_t>(s, pes_fn_140A48A10, Main(), player) + kMotionPosition); }

float Distance(const Position& a, const Position& b) {
  const float x = a.x - b.x, z = a.z - b.z;
  return std::sqrt(z * z + x * x);
}

bool IsJudged(PesState& s) {
  const uint64_t practice = At<uint64_t>(Main() + kMainPractice);
  if (practice && At<uint8_t>(practice + kPracticeOnline) && !At<uint32_t>(practice + kPracticeKind)) return false;
  return !Call<bool>(s, pes_fn_140A3F570, At<uint64_t>(Main() + kMainSettings));  // no cards in this match
}

Challenge ChallengeOf(uint64_t body) {
  switch (At<int8_t>(body + kBodyAction)) {
    case kActionSlide: case kActionSlideOn: return Challenge::kSlide;
    case kActionTackle: return Challenge::kStandingTackle;
    case kActionSave56: case kActionSave61: return Challenge::kKeeperSaves;
    default: return Challenge::kNone;
  }
}

// (judge)
void LookForADive(PesState& s) {
  const uint64_t judge = s.gpr[RCX], teams = At<uint64_t>(At<uint64_t>(judge + kJudgeTeams));
  if (!IsJudged(s)) return;
  int man = Call<int32_t>(s, pes_fn_140A627E0, teams, 0);  // he who has the ball, or had it last
  if (!IsPlayer(man)) {
    const uint64_t event = Call<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(teams + kTeamsBallEvents), 0);
    man = Call<int32_t>(s, pes_fn_140A62EA0, teams, At<uint64_t>(event + kEventPlayer));
  }
  if (!IsPlayer(man)) return;
  const uint64_t body = Body(s, man);
  if (At<int8_t>(body + kBodyAction) != kActionDive) return;
  const int side = man >= kTeamSize;
  const int opponent = At<int32_t>(At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisNeighbours + man * kNeighboursOfAMan + !side * kNeighboursOfASide);
  if (!IsPlayer(opponent)) return;

  const Position& at = PositionOf(s, man);
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  const int8_t attacks = At<int8_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamAttacks);
  const uint32_t where = Call<uint32_t>(s, pes_fn_140A72E70, field, at.x, at.z, reinterpret_cast<uint64_t>(&attacks));
  if (where & kFieldOwnBox) return;

  const uint64_t his = Body(s, opponent);
  const bool falls_oddly = Call<bool>(s, pes_fn_140A6E300, int(At<int8_t>(body + kBodyFalls)));  // INF
  const NearestOpponent nearest = {.challenge = falls_oddly ? Challenge::kNone : ChallengeOf(his),
                                   .from_diver_m = Distance(PositionOf(s, opponent), at),
                                   .foot_from_diver_m = Distance(At<Position>(his + kBodyContactPoint), at),
                                   .clip = At<uint16_t>(his + kBodyClip),
                                   .clip_contact = At<uint16_t>(his + kBodyClipContact),
                                   .ticks_per_second = Call<uint32_t>(s, pes_fn_141E532E0)};
  if (!WasBroughtDown(nearest))
    return pes::KeepFoul(s, judge, {.fouler = man, .victim = kNobody, .restart = pes::kFreeKick, .kind = pes::kSimulation, .level = kYellow, .spot = at});
  const bool penalty = where & kFieldTheirBox;
  pes::KeepFoul(s, judge, {.fouler = opponent, .victim = man, .restart = penalty ? pes::kPenalty : pes::kFreeKick, .kind = pes::kDirectFoul, .level = kPlainFoul,
                      .spot = penalty ? pes::PenaltyMark(field, at.x) : at, .on_a_diver = true});
}

}  // namespace

PES_REPLACE(1405B83B0, LookForADive, {s.gpr[RCX], kJudgeBytes}, {pes::At<uint64_t>(s.gpr[RCX] + kJudgeRecord), kRecordBytes})
