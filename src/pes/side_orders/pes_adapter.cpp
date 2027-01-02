// What a side keeps for its eleven: each man's order with its detail and its last four, the groups they move in; and questions about lines and bearings.
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"

#define PES_FUNCTIONS(X)                                                                                                                       \
  X(140A40110) X(140A40200) X(140A85AA0) X(140A602B0) X(140A48A30) X(140A48A10) X(140A489F0) X(140A57800) X(140439EF0) X(140A794C0)            \
  X(140A4EEF0) X(140A4FBC0) X(14092E7E0) X(14092F5B0) X(14092F320) X(14092D580) X(1406EC1F0) X(141EB5B30) X(140A597D0) X(1409232C0)            \
  X(140A6A660) X(140A43190) X(1406B3D60) X(1405BEBD0) X(140A76240) X(140A01BE0) X(140A00B70) X(1405140E0)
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
constexpr uint32_t kLastPlayer = 21, kNobody = 255;
constexpr uint64_t kFifth = 0x28, kSixth = 0x30, kSeventh = 0x38, kEighth = 0x40;
constexpr uint64_t kMotionPosition = 0x55C;
struct Place {
  float along, up, across;
};
uint64_t AddressOf(const auto& x) { return uint64_t(reinterpret_cast<uintptr_t>(&x)); }
uint64_t TheMain() { return At<uint64_t>(kMatchMain); }
uint64_t MotionOfMan(PesState& s, uint32_t man) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, TheMain(), man); }
void AnswerFloat(PesState& s, float value) { s.xmm[0][0] = 0, s.xmm[0][1] = 0, s.set_x_f32(0, value); }
void AnswerYes(PesState& s, bool yes) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(yes); }
float Into0To360(float a) { return 0.0f > a ? a + 360.0f : a >= 360.0f ? a - 360.0f : a; }

// --- orders

constexpr uint64_t kOrders = 0xA2A0, kHistories = 0xA2CC, kHistoryBytes = 52, kFrame = 0x21C;
constexpr uint64_t kTargets = 0x26C, kTargetBytes = 64, kSpeed = 0x0C, kFacing = 0x10, kIsSure = 0x1C, kDetail = 0x20, kDetailBytes = 32;  // INF, the second to fourth

// A man's last four orders, with the frames each began and ended.
struct History {
  struct Entry {
    int32_t order;
    uint32_t began, last;
  } entries[4];
  int32_t now;
};
static_assert(sizeof(History) == kHistoryBytes);
void EarlierOrder(PesState& s) {
  const auto& history = At<History>(s.gpr[RCX]);
  const int32_t slot = history.now - int32_t(s.gpr[RDX]);
  s.gpr[RAX] = s.gpr[RCX] + int64_t(slot < 0 ? slot + 4 : slot) * int64_t(sizeof(History::Entry));
}
// (the history, the order, the frame): one that began in this frame or later is written over.
void NoteOrder(PesState& s) {
  auto& history = At<History>(s.gpr[RCX]);
  const int32_t order = int32_t(s.gpr[RDX]);
  const uint32_t frame = uint32_t(s.gpr[R8]);
  if (history.entries[history.now].order == order) return;
  if (history.entries[history.now].began < frame) history.now = history.now + 1 >= 4 ? 0 : history.now + 1;
  history.entries[history.now] = {order, frame, frame};
}
uint64_t TargetOf(uint64_t team, int64_t number) { return team + kTargets + number * int64_t(kTargetBytes); }
void GiveOrder(PesState& s, uint64_t team, int64_t number, int32_t order) {
  StackRoom room(s, 0x28);
  At<int32_t>(team + kOrders + 4 * number) = order;
  CallFromPesFrame(s, pes_fn_140A40200, team + kHistories + number * int64_t(kHistoryBytes), order, At<uint32_t>(team + kFrame));
  room.JumpTo(pes_fn_140A85AA0, TargetOf(team, number) + kDetail, order);
}
void SetOrder(PesState& s) { GiveOrder(s, s.gpr[RCX], int32_t(s.gpr[RDX]), int32_t(s.gpr[R8])); }
// (the team, his number, the order, its detail)
void SetOrderWithDetail(PesState& s) {
  const uint64_t team = s.gpr[RCX], detail = s.gpr[R9];
  const int64_t number = int32_t(s.gpr[RDX]);
  GiveOrder(s, team, number, int32_t(s.gpr[R8]));
  std::memcpy(reinterpret_cast<void*>(TargetOf(team, number) + kDetail), reinterpret_cast<const void*>(detail), kDetailBytes);
}
void TakeOrderBack(PesState& s) {
  const uint64_t team = s.gpr[RCX];
  const int64_t number = int32_t(s.gpr[RDX]);
  GiveOrder(s, team, number, 0);
  std::memset(reinterpret_cast<void*>(TargetOf(team, number)), 0, kIsSure + 1);
  StackRoom room(s, 0x28);
  room.JumpTo(pes_fn_140A85AA0, TargetOf(team, number) + kDetail, 0);  // PES clears the detail once more
}
void SetTarget(PesState& s) { At<Place>(TargetOf(s.gpr[RCX], int32_t(s.gpr[RDX]))) = At<Place>(s.gpr[R8]); }
void SetFacing(PesState& s) { At<Place>(TargetOf(s.gpr[RCX], int32_t(s.gpr[RDX])) + kFacing) = At<Place>(s.gpr[R8]); }
void SetSpeed(PesState& s) { At<uint32_t>(TargetOf(s.gpr[RCX], int32_t(s.gpr[RDX])) + kSpeed) = uint32_t(s.gpr[R8]); }
void SetSure(PesState& s) { At<uint8_t>(TargetOf(s.gpr[RCX], int32_t(s.gpr[RDX])) + kIsSure) = uint8_t(s.gpr[R8]); }

// --- groups and names of a side

constexpr uint64_t kGroups = 0xB8F8;
constexpr int kGroupsOfAKind = 5, kKinds = 9;
struct Group {
  uint32_t men;  // a bit for each number
  uint32_t of;
};
const Group* GroupsOfKind(uint64_t team, int kind) { return kind != 0 && kind < kKinds ? &At<Group>(team + kGroups + int64_t(kind) * kGroupsOfAKind * sizeof(Group)) : nullptr; }
// (the team, the kind, his number)
void IsInAGroup(PesState& s) {
  const Group* const groups = GroupsOfKind(s.gpr[RCX], int32_t(s.gpr[RDX]));
  bool yes = false;
  for (int i = 0; groups && i < kGroupsOfAKind; ++i) yes |= (groups[i].men >> (s.gpr[R8] & 31) & 1) != 0;
  AnswerYes(s, yes);
}
void IsThereAGroupOf(PesState& s) {
  const Group* const groups = GroupsOfKind(s.gpr[RCX], int32_t(s.gpr[RDX]));
  bool yes = false;
  for (int i = 0; groups && i < kGroupsOfAKind; ++i) yes |= groups[i].of == uint32_t(s.gpr[R8]);
  AnswerYes(s, yes);
}
// (the team, where a man is kept) -> which of the four named he is, or -1
void WhichOfTheFour(PesState& s) {
  constexpr uint64_t kFour = 0xA548;
  const uint32_t man = At<uint32_t>(s.gpr[RDX]);
  int which = -1;
  for (int i = 3; i >= 0; --i)
    if (At<uint32_t>(s.gpr[RCX] + kFour + 4 * i) == man) which = i;
  s.gpr[RAX] = uint32_t(which);
}
template <uint64_t kFirst>
void AreBothNamed(PesState& s) {
  AnswerYes(s, At<int32_t>(s.gpr[RCX] + kFirst) < int32_t(kTeamSize) && At<int32_t>(s.gpr[RCX] + kFirst + 4) < int32_t(kTeamSize));
}
void IsOneOfTwoNamed(PesState& s) {
  constexpr uint64_t kFirst = 0x8134;
  AnswerYes(s, At<uint32_t>(s.gpr[RCX] + kFirst) == uint32_t(s.gpr[RDX]) || At<uint32_t>(s.gpr[RCX] + kFirst + 4) == uint32_t(s.gpr[RDX]));
}
// (the team, room)
void KeptOrNothing(PesState& s) {
  const StackRoom room(s, 0x28);
  const uint64_t team = s.gpr[RCX], out = s.gpr[RDX];
  if (At<uint8_t>(team + 0xA29C) == 0) At<uint32_t>(out) = At<uint32_t>(team + 0xA294);
  else CallFromPesFrame(s, pes_fn_140A602B0, out, 0);
  s.gpr[RAX] = out;
}
void FlagOfMan(PesState& s) {
  constexpr uint64_t kFlags = 0xE664;
  const int64_t man = int32_t(s.gpr[RDX]);
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | (man < int64_t(kPlayers) ? At<uint8_t>(s.gpr[RCX] + man + kFlags) : 0);
}
// Does one of two come before the other by 0x140A40110? (the other, one, two more of its own)
void ComesBefore(PesState& s) {
  const StackRoom room(s, 0x28);
  const uint64_t other = s.gpr[RCX], one = s.gpr[RDX], a = s.gpr[R8], b = s.gpr[R9];
  const int worth = CallFromPesFrame<int>(s, pes_fn_140A40110, other, a, b);
  AnswerYes(s, CallFromPesFrame<int>(s, pes_fn_140A40110, one, a, b) < worth);
}

// --- marks: a count, then three numbers each

struct Mark {
  uint32_t who, one, other;
};
const Mark* Marks(uint64_t list) { return &At<Mark>(list + 4); }
void MarkAt(PesState& s) {
  constexpr uint32_t kMost = 6;
  constexpr uint64_t kNoMark = 0x1434A28F8;
  const uint32_t which = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = which < kMost ? s.gpr[RCX] + 4 + which * sizeof(Mark) : kNoMark;
}
void HasMarkOf(PesState& s) {
  bool yes = false;
  for (uint32_t i = 0; i < At<uint32_t>(s.gpr[RCX]) && !yes; ++i) yes = Marks(s.gpr[RCX])[i].who == uint32_t(s.gpr[RDX]);
  AnswerYes(s, yes);
}
void IsNamedInAMark(PesState& s) {
  const uint32_t man = uint32_t(s.gpr[RDX]);
  bool yes = false;
  for (uint32_t i = 0; i < At<uint32_t>(s.gpr[RCX]) && !yes; ++i) yes = Marks(s.gpr[RCX])[i].one == man || Marks(s.gpr[RCX])[i].other == man;
  AnswerYes(s, yes);
}
void AreBothKnown(PesState& s) {
  const uint64_t pair = s.gpr[RCX];
  AnswerYes(s, At<uint32_t>(pair) != 0 && At<uint32_t>(pair + 4) != kNobody && At<uint32_t>(pair + 8) != kNobody);
}
void ForgetMarks(PesState& s) {
  constexpr int kMen = 17;
  const uint64_t list = s.gpr[RCX];
  At<uint64_t>(list) = 0;
  for (int i = 0; i < kMen; ++i) At<uint32_t>(list + 8 + 4 * i) = kNobody;
  for (const uint64_t at : {0x10, 0x1C, 0x28, 0x34, 0x40}) At<uint32_t>(list + at) = 0;  // the second halves of what PES writes eight bytes wide
  At<uint8_t>(list + 0x4C) = 0;
}

// --- lines and bearings

// (where a bearing is kept, room, by how much)
void ShareOfBearing(PesState& s) {
  At<float>(s.gpr[RDX]) = Into0To360(Into0To360(At<float>(s.gpr[RCX])) / s.x_f32(2));
  s.gpr[RAX] = s.gpr[RDX];
}
// (a line, a place along, the way, a margin): is the place past it?
void IsPastTheLine(PesState& s) {
  const float way = float(int(int8_t(s.gpr[R8])));
  s.gpr[RAX] = way * At<float>(s.gpr[RDX]) > (way * s.x_f32(3) + At<float>(s.gpr[RCX])) * way;
}
void IsOnThePitch(PesState& s) {
  const uint64_t field = At<uint64_t>(TheMain() + kMainField);
  const Place& place = At<Place>(s.gpr[RDX]);
  AnswerYes(s, !(std::fabs(place.along) > At<float>(field)) && !(std::fabs(place.across) > At<float>(field + 4)));
}
void IsBallInTheirHalf(PesState& s) {
  const StackRoom room(s, 0x28);
  const float way = float(int(At<int8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, TheMain(), uint32_t(s.gpr[RDX])) + kTeamForward)));
  const uint64_t ball = CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, At<uint64_t>(TheMain() + 0x40));
  s.gpr[RAX] = way * At<float>(ball) > way * 0.0f;
}
// (-, man, place)
template <bool kByPes>
void DistanceToPlace(PesState& s) {
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const uint64_t place = s.gpr[R8];
  StackRoom room(s, 0x28);
  const uint64_t motion = man <= kLastPlayer ? MotionOfMan(s, man) : 0;
  if (!motion) return AnswerFloat(s, 0.0f);
  if (kByPes) {
    room.JumpTo(pes_fn_140439EF0, motion + kMotionPosition, place);
    return;
  }
  const Place &at = At<Place>(motion + kMotionPosition), &to = At<Place>(place);
  const float across = at.across - to.across, along = at.along - to.along;
  AnswerFloat(s, std::sqrt(across * across + along * along));
}
// The man of a side who stands n-th nearest to a place. (the match's AI, side, x, z, n)
void NthNearestTo(PesState& s) {
  const uint64_t ai = s.gpr[RCX];
  const int64_t side = int32_t(s.gpr[RDX]);
  const Place place{s.x_f32(2), 0.0f, s.x_f32(3)};
  const uint32_t nth = At<uint8_t>(s.gpr[RSP] + kFifth);
  const StackRoom room(s, 0x118);
  uint64_t ranking[26] = {};
  CallFromPesFrame(s, pes_fn_140A794C0, AddressOf(ranking), ai, AddressOf(place), 0);
  s.gpr[RAX] = uint32_t(ranking[side >= 2 || nth >= kTeamSize ? 0 : side * int64_t(kTeamSize) + nth]);
}
// 0 in front, 1 in the middle, 2 far back: 22 and -28 m along, as the side attacks. (the place, the way)
void ThirdOfThePitch(PesState& s) {
  constexpr float kFront_m = 22, kBack_m = -28;
  const float along = float(int(int8_t(s.gpr[RDX]))) * At<float>(s.gpr[RCX]);
  s.gpr[RAX] = !(kBack_m >= along) ? uint32_t(!(along >= kFront_m)) : 2;  // a NaN is the middle third
}
void BearingOfWay(PesState& s) {
  At<float>(s.gpr[RCX]) = int8_t(s.gpr[RDX]) == -1 ? 270.0f : 90.0f;
  s.gpr[RAX] = s.gpr[RCX];
}
// 0x140A4EEF0 and 0x140A4FBC0 with bearing and cone as numbers.
void MenInCone(PesState& s) {
  const uint64_t a = s.gpr[RCX], b = s.gpr[RDX], c = s.gpr[R8], in = s.gpr[RSP];
  const float bearing = Into0To360(s.x_f32(3)), cone = Into0To360(At<float>(in + kFifth)), reach = At<float>(in + kSixth);
  const StackRoom room(s, 0x48);
  CallFromPesFrame(s, pes_fn_140A4EEF0, a, b, c, AddressOf(bearing), AddressOf(cone), 0.0f, reach);
}
void NearestInCone(PesState& s) {
  const uint64_t a = s.gpr[RCX], b = s.gpr[RDX], c = s.gpr[R8], in = s.gpr[RSP];
  const float bearing = Into0To360(s.x_f32(3)), cone = At<float>(in + kFifth), far = At<float>(in + kSixth), near = At<float>(in + kSeventh);
  const uint8_t is_switched = At<uint8_t>(in + kEighth);
  const StackRoom room(s, 0x58);
  CallFromPesFrame(s, pes_fn_140A4FBC0, a, b, c, AddressOf(bearing), AddressOf(cone), far, near, is_switched, 0);
}

// --- restarts and the analysis

constexpr uint64_t kPhase = 0x116C;
template <uint64_t kCounter>
void IsCounting(PesState& s) {
  const uint64_t ai = s.gpr[RCX], match = At<uint64_t>(TheMain() + kMainMatch);
  AnswerYes(s, At<int32_t>(match + kPhase) == 1 && At<int32_t>(At<uint64_t>(ai + kTeamsAnalysis) + kCounter) != 0);
}
// Is a pass on its way, to this man when one is named? (the match's AI, 0 or whom)
void IsAPassOnItsWay(PesState& s) {
  constexpr uint64_t kIsOn = 0x25930, kTo = 0x25934, kFlags = 0x25968;
  const uint64_t analysis = At<uint64_t>(s.gpr[RCX] + kTeamsAnalysis);
  const uint32_t to = uint32_t(s.gpr[RDX]);
  AnswerYes(s, analysis != 0 && At<uint8_t>(analysis + kIsOn) != 0 && (At<uint32_t>(analysis + kFlags) >> 4 & 1) == 0 && (to == 0 || to == At<uint32_t>(analysis + kTo)));
}

// --- a man's step: where he goes this frame

constexpr uint64_t kMan = 0x18, kAt = 0x624, kBody = 0x7D8, kIsHeld = 0xC76D;
void FinishStep(PesState& s, uint64_t him, uint64_t out) {
  CallFromPesFrame(s, pes_fn_14092E7E0, him, uint8_t{1});
  CallFromPesFrame(s, pes_fn_14092F5B0, him, out, uint8_t(At<uint8_t>(him + kIsHeld) == 0));
  CallFromPesFrame(s, pes_fn_14092F320, him, out);
}
void StepAsHeIs(PesState& s) {
  const uint64_t him = s.gpr[RCX], out = s.gpr[RDX];
  StackRoom room(s, 0x28);
  CallFromPesFrame(s, pes_fn_14092E7E0, him, uint8_t{1});
  CallFromPesFrame(s, pes_fn_14092F5B0, him, out, uint8_t(At<uint8_t>(him + kIsHeld) == 0));
  room.JumpTo(pes_fn_14092F320, him, out);
}
// Moved by what a list holds for him. (him, the list, room)
void StepByList(PesState& s) {
  const StackRoom room(s, 0x38);
  constexpr int kFirst = 382;
  const uint64_t him = s.gpr[RCX], out = s.gpr[R8];
  const Place &at = At<Place>(him + kAt), &by = At<Place>(s.gpr[RDX] + (At<int32_t>(him + kMan) + int64_t{kFirst}) * int64_t(sizeof(Place)));
  const Place to{at.along + by.along, at.up + by.up, at.across + by.across};
  CallFromPesFrame(s, pes_fn_141EB5B30, At<uint64_t>(him + kBody), AddressOf(to), uint8_t{1});
  FinishStep(s, him, out);
}
void StepTo(PesState& s, uint64_t him, const Place& to, uint64_t out) {
  CallFromPesFrame(s, pes_fn_1409232C0, him, AddressOf(to), -1.0f);
  FinishStep(s, him, out);
}
void StepInTheMatch(PesState& s) {
  const StackRoom room(s, 0x38);
  const uint64_t him = s.gpr[RCX], out = s.gpr[R8];
  Place to = At<Place>(him + kAt);
  CallFromPesFrame(s, pes_fn_140A597D0, AddressOf(to), At<uint32_t>(him + kMan));
  StepTo(s, him, to, out);
}
template <uint64_t kPart, void (*kPlace)(PesState&)>
void StepInAScene(PesState& s) {
  const StackRoom room(s, 0x38);
  const uint64_t him = s.gpr[RCX], out = s.gpr[R8], part = At<uint64_t>(TheMain() + kPart);
  Place to = At<Place>(him + kAt);
  if (part) CallFromPesFrame(s, kPlace, part, AddressOf(to), At<uint32_t>(him + kMan));
  StepTo(s, him, to, out);
}
void CloseStep(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr uint64_t kFlags = 0x2460, kSkips = 0x1400;
  constexpr uint32_t kOnce = 1u << 19;
  const uint64_t him = s.gpr[RCX], out = s.gpr[RDX];
  CallFromPesFrame(s, pes_fn_14092D580, him, out);
  const uint64_t body = At<uint64_t>(him + kBody);
  if (CallFromPesFrame<bool>(s, pes_fn_1406EC1F0, body)) At<uint8_t>(out + kSkips) = 1;
  if ((At<uint32_t>(body + kFlags) & kOnce) != 0) {
    At<uint8_t>(out + kSkips) = 0;
    At<uint32_t>(body + kFlags) &= ~kOnce;
  }
  At<uint8_t>(out + 0x62) = At<uint8_t>(him + 0xACD0);
}
// (his choice, a kind, where he is to go, whether by another way): which man or ball he goes for while he moves so
void ChooseMotion(PesState& s) {
  constexpr uint32_t kStanding = 17;
  const uint64_t choice = s.gpr[RCX], place = s.gpr[R8], other_way = s.gpr[R9];
  const uint32_t kind = uint32_t(s.gpr[RDX]);
  const StackRoom room(s, 0x38);
  const uint16_t motion = CallFromPesFrame<uint16_t>(s, pes_fn_1406B3D60, At<uint64_t>(choice + 0x40), kind, kind == 11 || kind == 13 ? 0u : ~0u);
  CallFromPesFrame(s, pes_fn_1405BEBD0, At<uint64_t>(choice + 0x38), At<uint32_t>(choice + 4), motion ? uint32_t(motion) : kStanding, place, uint8_t{1}, other_way);
}
// Ten metres or more from the end of his way, and the way is long enough. (his choice, his way)
void IsFarFromTheEnd(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr float kFarSquared_m2 = 100;
  const uint64_t way = s.gpr[RDX], motion = MotionOfMan(s, At<uint32_t>(s.gpr[RCX] + 4));
  const Place &end = At<Place>(CallFromPesFrame<uint64_t>(s, pes_fn_140A76240, way + 0x68)), &at = At<Place>(motion + kMotionPosition);
  const float up = at.up - end.up, across = at.across - end.across, along = at.along - end.along;
  AnswerYes(s, !(kFarSquared_m2 > up * up + along * along + across * across) && !(1.0f > At<float>(way + 0x5E4)));
}
void TakePlaceOfScene(PesState& s) {
  const StackRoom below(s, 0x38);
  constexpr uint64_t kScene = 0xC718, kKept = 0x6C0;
  const uint64_t him = s.gpr[RCX];
  CallFromPesFrame(s, pes_fn_140A01BE0, him + kScene, At<uint32_t>(him + kMan), him + kAt, At<uint64_t>(him + 0x7E0));
  Place room{};
  At<Place>(him + kKept) = At<Place>(CallFromPesFrame<uint64_t>(s, pes_fn_140A00B70, him + kScene, AddressOf(room)));
}
void KeepInPart(PesState& s) {
  const uint64_t him = s.gpr[RCX], what = s.gpr[RDX], where = s.gpr[R8], value_at = s.gpr[RSP] + 0x20;  // its own slot on the stack, as in PES
  s.wr(value_at, uint32_t(s.gpr[R9]), 4);
  const StackRoom room(s, 0x28);
  CallFromPesFrame(s, pes_fn_1405140E0, him + 106128, what, where, value_at);
}
// (him: +4 the man, +0x28 what happens)
void MayBeDisturbed(PesState& s) {  // INF
  const StackRoom room(s, 0x28);
  constexpr int kState = 5, kHappening = 74;
  const uint64_t him = s.gpr[RCX], happening = At<uint64_t>(him + 0x28);
  if (!happening) return AnswerYes(s, false);
  const int state = At<int32_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, TheMain(), At<uint32_t>(him + 4)) + 0x14);
  const uint8_t kind = At<uint8_t>(happening);
  AnswerYes(s, state != 0 ? state == kState : kind < 0xF8 && (kind & 0x7F) == kHappening);
}

}  // namespace

PES_REPLACE_ANSWERS(140A401C0, EarlierOrder, 8)
PES_REPLACE(140A40200, NoteOrder, {s.gpr[RCX], 52})
PES_REPLACE(140A42940, SetOrder, {s.gpr[RCX] + 0xA2A0, 44})
PES_REPLACE(140A429A0, SetOrderWithDetail, {s.gpr[RCX] + 0xA2A0, 44}, {TargetOf(s.gpr[RCX], int32_t(s.gpr[RDX])), kTargetBytes})
PES_REPLACE(140A40820, TakeOrderBack, {s.gpr[RCX] + 0xA2A0, 44}, {TargetOf(s.gpr[RCX], int32_t(s.gpr[RDX])), kTargetBytes})
PES_REPLACE(140A42A40, SetTarget, {TargetOf(s.gpr[RCX], int32_t(s.gpr[RDX])), kTargetBytes})
PES_REPLACE(140A42B50, SetFacing, {TargetOf(s.gpr[RCX], int32_t(s.gpr[RDX])), kTargetBytes})
PES_REPLACE(140A42B80, SetSpeed, {TargetOf(s.gpr[RCX], int32_t(s.gpr[RDX])), kTargetBytes})
PES_REPLACE(140A42A30, SetSure, {TargetOf(s.gpr[RCX], int32_t(s.gpr[RDX])), kTargetBytes})
PES_REPLACE_ANSWERS(140A41B30, IsInAGroup, 1)
PES_REPLACE_ANSWERS(140A41B80, IsThereAGroupOf, 1)
PES_REPLACE_ANSWERS(140A41190, WhichOfTheFour, 4)
PES_REPLACE_ANSWERS(140A41BE0, AreBothNamed<0x7D8C>, 1)
PES_REPLACE_ANSWERS(140A42210, IsOneOfTwoNamed, 1)
PES_REPLACE_ANSWERS(140A40BD0, KeptOrNothing, 8, {s.gpr[RDX], 4})
PES_REPLACE_ANSWERS(140A43710, FlagOfMan, 1)
PES_REPLACE_ANSWERS(140A40000, ComesBefore, 1)
PES_REPLACE_ANSWERS(140A3F310, MarkAt, 8)
PES_REPLACE_ANSWERS(140A3F360, HasMarkOf, 1)
PES_REPLACE_ANSWERS(140A3F390, IsNamedInAMark, 1)
PES_REPLACE_ANSWERS(140A3F3D0, AreBothKnown, 1)
PES_REPLACE(140A3EFE0, ForgetMarks, {s.gpr[RCX], 0x4D})
PES_REPLACE_ANSWERS(140A4C4E0, ShareOfBearing, 8, {s.gpr[RDX], 4})
PES_REPLACE_ANSWERS(140A4C6E0, IsPastTheLine, 4)
PES_REPLACE_ANSWERS(140A4C750, IsOnThePitch, 1)
PES_REPLACE_ANSWERS(140A4CA60, IsBallInTheirHalf, 4)
PES_REPLACE_ANSWERS(140A4D280, DistanceToPlace<true>, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A4DD60, DistanceToPlace<false>, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A4EE60, NthNearestTo, 4)
PES_REPLACE_ANSWERS(140A4F1E0, ThirdOfThePitch, 4)
PES_REPLACE_ANSWERS(140A4F210, BearingOfWay, 8, {s.gpr[RCX], 4})
PES_REPLACE_ANSWERS(140A4F160, MenInCone, 4, {s.gpr[RSP] + kFifth, 4, true})
PES_REPLACE_ANSWERS(140A4FEA0, NearestInCone, 4)
PES_REPLACE_ANSWERS(140A4C680, IsCounting<0x24FE4>, 1)
PES_REPLACE_ANSWERS(140A4C6B0, IsCounting<0x24FE0>, 1)
PES_REPLACE_ANSWERS(140A4C540, IsAPassOnItsWay, 1)
PES_REPLACE(140926690, StepAsHeIs)
PES_REPLACE(140926890, StepByList)
PES_REPLACE(140926940, StepInTheMatch)
PES_REPLACE(1409269C0, (StepInAScene<0x310, pes_fn_140A6A660>))
PES_REPLACE(140926A60, (StepInAScene<0x3B0, pes_fn_140A43190>))
PES_REPLACE(14092F320, CloseStep, {s.gpr[RDX] + 0x62, 1}, {s.gpr[RDX] + 0x1400, 1}, {At<uint64_t>(s.gpr[RCX] + kBody) + 0x2460, 4})
PES_REPLACE(14096F930, ChooseMotion, {s.gpr[R8], sizeof(Place)}, {s.gpr[R9], 1})
PES_REPLACE_ANSWERS(1409F4CA0, IsFarFromTheEnd, 1)
PES_REPLACE(1409F4D40, TakePlaceOfScene, {s.gpr[RCX] + 0x6C0, 12})
PES_REPLACE(1409F5240, KeepInPart, {s.gpr[R8], 0x1A00})  // what the man is told; nobody reads an answer
PES_REPLACE_ANSWERS(1409FBB40, MayBeDisturbed, 1)
