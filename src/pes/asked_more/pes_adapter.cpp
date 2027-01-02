// More of the small questions: lines and lanes, the ball's flight, events, pads. Each says above it what it is given.
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../bearings/bearings.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"

#define PES_FUNCTIONS(X)                                                                                                                       \
  X(140A48A30) X(140A48A10) X(140A489D0) X(141E532D0) X(141E5D4C0) X(140A6C6D0) X(140A75740) X(140654E60) X(140A4D660) X(140A533A0)            \
  X(140A3E190) X(140CA1A50) X(140A428C0) X(140535190) X(14052C440) X(1405C0F00) X(140A6CF70) X(140599D90) X(140596C30) X(1405A3080)            \
  X(140A627E0) X(140A3AF90) X(141B59E20) X(1408C75C0) X(1421105B0) X(14211EEC0) X(140A73E90) X(142110AC0) X(14211F010) X(141F9C3B0)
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
constexpr uint64_t kFifth = 0x28, kSixth = 0x30, kSeventh = 0x38;  // arguments on the stack at entry
constexpr uint64_t kMotionVelocity = 0x574, kMotionPosition = 0x55C, kMotionMode = 0x5B0;
constexpr uint64_t kBallExpected = 0x2482C;                 // of the analysis: where the ball will be
constexpr uint64_t kLines = 0x44, kLineBytes = 0x14;        // of the analysis: x of each side's last line
constexpr float kStandsBelow_mPerS = bearings::kStandsBelow_mPerS;

struct Place {
  float along, up, across;
};
uint64_t AddressOf(const auto& x) { return uint64_t(reinterpret_cast<uintptr_t>(&x)); }
uint64_t TheMain() { return At<uint64_t>(kMatchMain); }
uint64_t TheMatch() { return At<uint64_t>(TheMain() + kMainMatch); }
uint64_t TheField() { return At<uint64_t>(TheMain() + kMainField); }
int SideOfPlayer(int32_t player) { return player >= int32_t(kTeamSize) && player < int32_t(kPlayers); }
uint64_t TeamOfSide(PesState& s, int side) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, TheMain(), side); }
uint64_t MotionOfMan(PesState& s, uint32_t man) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, TheMain(), man); }
float WayOfTeam(uint64_t team) { return float(At<int8_t>(team + kTeamForward)); }
float Fps(PesState& s) { return CallFromPesFrame<float>(s, pes_fn_141E532D0); }
void AnswerFloat(PesState& s, float value) { s.xmm[0][0] = 0, s.xmm[0][1] = 0, s.set_x_f32(0, value); }
void AnswerYes(PesState& s, bool yes) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(yes); }
float Into0To360(float a) { return 0.0f > a ? a + 360.0f : a >= 360.0f ? a - 360.0f : a; }

// --- lines across the pitch

// Is the man beyond the other side's last line, as his side attacks, or less than -margin short of it? (the match's AI, man, margin)
void IsBeyondTheirLastLine(PesState& s) {
  const StackRoom room(s, 0x58);
  const uint64_t ai = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  const float margin = s.x_f32(2);
  const int side = SideOfPlayer(man);
  const float line = At<float>(At<uint64_t>(ai + kTeamsAnalysis) + kLines + kLineBytes * uint64_t(side ^ 1));
  const float along = At<float>(MotionOfMan(s, uint32_t(man)) + kMotionPosition), way = WayOfTeam(TeamOfSide(s, side));
  s.gpr[RAX] = way * along > (way * margin + line) * way;
}
// The same against the offside line (0x140599D90).
void IsBeyondTheOffsideLine(PesState& s) {
  const StackRoom room(s, 0x48);
  const uint64_t ai = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  const float margin = s.x_f32(2);
  const int side = SideOfPlayer(man);
  const float line = CallFromPesFrame<float>(s, pes_fn_140599D90, ai, side);
  const uint64_t motion = MotionOfMan(s, uint32_t(man));
  const float way = WayOfTeam(TeamOfSide(s, side));
  s.gpr[RAX] = way * At<float>(motion + kMotionPosition) > (way * margin + line) * way;
}
// Is a place this far along in the half of the man's own side? (the match's AI, man, x)
void IsInHisSidesHalf(PesState& s) {
  const StackRoom room(s, 0x38);
  const int32_t man = int32_t(s.gpr[RDX]);
  const float along = s.x_f32(2);
  const int8_t way = At<int8_t>(TeamOfSide(s, SideOfPlayer(man)) + kTeamForward);
  AnswerYes(s, way == 1 ? 0.0f >= along : way == -1 && along >= 0.0f);
}
// Is the man by their box, and 15 m or more ahead of where the ball will be? (the match's AI, man)
void IsFarAheadByTheirBox(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr float kShortOfTheBox_m = 15, kAhead_m = 15;
  const uint64_t ai = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  const float way = WayOfTeam(TeamOfSide(s, SideOfPlayer(man)));
  const float along = At<float>(MotionOfMan(s, uint32_t(man)) + kMotionPosition);
  constexpr uint64_t kBoxLine = 0x18;
  const float ball = At<float>(At<uint64_t>(ai + kTeamsAnalysis) + kBallExpected);
  AnswerYes(s, !(At<float>(TheField() + kBoxLine) - kShortOfTheBox_m > way * along) && way * along > (way * kAhead_m + ball) * way);
}
// A place on their last line, 10 m to the ball's side of the ball as the man sees it. (the match's AI, man, room for the place)
void PlaceOnTheirLine(PesState& s) {
  const StackRoom room(s, 0x38);
  constexpr float kBeside_m = 10;
  const uint64_t ai = s.gpr[RCX], out = s.gpr[R8];
  const int32_t man = int32_t(s.gpr[RDX]);
  const float line = At<float>(At<uint64_t>(ai + kTeamsAnalysis) + kLines + kLineBytes * uint64_t(SideOfPlayer(man) ^ 1));
  const uint64_t motion = MotionOfMan(s, uint32_t(man));
  const float ball = At<Place>(At<uint64_t>(ai + kTeamsAnalysis) + kBallExpected).across;
  At<Place>(out).along = line;
  At<Place>(out).across = (0.0f > ball - At<Place>(motion + kMotionPosition).across ? -1.0f : 1.0f) * kBeside_m + ball;
}
// 0x1405A3080 asked of where the man will run (0x140596C30), or, offside by less than 1.5 m, of the offside line where he stands. (the match's AI, man)
void AsksAtTheOffsideLine(PesState& s) {
  const StackRoom room(s, 0x48);
  constexpr float kShort_m = -1.5f;
  const uint64_t ai = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  Place at{};
  CallFromPesFrame(s, pes_fn_140596C30, AddressOf(at), ai, man);
  const int side = SideOfPlayer(man);
  const float line = CallFromPesFrame<float>(s, pes_fn_140599D90, ai, side);
  const uint64_t motion = MotionOfMan(s, uint32_t(man));
  const float way = WayOfTeam(TeamOfSide(s, side));
  if (way * At<float>(motion + kMotionPosition) > (way * kShort_m + line) * way) {
    at.along = CallFromPesFrame<float>(s, pes_fn_140599D90, ai, side);
    at.across = At<Place>(motion + kMotionPosition).across;
  }
  CallFromPesFrame(s, pes_fn_1405A3080, ai, man, AddressOf(at), uint8_t{1}, uint8_t{0});
}

// --- places and cones

// Kept on the pitch, each way with its own margin. (the field, the place, margin along, margin across)
void KeepOnThePitch(PesState& s) {
  const Place& field = At<Place>(s.gpr[RCX]);  // half the length, half the width
  Place& place = At<Place>(s.gpr[RDX]);
  const float longest = s.x_f32(2) + field.along, widest = s.x_f32(3) + field.up;
  if (std::fabs(place.along) > longest) place.along = (0.0f > place.along ? -1.0f : 1.0f) * longest;
  if (std::fabs(place.across) > widest) place.across = (0.0f > place.across ? -1.0f : 1.0f) * widest;
}
// Is the point in the cone from a centre, nearer than `far` and farther than `near`? (-, the point, the centre, bearing, cone, far, near)
void IsInCone(PesState& s) {
  const Place &point = At<Place>(s.gpr[RDX]), &centre = At<Place>(s.gpr[R8]);
  const float bearing = s.x_f32(3), cone = At<float>(s.gpr[RSP] + kFifth), far = At<float>(s.gpr[RSP] + kSixth), near = At<float>(s.gpr[RSP] + kSeventh);
  const float along = point.along - centre.along, across = point.across - centre.across, squared = across * across + along * along;
  bool inside = far * far > squared && squared > near * near;
  if (inside) {
    const float to_point = bearings::SumOfBearing(centre.along, centre.across, point.along, point.across);
    inside = cone * 0.5f > std::fabs(bearings::TurnBetween(bearing, to_point));
  }
  s.gpr[RAX] = inside;
}
// Turned by so many degrees about the upright. (a step or way, degrees)
void TurnWay(Place& way, float degrees) {
  const float by = Into0To360(degrees);
  const float straight = bearings::StepAlong(by + 90.0f, 1.0f), aside = bearings::StepAlong(by, 1.0f);
  const Place was = way;
  way.across = straight * was.across - aside * was.along;
  way.along = aside * was.across + straight * was.along;
}
void TurnKeptWay(PesState& s) { TurnWay(At<Place>(s.gpr[RCX]), s.x_f32(1)); }
// Is the point in the strip that goes from a place on a bearing: so wide to either side, so far ahead and behind? (point, from, bearing, half width, ahead, behind)
void IsInStrip(PesState& s) {
  const Place &point = At<Place>(s.gpr[RCX]), &from = At<Place>(s.gpr[RDX]);
  const float bearing = s.x_f32(2), half_width = s.x_f32(3), ahead = At<float>(s.gpr[RSP] + kFifth), behind = At<float>(s.gpr[RSP] + kSixth);
  Place off{point.along - from.along, point.up - from.up, point.across - from.across};
  TurnWay(off, -bearing);
  AnswerYes(s, off.along > -half_width && half_width > off.along && off.across > -behind && ahead > off.across);
}
// Where on the line from a to b the point is nearest: 0 at a, 1 at b. No for a line without length. (room for the answer, a, b, the point)
void NearestOnLine(PesState& s) {
  constexpr float kNoLength = 1.1920928955078125e-07f;
  const Place a = At<Place>(s.gpr[RDX]), b = At<Place>(s.gpr[R8]);
  const Place& point = At<Place>(s.gpr[R9]);
  // A product or sum of two values that are no number keeps the sign of the first; the compiler swaps operands, so PES's order is spelt out.
  const auto times = [](float x, float y) { return std::isnan(x) ? x + x : x * y; };
  const auto plus = [](float x, float y) { return std::isnan(x) ? x + x : x + y; };
  const float across = b.across - a.across, along = b.along - a.along, squared = plus(times(across, across), times(along, along));
  if (kNoLength > squared) return AnswerYes(s, false);
  const float ahead = plus(plus(times(along, point.along), times(point.up, 0.0f)), times(across, point.across));
  const float behind = plus(plus(times(along, a.along), 0.0f), times(across, a.across));
  At<float>(s.gpr[RCX]) = (ahead - behind) / squared;
  AnswerYes(s, true);
}

// --- turning

// From one bearing towards another, by at most so much; 0 to 360. (from, to, most)
void TurnTowards(PesState& s) {
  const float from = s.x_f32(0), to = s.x_f32(1), most = s.x_f32(2);
  const float turn = bearings::TurnBetween(from, to), sign = 0.0f > turn ? -1.0f : 1.0f;
  const float size = sign * turn;
  AnswerFloat(s, Into0To360(Into0To360(from) + (size < most ? size : most) * sign));
}
// (where a bearing is kept, another) -> the turn to it, -180 to 180
void TurnFromKept(PesState& s) {
  const float turn = Into0To360(s.x_f32(1)) - At<float>(s.gpr[RCX]);
  AnswerFloat(s, std::fabs(turn) > 180.0f ? turn - (0.0f > turn ? -1.0f : 1.0f) * 360.0f : turn);
}

// --- men

// How he moves, metres a tick; nothing for a man who stands (mode 1) or is slower than `stands_below` in mode 5. (motion, room, stands_below) -> the room
void VelocityOrNothing(PesState& s) {
  constexpr int kStands = 1, kMayStand = 5;
  const uint64_t motion = s.gpr[RCX], out = s.gpr[RDX];
  const float below = s.x_f32(2);
  const Place v = At<Place>(motion + kMotionVelocity);
  const int mode = At<int32_t>(motion + kMotionMode);
  const bool stands = mode == kStands || (mode == kMayStand && below * below > v.across * v.across + v.along * v.along);
  At<Place>(out) = stands ? Place{} : v;
  s.gpr[RAX] = out;
}
// How far the nearest man of that side is from this man; -1 when there is none. (the match's AI, side, man)
void DistanceToNearest(PesState& s) {
  const int64_t side = int32_t(s.gpr[RDX]);
  const int32_t man = int32_t(s.gpr[R8]);
  const uint64_t at = At<uint64_t>(s.gpr[RCX] + kTeamsAnalysis) + kAnalysisDistances + (man < int32_t(kPlayers) ? int64_t(man) * int64_t(kDistancesBytes) : 0);
  const auto& list = At<Ranking>(at);
  const uint32_t nearest = At<uint32_t>(at + (side < 2 ? side * 88 : 0));
  if (nearest > kLastPlayer) return AnswerFloat(s, -1.0f);
  AnswerFloat(s, std::sqrt(list.men[nearest >= uint32_t(kTeamSize)][list.place[nearest]].value));
}
// A man's entry among his side's. Entry 0 for one of the other side. (the side, man)
void EntryOfMan(PesState& s) {
  constexpr uint64_t kEntries = 0xA8, kEntryBytes = 296, kPlaceOfNumber = 4;
  constexpr uint32_t kMen = 40;
  const uint64_t side = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  uint64_t entry = side + kEntries;
  if (man <= kLastPlayer && At<uint32_t>(side) == uint32_t(man >= uint32_t(kTeamSize)))
    if (const uint32_t place = At<uint32_t>(side + kPlaceOfNumber + 4 * (man % kTeamSize)); place < kMen) entry += place * kEntryBytes;
  s.gpr[RAX] = entry;
}
// The ability `which` (0x1408C75C0, graded) of the side's man on the ball, or of the one who goes for it; 0 when the other side has it. (AI, side, which)
void GradeOfTheManOnTheBall(PesState& s) {
  const uint64_t ai = s.gpr[RCX];
  const int side = int32_t(s.gpr[RDX]), which = int32_t(s.gpr[R8]);
  StackRoom room(s, 0x28);
  uint32_t man = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, ai, 0);
  const uint64_t team = TeamOfSide(s, side);
  if (man > kLastPlayer) man = At<uint32_t>(team + kTeamManForTheBall);
  if (man > kLastPlayer || int(man >= uint32_t(kTeamSize)) != side) {
    s.gpr[RAX] = 0;
    return;
  }
  const uint64_t entry = CallFromPesFrame<uint64_t>(s, pes_fn_140A3AF90, CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, TheMain(), side), man);
  const uint64_t card = CallFromPesFrame<uint64_t>(s, pes_fn_141B59E20, entry);
  room.JumpTo(pes_fn_1408C75C0, card, which);
}
// In how many frames he can be at a place, from where he would come to a stop (INF). (-, man, the place, -, a switch)
void FramesToAPlace(PesState& s) {
  const uint64_t first = s.gpr[RCX], place = s.gpr[R8], fourth = s.gpr[R9];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const uint8_t with = At<uint8_t>(s.gpr[RSP] + kFifth);
  const StackRoom room(s, 0x58);
  const uint64_t motion = MotionOfMan(s, man);
  Place moved{}, stops{};
  const Place v = At<Place>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, motion, AddressOf(moved), kStandsBelow_mPerS / Fps(s)));
  const float speed = std::sqrt(v.up * v.up + v.along * v.along + v.across * v.across);
  CallFromPesFrame(s, pes_fn_140A75740, motion, AddressOf(stops), fourth, motion + kMotionPosition, speed, uint8_t{0});
  const float along = stops.along - At<Place>(place).along, across = stops.across - At<Place>(place).across;
  CallFromPesFrame(s, pes_fn_140654E60, first, man, place, AddressOf(stops), std::sqrt(across * across + along * along), with);
}

// --- the ball's flight

constexpr uint64_t kBallVelocity = 0x2948;  // metres a second
// Metres a tick, so many ticks on (248 at the most). (the ball, ticks)
void BallSpeedIn(PesState& s) {
  const StackRoom room(s, 0x38);
  constexpr uint32_t kLast = 248;
  const uint64_t ball = s.gpr[RCX];
  const uint32_t ticks = std::min(uint32_t(s.gpr[RDX]), kLast);
  if (ticks == 0) {
    const Place& v = At<Place>(ball + kBallVelocity);
    const float speed = std::sqrt(v.up * v.up + v.along * v.along + v.across * v.across);
    return AnswerFloat(s, speed / Fps(s));
  }
  const uint64_t here = CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, ticks);
  const Place& next = At<Place>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, ticks + 1));
  const float across = next.across - At<Place>(here).across, along = next.along - At<Place>(here).along;
  AnswerFloat(s, std::sqrt(across * across + along * along));
}
// (the ball, room for the answer, ticks) -> its step in that tick, in the same room
void BallStepIn(PesState& s) {
  const StackRoom room(s, 0x38);
  const uint64_t ball = s.gpr[RCX], out = s.gpr[RDX];
  const uint32_t ticks = uint32_t(s.gpr[R8]);
  Place step;
  if (ticks != 0) {
    const uint64_t before = CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, ticks - 1);
    const Place& then = At<Place>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, ticks));
    step = {then.along - At<Place>(before).along, then.up - At<Place>(before).up, then.across - At<Place>(before).across};
  } else {
    const float fps = Fps(s);
    const Place& v = At<Place>(ball + kBallVelocity);
    step = {v.along / fps, v.up / fps, v.across / fps};
  }
  At<Place>(out) = step;
  s.gpr[RAX] = out;
}

// --- events

// INF: does an event of this kind stop the play? (where its kind is kept, a switch, 0 or the event's detail)
void StopsThePlay(PesState& s) {
  const StackRoom room(s, 0x28);
  const int kind = At<int32_t>(s.gpr[RCX]);
  const uint64_t detail = s.gpr[R8];
  const bool is_switched = uint8_t(s.gpr[RDX]) != 0;
  constexpr int kWithDetail = 5, kFirstSwitched = 6, kFirstAlways = 9;
  if (kind == kWithDetail) {
    if (detail != 0 && CallFromPesFrame<int>(s, pes_fn_140A4D660, detail) != 5) return AnswerYes(s, true);
  } else if (unsigned(kind - kFirstSwitched) <= 1 && !is_switched) {
    return AnswerYes(s, true);
  }
  AnswerYes(s, unsigned(kind - kFirstAlways) <= 5);
}
// A corner or free kick (4, 5) was struck within the last second. (the side's part of the AI)
void WasASetPieceJustTaken(PesState& s) {
  constexpr int kFirst = 4, kStruck = 3;
  constexpr uint64_t kDetail = 0x1C, kFrame = 0x10;
  const uint64_t ai = At<uint64_t>(s.gpr[RCX]);
  bool yes = CallFromPesFrame<bool>(s, pes_fn_140A533A0, ai, uint8_t{1});
  if (yes) {
    const uint64_t event = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(ai + kTeamsEvents), 0);
    yes = At<uint32_t>(event + kDetail) - kFirst <= 1u && At<int32_t>(event) == kStruck;
    if (yes) {
      const int32_t since = int32_t(std::fabs(float(int32_t(At<uint32_t>(TheMatch() + kMatchTick) - At<uint32_t>(event + kFrame)))));
      yes = since <= int32_t(int64_t(Fps(s) + 0.5f));
    }
  }
  AnswerYes(s, yes);
}
// The n-th latest event of a kind. (the events, kind, n)
void LatestOfKind(PesState& s) {
  constexpr uint64_t kCount = 0x271F0, kHead = 0x271F4, kOrder = 0x26FF0, kOthers = 0xFA50, kNone = 0x1436F3A40;
  constexpr int64_t kEventBytes = 800, kListBytes = 6408;
  constexpr int kLists = 10, kOrderLength = 64;
  const uint64_t events = s.gpr[RCX];
  const uint32_t kind = uint32_t(s.gpr[RDX]), nth = uint32_t(s.gpr[R8]);
  const int count = At<int32_t>(events + kCount);
  uint32_t found = 0;
  for (int back = 0; back < count; ++back) {
    int slot = At<int32_t>(events + kHead) - back;
    if (slot < 0) slot += kOrderLength;
    const uint64_t order = events + kOrder + int64_t(slot) * 8;
    const int64_t list = At<int32_t>(order), place = At<uint16_t>(order + 4);
    const uint64_t event = list < kLists ? events + place * kEventBytes + list * kListBytes : events + kOthers + place * kEventBytes;
    if (At<uint32_t>(event) != kind) continue;
    if (found++ == nth) {
      s.gpr[RAX] = event;
      return;
    }
  }
  s.gpr[RAX] = kNone;
}

// --- marking and plans

// Distances marking works with, by whether two things hold of the two men (0x14052C440, 0x1405C0F00 with 58, both OPEN). (room, who, man, the other)
void MarkingDistances(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr int kTable = 188, kAsked = 58;
  const uint64_t out = s.gpr[RCX], who = s.gpr[RDX], other = s.gpr[R9];
  const uint32_t man = uint32_t(s.gpr[R8]);
  const uint64_t table = CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, At<uint64_t>(who + 8), kTable);
  const bool both = CallFromPesFrame<bool>(s, pes_fn_14052C440, who, other) && CallFromPesFrame<bool>(s, pes_fn_1405C0F00, At<uint64_t>(who), man, kAsked);
  const auto copy = [&](uint64_t to, uint64_t from) { At<uint32_t>(out + to) = At<uint32_t>(table + from); };
  copy(0x0, both ? 0xF8 : 0xF4);
  copy(0x4, both ? 0x100 : 0xFC);
  copy(0x8, both ? 0x44 : 0x40);
  if (both) copy(0xC, 0x1C);
}
// At a set piece, or when told to, the marks are looked at again. PES asks a switch first (40, 0x140CA1A50: always on). With it off, every man of the
// team who has a number a man and a nought kept for him has his mark taken off instead. (the side's part, team, told)
void RefreshMarks(PesState& s) {
  const StackRoom room(s, 0x38);
  const uint64_t side = s.gpr[RCX], team = s.gpr[RDX], ai = At<uint64_t>(side);
  const bool told = uint8_t(s.gpr[R8]) != 0;
  constexpr int kMarksAgain = 40, kKept = 0x224, kOfTheMan = 0x558, kNoMan = 255;
  if (!CallFromPesFrame<bool>(s, pes_fn_140CA1A50, kMarksAgain)) {
    for (int k = 0; k < 11; ++k)
      if (At<uint32_t>(team + kOfTheMan + 4 * k) <= kLastPlayer && At<float>(team + kKept + 4 * k) == 0.0f)
        CallFromPesFrame(s, pes_fn_140A428C0, team, k, kNoMan);
    return;
  }
  if (CallFromPesFrame<bool>(s, pes_fn_140A533A0, ai, uint8_t{0}) || told) CallFromPesFrame(s, pes_fn_140535190, side, team);
}
// Thinks one of his thoughts anew and hands it over if it is old enough to act on. (his brain, which, what he knows, room for the answer)
void ThinkAnew(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr uint64_t kFrame = 0x1C, kAnswerBytes = 28;
  const uint64_t brain = s.gpr[RCX], knows = s.gpr[R8], out = s.gpr[R9];
  const int which = int32_t(s.gpr[RDX]);
  const uint64_t thought = CallFromPesFrame<uint64_t>(s, pes_fn_1421105B0, brain, which);
  if (!thought) return;
  CallFromPesFrame(s, pes_fn_14211EEC0, thought, knows);
  if (At<int32_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A73E90, thought) + kFrame) == -1) return;
  if (!CallFromPesFrame<bool>(s, pes_fn_142110AC0, brain, which, thought)) return;
  const uint64_t answer = CallFromPesFrame<uint64_t>(s, pes_fn_140A73E90, thought);
  std::memcpy(reinterpret_cast<void*>(out), reinterpret_cast<const void*>(answer), kAnswerBytes);
  CallFromPesFrame(s, pes_fn_14211F010, thought);
}

// --- pads

constexpr uint64_t kPadBytes = 116, kPadOff = 0x06, kPadSteers = 0x20, kPadButtons = 0x68;
constexpr uint32_t kPads = 24;
// Is somebody of this man's side steered by a pad that does something (not 3, OPEN)? (what he knows)
void DoesAPadOfHisSideAct(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr int kNothingPressed = 3;
  const uint64_t himself = At<uint64_t>(s.gpr[RCX]), pads = At<uint64_t>(TheMain() + kMainPads);
  for (uint32_t pad = 0; pad < kPads; ++pad) {
    const uint64_t at = pads + pad * kPadBytes;
    const uint32_t steers = At<uint32_t>(at + kPadSteers);
    if (At<uint8_t>(at + kPadOff) != 0 || steers > kLastPlayer || At<int32_t>(himself + 8) != SideOfPlayer(int32_t(steers))) continue;
    if (CallFromPesFrame<int>(s, pes_fn_141F9C3B0, at + kPadButtons) != kNothingPressed) return AnswerYes(s, true);
  }
  AnswerYes(s, false);
}
// At a restart other than a kick-off, penalty or the next kind: does one of the two named pads belong to his side? (what he knows)
void HasHisSideANamedPad(PesState& s) {
  constexpr int kAtRest = 3, kKickOff = 1, kPenalty = 6;
  constexpr uint64_t kRestart = 0x1554, kNamed = 0x10E4;
  const uint64_t himself = At<uint64_t>(s.gpr[RCX]), pads = At<uint64_t>(TheMain() + kMainPads), match = TheMatch();
  const int restart = At<int32_t>(match + kRestart);
  bool yes = false;
  if (At<int32_t>(match + kMatchPlay) == kAtRest && restart != kKickOff && unsigned(restart - kPenalty) > 1)
    for (int named = 0; named < 2 && !yes; ++named) {
      const uint32_t pad = At<uint8_t>(pads + kNamed + named);
      if (pad >= kPads) continue;
      const uint64_t at = pads + pad * kPadBytes;
      if (At<uint8_t>(at + kPadOff) != 0 || At<uint32_t>(at + kPadSteers) > kLastPlayer) continue;
      const uint8_t side = At<uint8_t>(at);
      yes = At<int32_t>(himself + 8) == (side == 0 ? 0 : side == 2 ? 1 : 2);
    }
  AnswerYes(s, yes);
}

}  // namespace

PES_REPLACE_ANSWERS(140A4C9A0, IsBeyondTheirLastLine, 1)
PES_REPLACE_ANSWERS(1405951B0, IsBeyondTheOffsideLine, 1)
PES_REPLACE_ANSWERS(140A4C930, IsInHisSidesHalf, 1)
PES_REPLACE_ANSWERS(14068CB80, IsFarAheadByTheirBox, 1)
PES_REPLACE(1406067C0, PlaceOnTheirLine, {s.gpr[R8], sizeof(Place)})
PES_REPLACE_ANSWERS(1405A40A0, AsksAtTheOffsideLine, 1)
PES_REPLACE(140A544D0, KeepOnThePitch, {s.gpr[RDX], sizeof(Place)})
PES_REPLACE_ANSWERS(140A53DF0, IsInCone, 1)
PES_REPLACE(1404BCAD0, TurnKeptWay, {s.gpr[RCX], sizeof(Place)})
PES_REPLACE_ANSWERS(140A8FF10, IsInStrip, 1)
PES_REPLACE_ANSWERS(140A91120, NearestOnLine, 1, {s.gpr[RCX], 4})
PES_REPLACE_ANSWERS(140A92950, TurnTowards, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(1405BB170, TurnFromKept, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A6C990, VelocityOrNothing, 8, {s.gpr[RDX], sizeof(Place)})
PES_REPLACE_ANSWERS(140A4DCC0, DistanceToNearest, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A3AF90, EntryOfMan, 8)
PES_REPLACE_ANSWERS(140A50250, GradeOfTheManOnTheBall, 4)
PES_REPLACE_ANSWERS(140655660, FramesToAPlace, 4)
PES_REPLACE_ANSWERS(140A57650, BallSpeedIn, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A57450, BallStepIn, 8, {s.gpr[RDX], sizeof(Place)})
PES_REPLACE_ANSWERS(140A6CE10, StopsThePlay, 1)


PES_REPLACE_ANSWERS(140A3E5D0, LatestOfKind, 8)
PES_REPLACE(140533BC0, MarkingDistances, {s.gpr[RCX], 16})
PES_REPLACE(1405350D0, RefreshMarks)
PES_REPLACE(1421102D0, ThinkAnew, {s.gpr[R9], 28})
PES_REPLACE_ANSWERS(142135B10, DoesAPadOfHisSideAct, 1)
PES_REPLACE_ANSWERS(142135BB0, HasHisSideANamedPad, 1)
