// The rest of the small questions: how he sees the goal, who stands in a strip, what a level is worth, where a plan keeps its answer.
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../bearings/bearings.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"

#define PES_FUNCTIONS(X)                                                                                                                       \
  X(140A48A30) X(140A48A10) X(140A489D0) X(140A489F0) X(141E532D0) X(140A6C6D0) X(140A75740) X(140654E60) X(140653480) X(140A4E3F0)            \
  X(140A4E7C0) X(1405A4830) X(140A580A0) X(14063CD90) X(14063DC10) X(140A8F860) X(140A64030) X(140A63680) X(140A532F0) X(140A3E150)            \
  X(140A6CC20)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::StackRoom;
using namespace pes::touch;
namespace bearings = pes::bearings;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint32_t kLastPlayer = 21;
constexpr int kPitchNumbers = int(kTeamSize);
constexpr uint64_t kMotionVelocity = 0x574, kMotionPosition = 0x55C, kMotionFacing = 0x554;
constexpr uint64_t kTeamOrders = 0xA2A0;

struct Place {
  float along, up, across;
};
uint64_t AddressOf(const auto& x) { return uint64_t(reinterpret_cast<uintptr_t>(&x)); }
uint64_t TheMain() { return At<uint64_t>(kMatchMain); }
uint64_t TheMatch() { return At<uint64_t>(TheMain() + kMainMatch); }
bool IsOnThePitch(uint32_t man) { return man <= kLastPlayer && At<uint8_t>(TheMatch() + kMatchOnPitch + man) != 0; }
int SideOfPlayer(int32_t player) { return player >= int32_t(kTeamSize) && player < int32_t(kPlayers); }
uint32_t NumberOf(uint32_t man) { return man <= kLastPlayer ? man % kTeamSize : 0; }
uint64_t MotionOfMan(PesState& s, uint32_t man) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, TheMain(), man); }
// The n-th argument, from the fifth on, which lie on the stack at entry.
uint64_t ArgumentAt(const PesState& s, int nth) { return s.gpr[RSP] + 8 * uint64_t(nth); }
void AnswerFloat(PesState& s, float value) { s.xmm[0][0] = 0, s.xmm[0][1] = 0, s.set_x_f32(0, value); }
void AnswerYes(PesState& s, bool yes) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(yes); }
float Into0To360(float a) { return 0.0f > a ? a + 360.0f : a >= 360.0f ? a - 360.0f : a; }

// --- how he sees the goal (a part of what the man on the ball sees)

struct GoalView {
  uint8_t unknown_000[0x16C];
  int32_t flags;      // bit 0, OPEN: with it the two distances below are not asked
  float unknown_170;  // below 0: he does not see it
  int32_t unknown_174;
  int32_t across_class, along_class;  // INF, 0 the best; 3 and more is too far
};
static_assert(offsetof(GoalView, along_class) == 0x17C);
bool SeesTheGoal(const GoalView& v) {
  constexpr int kTooFar = 3;
  if (!(v.unknown_170 >= 0.0f)) return false;  // PES: no number is "not seen" too
  return (v.flags & 1) != 0 || (v.along_class < kTooFar && v.across_class < kTooFar);
}
void SeesItStraight(PesState& s) {
  const auto& v = At<GoalView>(s.gpr[RCX]);
  AnswerYes(s, SeesTheGoal(v) && v.across_class == 0);
}
void SeesItWell(PesState& s) {
  const auto& v = At<GoalView>(s.gpr[RCX]);
  AnswerYes(s, SeesTheGoal(v) && v.along_class <= 1);
}
void SeesItClosest(PesState& s) {
  const auto& v = At<GoalView>(s.gpr[RCX]);
  AnswerYes(s, SeesTheGoal(v) && v.along_class <= 0);
}
// From a table of 71 steps, between two of them by share. (the view, where: -35 to 35 in its own unit)
void FromHisTable(PesState& s) {
  constexpr float kMiddle = 35, kLast = 70, kPercent = 100;
  constexpr uint64_t kUnit = 0x5E4, kValues = 4, kRow = 12;
  const uint64_t view = s.gpr[RCX];
  float place = s.x_f32(1) * At<float>(view + kUnit) + kMiddle;
  place = place > kLast ? kLast : 0.0f > place ? 0.0f : place;
  const float whole = float(int32_t(place));
  place = place - whole + whole;
  const int step = int32_t(place);
  // The index is 32 bits without sign in PES's address: a place that is no number makes the step 0x80000000.
  const auto value = [&](int at) { return At<float>(view + kValues + kRow * uint64_t(uint32_t(at))); };
  if (step == int(kLast)) return AnswerFloat(s, value(step));
  AnswerFloat(s, (value(step + 1) - value(step)) * ((place - float(step)) * kPercent) / kPercent + value(step));
}

// --- cones, strips and lanes

// Bearing and cone are brought into 0 to 360 first, so a cone of 360 degrees is none at all.
// (AI, of whom, bearing, cone, reach, two switches, one more number)
void OpponentInCone(PesState& s) {
  const uint64_t ai = s.gpr[RCX];
  const uint32_t of = uint32_t(s.gpr[RDX]);
  const float bearing = Into0To360(s.x_f32(2)), cone = Into0To360(s.x_f32(3)), reach = At<float>(ArgumentAt(s, 5)), more = At<float>(ArgumentAt(s, 8));
  const uint8_t one = At<uint8_t>(ArgumentAt(s, 6)), two = At<uint8_t>(ArgumentAt(s, 7));
  const StackRoom room(s, 0x48);
  CallFromPesFrame(s, pes_fn_140A4E3F0, ai, of, AddressOf(bearing), AddressOf(cone), reach, one, two, more);
}
// (AI, of whom, bearing, cone, reach, two switches)
void MateInCone(PesState& s) {
  const uint64_t ai = s.gpr[RCX];
  const uint32_t of = uint32_t(s.gpr[RDX]);
  const float bearing = Into0To360(s.x_f32(2)), cone = Into0To360(s.x_f32(3)), reach = At<float>(ArgumentAt(s, 5));
  const uint8_t one = At<uint8_t>(ArgumentAt(s, 6)), two = At<uint8_t>(ArgumentAt(s, 7));
  const StackRoom room(s, 0x48);
  CallFromPesFrame(s, pes_fn_140A4E7C0, ai, of, AddressOf(bearing), AddressOf(cone), reach, one, two);
}
void TurnWay(Place& way, float degrees) {
  const float straight = bearings::StepAlong(degrees + 90.0f, 1.0f), aside = bearings::StepAlong(degrees, 1.0f);
  const Place was = way;
  way.across = straight * was.across - aside * was.along;
  way.along = aside * was.across + straight * was.along;
}
// (a way, where the degrees are kept)
void TurnWayByKept(PesState& s) { TurnWay(At<Place>(s.gpr[RCX]), At<float>(s.gpr[RDX])); }
// How many men of a side stand in the strip ahead of a place. (-, from, bearing, how far ahead, half width, side)
void MenInStrip(PesState& s) {
  const Place& from = At<Place>(s.gpr[RDX]);
  const float bearing = s.x_f32(2), ahead = s.x_f32(3), half_width = At<float>(ArgumentAt(s, 5));
  const int side = At<int32_t>(ArgumentAt(s, 6));
  const StackRoom room(s, 0x78);
  uint8_t men = 0;
  for (int number = 0; number < kPitchNumbers; ++number) {
    const Place& at = At<Place>(MotionOfMan(s, uint32_t(side * kPitchNumbers + number)) + kMotionPosition);
    Place off{at.along - from.along, at.up - from.up, at.across - from.across};
    TurnWay(off, Into0To360(-bearing));
    men += off.along > -half_width && half_width > off.along && off.across > -0.0f && ahead > off.across;
  }
  s.gpr[RAX] = men;
}
// Do the two lines cross, each between its ends? (a, b, c, d)
void DoLinesCross(PesState& s) {
  const Place &a = At<Place>(s.gpr[RCX]), &b = At<Place>(s.gpr[RDX]), &c = At<Place>(s.gpr[R8]), &d = At<Place>(s.gpr[R9]);
  // On which side of the line p-q a point lies, by sign.
  const auto side = [](const Place& p, const Place& q, const Place& point) {
    return (point.across - p.across) * (p.along - q.along) + (p.along - point.along) * (p.across - q.across);
  };
  bool cross = 0.0f > side(a, b, d) * side(a, b, c);
  if (cross) {
    const auto other = [&](const Place& point) { return (c.along - point.along) * (c.across - d.across) + (point.across - c.across) * (c.along - d.along); };
    cross = 0.0f > other(b) * other(a);
  }
  AnswerYes(s, cross);
}

struct Lane {
  Place from;
  float bearing, length, width_near, width_far;  // INF, the last two
};
static_assert(sizeof(Lane) == 28);
Lane LaneTo(PesState& s, uint64_t from, uint64_t to, float width_near, float width_far) {
  const Place &a = At<Place>(from), &b = At<Place>(to);
  const float bearing = bearings::Bearing(a.along, a.across, b.along, b.across);
  return {a, bearing, CallFromPesFrame<float>(s, pes_fn_140A8F860, from, to), width_near, width_far};
}
// Who stands in the lane from one place to another (0x14063CD90). (four of its own, from, to, two widths, four of its own)
void WhoIsInTheLaneTo(PesState& s) {
  const uint64_t one = s.gpr[RCX], two = s.gpr[RDX], three = s.gpr[R8], four = s.gpr[R9];
  const uint8_t a = At<uint8_t>(ArgumentAt(s, 9)), c = At<uint8_t>(ArgumentAt(s, 11));
  const uint32_t b = At<uint32_t>(ArgumentAt(s, 10)), d = At<uint32_t>(ArgumentAt(s, 12));
  const Lane lane = LaneTo(s, At<uint64_t>(ArgumentAt(s, 5)), At<uint64_t>(ArgumentAt(s, 6)), At<float>(ArgumentAt(s, 7)), At<float>(ArgumentAt(s, 8)));
  const StackRoom room(s, 0x78);
  CallFromPesFrame(s, pes_fn_14063CD90, one, two, three, four, AddressOf(lane), a, b, c, d);
}
// The same with the bearing and the length given.
void WhoIsInTheLane(PesState& s) {
  const uint64_t one = s.gpr[RCX], two = s.gpr[RDX], three = s.gpr[R8], four = s.gpr[R9];
  const uint8_t a = At<uint8_t>(ArgumentAt(s, 10)), c = At<uint8_t>(ArgumentAt(s, 12));
  const uint32_t b = At<uint32_t>(ArgumentAt(s, 11)), d = At<uint32_t>(ArgumentAt(s, 13));
  const Lane lane{At<Place>(At<uint64_t>(ArgumentAt(s, 5))), At<float>(At<uint64_t>(ArgumentAt(s, 6))), At<float>(ArgumentAt(s, 7)), At<float>(ArgumentAt(s, 8)),
                  At<float>(ArgumentAt(s, 9))};
  const StackRoom room(s, 0x78);
  CallFromPesFrame(s, pes_fn_14063CD90, one, two, three, four, AddressOf(lane), a, b, c, d);
}
// Is the lane to a place free (0x14063DC10)? (AI, whose, from, to, two widths, four of its own)
void IsTheLaneToFree(PesState& s) {
  const uint64_t ai = s.gpr[RCX], from = s.gpr[R8], to = s.gpr[R9];
  const uint32_t whose = uint32_t(s.gpr[RDX]), b = At<uint32_t>(ArgumentAt(s, 8)), d = At<uint32_t>(ArgumentAt(s, 10));
  const uint8_t a = At<uint8_t>(ArgumentAt(s, 7)), c = At<uint8_t>(ArgumentAt(s, 9));
  const Lane lane = LaneTo(s, from, to, At<float>(ArgumentAt(s, 5)), At<float>(ArgumentAt(s, 6)));
  const StackRoom room(s, 0x68);
  CallFromPesFrame(s, pes_fn_14063DC10, ai, whose, AddressOf(lane), a, b, c, d);
}

// --- men

// How he moves over the ground that moves with him (INF), metres a tick. (motion, room) -> the room
void VelocityOnItsGround(PesState& s) {
  const StackRoom room(s, 0x38);
  constexpr uint64_t kGround = 0x64C, kHasGround = 0x661;
  const uint64_t motion = s.gpr[RCX], out = s.gpr[RDX];
  At<Place>(out) = {};
  Place moved{};
  const float below = bearings::kStandsBelow_mPerS / CallFromPesFrame<float>(s, pes_fn_141E532D0);
  Place v = At<Place>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, motion, AddressOf(moved), below));
  if (At<uint8_t>(motion + kHasGround) != 0) {
    const Place& ground = At<Place>(motion + kGround);
    v = {v.along - ground.along, v.up - ground.up, v.across - ground.across};
  }
  At<Place>(out) = v;
  s.gpr[RAX] = out;
}
// The mean of his last five ticks; the way he faces, that fast, when it is slower than `below`. (motion, room, below) -> the room
void MeanVelocity(PesState& s) {
  constexpr int kTicks = 5;
  const uint64_t motion = s.gpr[RCX], out = s.gpr[RDX];
  const float below = s.x_f32(2);
  Place sum{};
  for (int tick = 0; tick < kTicks; ++tick) {
    const Place& v = At<Place>(motion + kMotionVelocity + tick * sizeof(Place));
    sum = {sum.along + v.along, sum.up + v.up, sum.across + v.across};
  }
  Place mean{sum.along / float(kTicks), sum.up / float(kTicks), sum.across / float(kTicks)};
  if (below * below > mean.across * mean.across + mean.along * mean.along) {
    const float facing = At<float>(motion + kMotionFacing);
    mean = {bearings::StepAlong(facing, below) + 0.0f, 0.0f, bearings::StepAlong(facing + 90.0f, below) + 0.0f};
  }
  At<Place>(out) = mean;
  s.gpr[RAX] = out;
}
// How fast the motion he plays is meant to go, 0 to 4. (his clip)
void SpeedClassOfClip(PesState& s) {
  constexpr uint64_t kPlays = 0x3F4, kWhich = 0x108, kSpeeds = 0x3FC, kSpeedBytes = 16;
  constexpr float kStands = 0.05f, kWalks_kmh = 8, kJogs_kmh = 13.5f, kRuns_kmh = 22;  // INF, the unit
  const uint64_t clip = s.gpr[RCX];
  if (At<uint8_t>(clip + kPlays) == 0) {
    s.gpr[RAX] = 0;
    return;
  }
  const float speed = At<float>(clip + kSpeeds + kSpeedBytes * At<uint8_t>(clip + kWhich));
  // As PES asks: a speed that is no number counts as running.
  s.gpr[RAX] = !(kJogs_kmh >= speed) ? (!(kRuns_kmh >= speed) ? 4 : 3) : kStands >= speed ? 0 : !(kWalks_kmh >= speed) ? 2 : 1;
}
// Is the motion one of these (PES's numbers, OPEN what they have in common)? (his info)
void IsMotionOfThese(PesState& s) {
  constexpr uint32_t kFirst = 1887, kLast = 1933, kBlock = 1892, kBlockLast = 12, kNotInBlock = 7583, kOne = 4212, kPair = 4357;
  const uint32_t motion = At<uint16_t>(s.gpr[RCX] + 0x18);
  bool yes;
  if (motion > kLast) yes = motion == kOne || motion - kPair <= 1;
  else yes = motion >= kFirst && !(motion - kBlock <= kBlockLast && (kNotInBlock >> (motion - kBlock) & 1) != 0);
  AnswerYes(s, yes);
}
// In how many frames he can be at a place while the pass is on its way (INF, by 0x140653480). (-, man, the place, a switch)
void FramesToAPlaceInPass(PesState& s) {
  const uint64_t first = s.gpr[RCX], place = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const uint8_t with = uint8_t(s.gpr[R9]);
  const StackRoom room(s, 0x68);
  const uint64_t motion = MotionOfMan(s, man);
  const uint32_t frames = CallFromPesFrame<uint32_t>(s, pes_fn_140653480, first, man);
  Place moved{}, stops{};
  const float below = bearings::kStandsBelow_mPerS / CallFromPesFrame<float>(s, pes_fn_141E532D0);
  const Place v = At<Place>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, motion, AddressOf(moved), below));
  const float speed = std::sqrt(v.up * v.up + v.along * v.along + v.across * v.across);
  CallFromPesFrame(s, pes_fn_140A75740, motion, AddressOf(stops), frames, motion + kMotionPosition, speed, uint8_t{0});
  const float along = stops.along - At<Place>(place).along, across = stops.across - At<Place>(place).across;
  CallFromPesFrame(s, pes_fn_140654E60, first, man, place, AddressOf(stops), std::sqrt(across * across + along * along), with);
}

// --- sides

// The number of the side's goalkeeper on the pitch, 255 for none. (side, match, team)
void GoalkeepersNumber(PesState& s) {
  constexpr uint32_t kNone = 255;
  const int side = int32_t(s.gpr[RCX]);
  const uint64_t match = s.gpr[RDX], team = s.gpr[R8];
  s.gpr[RAX] = kNone;
  for (int number = 0; team != 0 && number < kPitchNumbers; ++number) {
    const uint32_t man = uint32_t(side * kPitchNumbers + number);
    if (man > kLastPlayer || At<uint8_t>(match + kMatchOnPitch + man) == 0 || At<int32_t>(team + kTeamPlaceKinds + 4 * number) != kGoalkeeper) continue;
    s.gpr[RAX] = uint32_t(number);
    return;
  }
}
// Has the side a midfielder (positions 3 and 4) who can take part (0x1405A4830)? (the side's part: AI, team, ..., side)
void HasAMidfielderFree(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr int kFirst = 3;
  const uint64_t who = s.gpr[RCX], ai = At<uint64_t>(who), team = At<uint64_t>(who + 8);
  const int side = At<int32_t>(who + 0x18);
  for (int number = 0; number < kPitchNumbers; ++number) {
    const uint32_t man = uint32_t(side * kPitchNumbers + number);
    if (!IsOnThePitch(man) || At<uint32_t>(team + kTeamPlaceKinds + 4 * number) - kFirst > 1u) continue;
    if (CallFromPesFrame<bool>(s, pes_fn_1405A4830, ai, man, 0, uint8_t{1})) return AnswerYes(s, true);
  }
  AnswerYes(s, false);
}
// Is somebody of the side on a chance run in this state (0x140A580A0)? (-, side, state)
void IsSomebodyOnAChanceRun(PesState& s) {
  const StackRoom room(s, 0x38);
  constexpr int kChanceRun = 30;
  const int side = int32_t(s.gpr[RDX]);
  const uint8_t state = uint8_t(s.gpr[R8]);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, TheMain(), side);
  for (int number = 0; number < kPitchNumbers; ++number) {
    const uint32_t man = uint32_t(side * kPitchNumbers + number);
    if (!IsOnThePitch(man) || At<int32_t>(team + kTeamOrders + 4 * number) != kChanceRun) continue;
    const uint64_t record = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, TheMain(), man);
    if (CallFromPesFrame<uint8_t>(s, pes_fn_140A580A0, record) == state) return AnswerYes(s, true);
  }
  AnswerYes(s, false);
}
// Of the two men named for a counter run: is the other one on a run already? (-, -, the team, one of them)
void IsTheOtherNamedManRunning(PesState& s) {
  constexpr uint64_t kAreNamed = 0xB828, kFirst = 0xB82C, kSecond = 0xB830;
  constexpr int kRuns[] = {0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x24, 0x25, 0x27, 0x2C};
  const uint64_t team = s.gpr[R8];
  const int32_t man = int32_t(s.gpr[R9]);
  bool yes = false;
  if (At<uint8_t>(team + kAreNamed) != 0 && (At<int32_t>(team + kFirst) == man || At<int32_t>(team + kSecond) == man)) {
    const uint32_t other = At<uint32_t>(team + (At<int32_t>(team + kFirst) == man ? kSecond : kFirst));
    const int order = At<int32_t>(team + kTeamOrders + 4 * NumberOf(other));
    for (const int run : kRuns) yes |= order == run;
  }
  AnswerYes(s, yes);
}
// Do two men belong to one of the five groups of a kind (1 to 8)? (the team, the kind, one, the other)
void AreInOneGroup(PesState& s) {
  constexpr uint64_t kGroups = 0xB8F8;
  constexpr int kGroupsOfAKind = 5, kKinds = 9;
  const uint64_t team = s.gpr[RCX];
  const int64_t kind = int32_t(s.gpr[RDX]);
  const uint32_t one = NumberOf(uint32_t(s.gpr[R8])), other = NumberOf(uint32_t(s.gpr[R9]));
  bool yes = false;
  if (kind != 0 && kind < kKinds)
    for (int group = 0; group < kGroupsOfAKind && !yes; ++group) {
      const uint32_t men = At<uint32_t>(team + kGroups + (kind * kGroupsOfAKind + group) * 8);
      yes = (men >> one & 1) != 0 && (men >> other & 1) != 0;
    }
  AnswerYes(s, yes);
}
// The man has one of two playing styles (8, 11), or 0x140A63680 says yes (OPEN). (the match's AI, man)
void HasAStyleOfThese(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr int kOne = 8, kOther = 11;
  const uint64_t ai = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const int side = SideOfPlayer(int32_t(man));
  const uint64_t sheet = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, TheMain(), side), team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, TheMain(), side);
  AnswerYes(s, CallFromPesFrame<bool>(s, pes_fn_140A64030, man, kOne, sheet, team) || CallFromPesFrame<bool>(s, pes_fn_140A64030, man, kOther, sheet, team) ||
                   CallFromPesFrame<bool>(s, pes_fn_140A63680, ai, man));
}

// --- the match

// A set piece is being set up (0x140A532F0); with the switch, the one play last began from. (the match's AI, the switch)
void IsASetPiece(PesState& s) {
  constexpr int kRestarted = 5, kNoEvent = 55;
  const uint64_t ai = s.gpr[RCX];
  if (uint8_t(s.gpr[RDX]) == 0) {
    const uint64_t match = TheMatch();
    if (At<int32_t>(match + kMatchPlay) == kGoesOn) return AnswerYes(s, false);
    StackRoom(s, 0).JumpTo(pes_fn_140A532F0, ai, match + 0x155C, At<uint32_t>(match + kMatchRestarts), At<uint32_t>(match + 0x1554));
    return;
  }
  const StackRoom room(s, 0x38);
  const uint64_t event = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E150, At<uint64_t>(ai + kTeamsEvents), kRestarted, 0);
  if (At<int32_t>(event) == kNoEvent) return AnswerYes(s, false);
  const uint32_t kind = At<uint32_t>(event + 0x18);
  Place spot{};
  CallFromPesFrame(s, pes_fn_140A6CC20, event + 0x1C, AddressOf(spot));
  CallFromPesFrame(s, pes_fn_140A532F0, ai, AddressOf(spot), At<uint32_t>(event + 0x14), kind);
}
// What the level of the team is worth for one of 34 things: PES's table, seven values each; some go evenly from one level to the next.
// (where the level is kept, 100 to a level; which thing)
void WorthOfTheLevel(PesState& s) {
  constexpr uint64_t kTable = 0x142645A40, kRow = 32, kValues = 4;
  constexpr int kThings = 34, kOfALevel = 100, kHighest = 6;
  const int64_t which = int32_t(s.gpr[RDX]);
  if (uint32_t(which) >= uint32_t(kThings)) return AnswerFloat(s, 0.0f);
  const int value = At<int32_t>(s.gpr[RCX]), between = value % kOfALevel;
  const int level = value / kOfALevel > kHighest ? kHighest : value / kOfALevel < 0 ? 0 : value / kOfALevel;
  const uint64_t row = kTable + uint64_t(which) * kRow;
  const auto at = [&](int l) { return At<float>(row + kValues + 4 * uint64_t(l)); };
  const bool goes_evenly = At<uint8_t>(row) != 0;
  if (level == 0 || level == kHighest || !goes_evenly || between == 0) return AnswerFloat(s, at(level));
  constexpr float kPercent = 100;
  const float share = float(between) > 0.0f ? float(between) / kPercent : 0.0f;
  AnswerFloat(s, (at(level + 1) - at(level)) * (share * kPercent) / kPercent + at(level));
}

// --- the plans of the man on the ball, and small records

// (a bearing, where another is kept) -> the turn to the kept one, -180 to 180
void TurnToKept(PesState& s) {
  const float turn = At<float>(s.gpr[RDX]) - Into0To360(s.x_f32(0));
  AnswerFloat(s, std::fabs(turn) > 180.0f ? turn - (0.0f > turn ? -1.0f : 1.0f) * 360.0f : turn);
}
constexpr uint32_t kPlans = 10;
constexpr uint64_t kPlanBytes = 0x10;
// (the plans, which) -> where that one is kept
void PlanAt(PesState& s) {
  const uint32_t which = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = s.gpr[RCX] + (which < kPlans ? which * kPlanBytes : 0);
}
// (the plans, which; 10: the chosen one) -> where its memory is kept, 0 for plan 1 and unknown ones
void MemoryOfPlan(PesState& s) {
  constexpr uint64_t kChosen = 0xA0, kMemory = 8, kOfNoPlan = 0xC;
  const uint64_t plans = s.gpr[RCX];
  uint32_t which = uint32_t(s.gpr[RDX]);
  if (which == kPlans) which = At<uint32_t>(plans + kChosen);
  s.gpr[RAX] = which >= kPlans || which == 1 ? 0 : which == 0 ? plans + kOfNoPlan : plans + which * kPlanBytes + kMemory;
}
// The men in a ring, or in it and all behind it. (six counts, which ring, with those behind)
void MenInRings(PesState& s) {
  constexpr uint32_t kRings = 6;
  const uint64_t counts = s.gpr[RCX];
  const uint32_t first = uint32_t(s.gpr[RDX]);
  uint32_t men = 0;
  for (uint32_t ring = first; ring < kRings; ++ring) {
    men += At<uint32_t>(counts + 4 * uint64_t(ring));
    if (uint8_t(s.gpr[R8]) == 0) break;
  }
  s.gpr[RAX] = men;
}
// An empty list of fifteen places. (the list) -> it
void EmptyListOfPlaces(PesState& s) {
  std::memset(reinterpret_cast<void*>(s.gpr[RCX]), 0, 4 + 15 * sizeof(Place));
  s.gpr[RAX] = s.gpr[RCX];
}

}  // namespace

PES_REPLACE_ANSWERS(140699710, SeesItStraight, 1)
PES_REPLACE_ANSWERS(1406997A0, SeesItWell, 1)
PES_REPLACE_ANSWERS(140699820, SeesItClosest, 1)
PES_REPLACE_ANSWERS(142139650, FromHisTable, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A4E720, OpponentInCone, 1)
PES_REPLACE_ANSWERS(140A4EAF0, MateInCone, 1)
PES_REPLACE(140591A10, TurnWayByKept, {s.gpr[RCX], sizeof(Place)})
PES_REPLACE_ANSWERS(140A4F890, MenInStrip, 1)
PES_REPLACE_ANSWERS(140A900E0, DoLinesCross, 1)
PES_REPLACE_ANSWERS(14063D1C0, WhoIsInTheLaneTo, 4, {ArgumentAt(s, 5), 8, true})
PES_REPLACE_ANSWERS(14063D2F0, WhoIsInTheLane, 4)
PES_REPLACE_ANSWERS(14063DD20, IsTheLaneToFree, 1)
PES_REPLACE_ANSWERS(140A6C8F0, VelocityOnItsGround, 8, {s.gpr[RDX], sizeof(Place)})
PES_REPLACE_ANSWERS(140A6C780, MeanVelocity, 8, {s.gpr[RDX], sizeof(Place)})
PES_REPLACE_ANSWERS(140A75BE0, SpeedClassOfClip, 4)
PES_REPLACE_ANSWERS(140A6E220, IsMotionOfThese, 1)
PES_REPLACE_ANSWERS(140655760, FramesToAPlaceInPass, 4)
PES_REPLACE_ANSWERS(140A62610, GoalkeepersNumber, 4)
PES_REPLACE_ANSWERS(140611C20, HasAMidfielderFree, 1)
PES_REPLACE_ANSWERS(1406098A0, IsSomebodyOnAChanceRun, 1)
PES_REPLACE_ANSWERS(1405AC450, IsTheOtherNamedManRunning, 1)
PES_REPLACE_ANSWERS(140A42170, AreInOneGroup, 1)
PES_REPLACE_ANSWERS(1405C1620, HasAStyleOfThese, 1)
PES_REPLACE_ANSWERS(140A533A0, IsASetPiece, 1)


PES_REPLACE_ANSWERS(1404B6390, TurnToKept, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(14211CA80, PlanAt, 8)
PES_REPLACE_ANSWERS(14211CB00, MemoryOfPlan, 8)
PES_REPLACE_ANSWERS(142118CB0, MenInRings, 4)
PES_REPLACE_ANSWERS(140591AB0, EmptyListOfPlaces, 8, {s.gpr[RCX], 184})
