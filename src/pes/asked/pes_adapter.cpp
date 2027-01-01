// The small questions nearly every rule asks: who has the ball, how fast, whose half, what the coach has ordered. Each is a line or two; the names say
// what they answer. README.md lists them by address.
#include <bit>
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"

#define PES_FUNCTIONS(X)                                                                                                                       \
  X(140A48A30) X(140A48A10) X(140A48910) X(140A489D0) X(140A489F0) X(1408C5030) X(140A4EE60) X(140A8F7C0) X(140A62610) X(140A603C0)            \
  X(140A602B0) X(140A532F0) X(140A3E150) X(140A6CC20) X(140A4C930) X(14124DAD0) X(140A3AF90) X(141B59E20) X(1408CB0B0) X(140A3E7D0)            \
  X(140A3B320) X(141E532D0) X(14046F260)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::StackRoom;
using namespace pes::touch;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint32_t kNobody = 255, kLastPlayer = 21;
constexpr int kSides = 2;
constexpr uint64_t kMotionVelocity = 0x574, kMotionPosition = 0x55C, kMotionFacing = 0x554, kMotionMode = 0x5B0;
constexpr uint64_t kBelow = 0x28;  // these functions call from so far below their caller

struct Place {
  float along, up, across;
};
uint64_t AddressOf(const auto& x) { return uint64_t(reinterpret_cast<uintptr_t>(&x)); }
uint64_t TheMatch() { return At<uint64_t>(At<uint64_t>(kMatchMain) + kMainMatch); }
uint64_t TheMain() { return At<uint64_t>(kMatchMain); }
int SideOfPlayer(int32_t player) { return player >= int32_t(kTeamSize); }
void AnswerFloat(PesState& s, float value) { s.xmm[0][0] = 0, s.xmm[0][1] = 0, s.set_x_f32(0, value); }
void AnswerYes(PesState& s, bool yes) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(yes); }

// --- the coach

// Is this instruction on for the side, and for this man? 255: for the whole side. Each side has four places for them. (the match's AI, side, instruction, man)
void IsInstructed(PesState& s) {
  constexpr int kInstructions = 17, kPlaces = 4;
  constexpr uint64_t kWhich = 0x25CF8, kWhom = 0x25D38, kOfASide = kPlaces * sizeof(int32_t);
  const int side = int32_t(s.gpr[RDX]), instruction = int32_t(s.gpr[R8]), man = int32_t(s.gpr[R9]);
  bool yes = false;
  if (instruction < kInstructions && side < kSides) {
    const uint64_t analysis = At<uint64_t>(s.gpr[RCX] + kTeamsAnalysis);
    for (int place = 0; place < kPlaces && !yes; ++place) {
      const int64_t at = int64_t(side) * int64_t(kOfASide) + place * 4;
      yes = At<int32_t>(analysis + at + kWhich) == instruction && At<int32_t>(analysis + at + kWhom) == man;
    }
  }
  AnswerYes(s, yes);
}
// One of seven tactics of the side's plan, asked with 3 (OPEN what 0x1408C5030 does with it). (the match's AI, side, tactic)
void HasTactic(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr int kTactics = 7;
  constexpr uint64_t kPlan = 0x8E08;
  const int side = int32_t(s.gpr[RDX]), tactic = int32_t(s.gpr[R8]);
  if (tactic >= kTactics || side >= kSides) {
    s.gpr[RAX] = 0;
    return;
  }
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, TheMain(), side);
  s.gpr[RAX] = CallFromPesFrame<uint8_t>(s, pes_fn_1408C5030, team + kPlan, tactic, 3);
}

// --- who

// The nearest man of that side to this man, or the n-th nearest. (the match's AI, side, man, n)
void NearestTo(PesState& s) {
  const int64_t side = int32_t(s.gpr[RDX]);
  const int32_t man = int32_t(s.gpr[R8]);
  const uint32_t nth = uint8_t(s.gpr[R9]);
  const uint64_t ranking = At<uint64_t>(s.gpr[RCX] + kTeamsAnalysis) + kAnalysisDistances + (man < int32_t(kPlayers) ? int64_t(man) * int64_t(kDistancesBytes) : 0);
  const bool in_range = side < kSides && nth < uint32_t(kTeamSize);
  s.gpr[RAX] = At<uint32_t>(ranking + (in_range ? (side * int64_t(kTeamSize) + nth) * 8 : 0));
}
// The man of that side nearest a place. (the match's AI, side, the place, a switch)
void NearestToPlace(PesState& s) {
  const StackRoom room(s, 0x38);
  const uint64_t ai = s.gpr[RCX];
  const int side = int32_t(s.gpr[RDX]);
  const Place at = At<Place>(s.gpr[R8]);
  const uint8_t with = uint8_t(s.gpr[R9]);
  s.gpr[RAX] = CallFromPesFrame<uint32_t>(s, pes_fn_140A4EE60, ai, side, at.along, at.across, with);
}
// The man on the ball now, or n touches ago; 255 for nobody. (the match's AI, how many back)
void ManOnTheBall(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr uint64_t kNow = 0x2601C;
  const uint64_t ai = s.gpr[RCX];
  const int back = int32_t(s.gpr[RDX]);
  if (back == 0) {
    s.gpr[RAX] = At<uint32_t>(At<uint64_t>(ai + kTeamsAnalysis) + kNow);
    return;
  }
  struct {
    int32_t side, man;
  } who{};
  CallFromPesFrame(s, pes_fn_140A3E7D0, At<uint64_t>(ai + kTeamsEvents), AddressOf(who), back);
  uint32_t found = kNobody;
  if (who.side < kSides)
    if (const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, TheMain(), who.side)) found = CallFromPesFrame<uint32_t>(s, pes_fn_140A3B320, team, who.man);
  s.gpr[RAX] = found;
}
uint32_t GoalkeeperOf(PesState& s, int side) {
  const uint64_t match = TheMatch(), team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, TheMain(), side);
  const uint32_t number = CallFromPesFrame<uint32_t>(s, pes_fn_140A62610, side, match, team);
  return number == kNobody ? kNobody : uint32_t(side * int(kTeamSize)) + number;
}
// (the match's AI, side)
void Goalkeeper(PesState& s) {
  const StackRoom room(s, 0x28);
  s.gpr[RAX] = GoalkeeperOf(s, int32_t(s.gpr[RDX]));
}
// (the match's AI, man)
void IsGoalkeeper(PesState& s) {
  const StackRoom room(s, 0x28);
  const uint32_t man = uint32_t(s.gpr[RDX]);
  AnswerYes(s, man <= kLastPlayer && GoalkeeperOf(s, SideOfPlayer(int32_t(man))) == man);
}

// --- a man

// How fast he is going, 0 to 4; anything else counts as 0. (the man's record)
void SpeedLevel(PesState& s) {
  constexpr uint64_t kLevel = 0x12A4;
  constexpr uint8_t kLevels = 5;
  const uint8_t level = At<uint8_t>(s.gpr[RCX] + kLevel);
  s.gpr[RAX] = level >= kLevels ? 0 : level;
}
// How wide he sees, degrees. (the man's record)
void ViewAngle(PesState& s) { AnswerFloat(s, At<float>(s.gpr[RCX] + 0x128)); }
// One byte of his card: an ability, his height ... (the match's AI, man, which)
void OfHisCard(PesState& s) {
  const StackRoom room(s, 0x28);
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const int64_t which = int32_t(s.gpr[R8]);
  if (man > kLastPlayer) return AnswerYes(s, false);
  const uint64_t card = CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, TheMain(), man));
  s.gpr[RAX] = At<uint8_t>(card + which);
}
uint64_t SheetOf(PesState& s, uint32_t man) {
  const uint64_t side = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, TheMain(), SideOfPlayer(int32_t(man)));
  return CallFromPesFrame<uint64_t>(s, pes_fn_141B59E20, CallFromPesFrame<uint64_t>(s, pes_fn_140A3AF90, side, man));
}
// Has he this skill? (the match's AI, man, the skill's number)
void HasSkill(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr uint64_t kSkills = 0x48;
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const int skill = int32_t(s.gpr[R8]);
  AnswerYes(s, man <= kLastPlayer && (At<uint64_t>(SheetOf(s, man) + kSkills) >> (skill & 63) & 1) != 0);
}
// Does he play in this style, in the position he has now? (the match's AI, man, the style)
void PlaysInStyle(PesState& s) {
  const StackRoom room(s, 0x28);
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const int style = int32_t(s.gpr[R8]);
  if (man > kLastPlayer) return AnswerYes(s, false);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, TheMain(), SideOfPlayer(int32_t(man)));
  const uint64_t sheet = SheetOf(s, man);
  const int position = At<int32_t>(team + kTeamPlaceKinds + 4 * (man % kTeamSize));
  AnswerYes(s, CallFromPesFrame<uint8_t>(s, pes_fn_1408CB0B0, sheet + 8, style, position) != 0);
}
// Is he in one of the motions of a man who is down or otherwise out of it (INF)? (the match's AI, man)
void IsDown(PesState& s) {
  const StackRoom room(s, 0x28);
  const int motion = At<int8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, TheMain(), uint32_t(s.gpr[RDX])) + 1);
  constexpr int kOne = 87, kTwo = 17, kFirstOfFour = 0x50, kThree = 15;
  AnswerYes(s, motion == kOne || motion == kTwo || unsigned(motion - kFirstOfFour) <= 3 || motion == kThree);
}
// How he moves, metres a tick. A man who stands (mode 1), or is slower than `stands_below` in mode 5, has the way he faces instead, that fast.
// (his motion, room for the answer, stands_below) -> the same room
void VelocityOrFacing(PesState& s) {
  constexpr int kStands = 1, kMayStand = 5;
  const uint64_t motion = s.gpr[RCX], out = s.gpr[RDX];
  const float stands_below = s.x_f32(2);
  Place v = At<Place>(motion + kMotionVelocity);
  const int mode = At<int32_t>(motion + kMotionMode);
  if (mode == kStands || (mode == kMayStand && stands_below * stands_below > v.across * v.across + v.along * v.along)) {
    v = {};
    CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(v), motion + kMotionFacing, stands_below);
  }
  At<Place>(out) = v;
  s.gpr[RAX] = out;
}

// --- where

// Is this farther up than that by more than `margin`, for a side that attacks this way? (from, to, the way as +1 or -1, margin)
void IsFartherUp(PesState& s) {
  const float way = float(int8_t(s.gpr[R8]));
  s.gpr[RAX] = way * s.x_f32(1) > (way * s.x_f32(3) + s.x_f32(0)) * way;
}
// (the match's AI, man)
void IsInHisOwnHalf(PesState& s) {
  const uint64_t ai = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  StackRoom room(s, 0x28);
  const uint64_t motion = man <= kLastPlayer ? CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, TheMain(), man) : 0;
  if (!motion) return AnswerYes(s, false);
  AnswerYes(s, room.JumpTo<bool>(pes_fn_140A4C930, ai, man, At<float>(motion + kMotionPosition)));
}
// The lane a place lies in: 0 the middle, 1 and 2 the wings, as the side that attacks this way sees them. (the match's AI, the place, the way)
void LaneOf(PesState& s) {
  constexpr float kThird = 3, kWider_m = 2;
  const float across = At<Place>(s.gpr[RDX]).across;
  if (At<float>(At<uint64_t>(TheMain() + kMainField) + 4) / kThird + kWider_m > std::fabs(across)) {
    s.gpr[RAX] = 0;
    return;
  }
  s.gpr[RAX] = (0.0f > across ? -1.0f : 1.0f) == float(int8_t(s.gpr[R8])) ? 2 : 1;
}
// From a man to the goal his side defends, by the analysis's list: squared, or in metres. (the analysis, the way his side attacks, man)
float SquaredToOwnGoal(PesState& s) {
  constexpr uint64_t kOfThePositiveWay = 0x228EC, kOfTheOther = 0x22AD4;
  const uint32_t man = uint32_t(s.gpr[R8]);
  if (man > kLastPlayer) return 0;
  const auto& list = At<Ranking>(s.gpr[RCX] + (uint8_t(s.gpr[RDX]) == 1 ? kOfThePositiveWay : kOfTheOther));
  return list.men[man >= uint32_t(kTeamSize)][list.place[man]].value;
}
void ToOwnGoalSquared(PesState& s) { AnswerFloat(s, SquaredToOwnGoal(s)); }
void ToOwnGoal(PesState& s) { AnswerFloat(s, std::sqrt(SquaredToOwnGoal(s))); }

// --- speeds and ways

// km/h as metres a tick.
void KmhPerTick(PesState& s) {
  const StackRoom room(s, 0x38);
  constexpr float kMetres = 1000, kSeconds = 3600;
  const float kmh = s.x_f32(0);
  AnswerFloat(s, kmh * kMetres / (CallFromPesFrame<float>(s, pes_fn_141E532D0) * kSeconds));
}
// A hundred metres in so many seconds, as metres a tick.
void HundredMetresPerTick(PesState& s) {
  const StackRoom room(s, 0x38);
  constexpr float kHundred_m = 100;
  const float seconds = s.x_f32(0);
  AnswerFloat(s, kHundred_m / (CallFromPesFrame<float>(s, pes_fn_141E532D0) * seconds));
}
// The bearing straight up the pitch against the way handed in: 90 for -1, else 270. (room for the answer, the way) -> the same room
void StraightUp(PesState& s) {
  constexpr float kTowardsPlus = 90, kTowardsMinus = 270;
  At<float>(s.gpr[RCX]) = uint8_t(s.gpr[RDX]) == 0xFF ? kTowardsPlus : kTowardsMinus;  // PES: the way -1 looks to 90
  s.gpr[RAX] = s.gpr[RCX];
}
// (a step, room for the answer) -> its bearing in the same room
void BearingOfStep(PesState& s) {
  const StackRoom room(s, 0x38);
  const Place step = At<Place>(s.gpr[RCX]);
  const uint64_t out = s.gpr[RDX];
  CallFromPesFrame(s, pes_fn_14046F260, out, 0.0f, 0.0f, step.along, step.across);
  s.gpr[RAX] = out;
}

// --- the match

// A free kick is being set up (INF: its first step). (the match's AI)
void IsAFreeKickComing(PesState& s) {
  constexpr int kFreeKick = 5, kFirstStep = 1;
  constexpr uint64_t kRestart = 0x1554, kSteps = 0x14BC;
  const uint64_t match = TheMatch();
  AnswerYes(s, At<int32_t>(match + kMatchPlay) != kGoesOn && At<int32_t>(match + kRestart) == kFreeKick &&
                   At<int32_t>(match + kSteps + 4 * int64_t(At<int32_t>(match + kMatchRestarts))) == kFirstStep);
}
// Ticks since play began again after a restart; -1 while it does not go on, or when the last such event is another. (the events, the match)
void TicksSinceTheRestart(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr int kRestarted = 5, kNoEvent = 55;
  constexpr uint64_t kDetail = 0x18;
  const uint64_t events = s.gpr[RCX], match = s.gpr[RDX];
  int32_t ticks = -1;
  if (At<int32_t>(match + kMatchPlay) == kGoesOn) {
    const uint64_t event = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E150, events, kRestarted, 0);
    if (At<int32_t>(event) != kNoEvent && At<int32_t>(event + kDetail) == 1) ticks = At<int32_t>(match + kMatchTicksPlayed);
  }
  s.gpr[RAX] = uint32_t(ticks);
}

// --- the analysis's lists

constexpr uint8_t kPositive = 1;
// (the analysis, a way along the pitch) -> bearings of all men from the goal at that end; the men by distance from it; and from the other one
void BearingsFromGoal(PesState& s) { s.gpr[RAX] = s.gpr[RCX] + (uint8_t(s.gpr[RDX]) == kPositive ? 0x22C64 : 0x22A7C); }
void ByDistanceToGoal(PesState& s) { s.gpr[RAX] = s.gpr[RCX] + (uint8_t(s.gpr[RDX]) == kPositive ? 0x22AD4 : 0x228EC); }
void ByDistanceToOwnGoal(PesState& s) { s.gpr[RAX] = s.gpr[RCX] + (uint8_t(s.gpr[RDX]) == kPositive ? 0x228EC : 0x22AD4); }
// How a mate is pressed: of the man himself for 255. (what the man on the ball sees of it, number)
void PressedEntry(PesState& s) {
  constexpr uint64_t kEntries = 0xCC, kEntryBytes = 368;
  int64_t number = int32_t(s.gpr[RDX]);
  if (number == int64_t(kNobody)) number = At<int32_t>(s.gpr[RCX]);
  s.gpr[RAX] = s.gpr[RCX] + kEntries + (number < int64_t(kTeamSize) ? number * int64_t(kEntryBytes) : 0);
}

}  // namespace

PES_REPLACE_ANSWERS(140A63950, IsInstructed, 1)
PES_REPLACE_ANSWERS(140A62180, HasTactic, 4)
PES_REPLACE_ANSWERS(140A4EDF0, NearestTo, 4)
PES_REPLACE_ANSWERS(140A4EE40, NearestToPlace, 4)
PES_REPLACE_ANSWERS(140A627E0, ManOnTheBall, 4)
PES_REPLACE_ANSWERS(140A62690, Goalkeeper, 4)
PES_REPLACE_ANSWERS(140A638C0, IsGoalkeeper, 1)
PES_REPLACE_ANSWERS(140A58320, SpeedLevel, 4)
PES_REPLACE_ANSWERS(140A58340, ViewAngle, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(14063D8A0, OfHisCard, 1)
PES_REPLACE_ANSWERS(14063E960, HasSkill, 1)
PES_REPLACE_ANSWERS(14063E890, PlaysInStyle, 1)
PES_REPLACE_ANSWERS(140A53460, IsDown, 1)


PES_REPLACE_ANSWERS(140A4C720, IsFartherUp, 1)
PES_REPLACE_ANSWERS(140A4C8E0, IsInHisOwnHalf, 1)
PES_REPLACE_ANSWERS(140A4D2C0, LaneOf, 4)
PES_REPLACE_ANSWERS(140587E70, ToOwnGoalSquared, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(14057D930, ToOwnGoal, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(1404C8DC0, KmhPerTick, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(14043C430, HundredMetresPerTick, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A4DB20, StraightUp, 8, {s.gpr[RCX], 4})
PES_REPLACE_ANSWERS(14046F230, BearingOfStep, 8, {s.gpr[RDX], 4})
PES_REPLACE_ANSWERS(140A63880, IsAFreeKickComing, 1)
PES_REPLACE_ANSWERS(140A74EC0, TicksSinceTheRestart, 4)
PES_REPLACE_ANSWERS(140A71260, BearingsFromGoal, 8)
PES_REPLACE_ANSWERS(140A714A0, ByDistanceToGoal, 8)
PES_REPLACE_ANSWERS(140A714C0, ByDistanceToOwnGoal, 8)
PES_REPLACE_ANSWERS(14069A3E0, PressedEntry, 8)
