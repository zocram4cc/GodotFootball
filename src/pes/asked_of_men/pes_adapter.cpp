// Who is who: a player's sheet, his style and abilities, which man on the pitch a player is, and what the referee's strip holds for a side.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"

#define PES_FUNCTIONS(X)                                                                                                                       \
  X(140A489D0) X(140A489F0) X(140A48A30) X(140A3B140) X(140A3B110) X(140A3B320) X(140A3AEE0) X(140A3D4F0) X(140A60500) X(140A60530)            \
  X(14124DAD0) X(140A61F40) X(1408CB0B0) X(140A63DA0) X(140A627E0) X(140A6DE20)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::StackRoom;
using namespace pes::touch;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };
constexpr uint32_t kLastPlayer = 21, kNoMan = 255;
constexpr int kSides = 2;

struct Player {  // a player of the match, by side and his number in the squad
  int32_t side, id;
};
struct Place {
  float along, up, across;
};
uint64_t TheMain() { return At<uint64_t>(kMatchMain); }
int SideOfPlayer(int32_t man) { return man >= int32_t(kTeamSize) && man < int32_t(kPlayers); }
uint32_t NumberOf(uint32_t man) { return man <= kLastPlayer ? man % kTeamSize : 0; }
uint64_t SquadOf(PesState& s, int side) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, TheMain(), side); }
uint64_t TeamOf(PesState& s, int side) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, TheMain(), side); }
void AnswerFloat(PesState& s, float value) { s.xmm[0][0] = 0, s.xmm[0][1] = 0, s.set_x_f32(0, value); }
void AnswerYes(PesState& s, bool yes) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(yes); }

// --- a number from his sheet

// (-, man, which)
void OfHisSheet(PesState& s) {
  const StackRoom room(s, 0x28);
  const int32_t man = int32_t(s.gpr[RDX]);
  const int64_t which = int32_t(s.gpr[R8]);
  const uint64_t sheet = CallFromPesFrame<uint64_t>(s, pes_fn_140A3B140, SquadOf(s, SideOfPlayer(man)), man);
  s.gpr[RAX] = At<uint8_t>(sheet + which);
}
uint64_t ConditionOf(PesState& s, uint64_t record) { return CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, record); }
// (his record, which)
void OfHisRecord(PesState& s) {
  const StackRoom room(s, 0x28);
  const int64_t which = int32_t(s.gpr[RDX]);
  s.gpr[RAX] = At<uint8_t>(ConditionOf(s, s.gpr[RCX]) + which);
}
// (-, side, number, which)
void OfHisRecordByNumber(PesState& s) {
  const StackRoom room(s, 0x28);
  const int man = int32_t(s.gpr[RDX]) * int(kTeamSize) + int32_t(s.gpr[R8]);
  const int64_t which = int32_t(s.gpr[R9]);
  s.gpr[RAX] = At<uint8_t>(ConditionOf(s, CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, TheMain(), man)) + which);
}
// The mean of two of them. (his record, one, the other)
void MeanOfTwo(PesState& s) {
  const StackRoom room(s, 0x28);
  const uint64_t of = s.gpr[RCX];
  const uint32_t one = uint32_t(s.gpr[RDX]), other = uint32_t(s.gpr[R8]);
  const uint32_t first = CallFromPesFrame<uint8_t>(s, pes_fn_140A61F40, of, one);
  s.gpr[RAX] = (first + CallFromPesFrame<uint8_t>(s, pes_fn_140A61F40, of, other)) / 2;
}
constexpr uint64_t kOne = 0x31, kOther = 0x2C;  // OPEN which two abilities
// 0x140A6DE20 with two of his numbers. (man, -, what for)
void FromTwoAbilities(PesState& s) {
  const uint32_t man = uint32_t(s.gpr[RCX]), what_for = uint32_t(s.gpr[R8]);
  StackRoom room(s, 0x28);
  const uint64_t condition = ConditionOf(s, CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, TheMain(), man));
  room.JumpTo(pes_fn_140A6DE20, float(int(At<uint8_t>(condition + kOne))), float(int(At<uint8_t>(condition + kOther))), what_for);
}
// The same less a hundredth of the first. (his record, what for)
void FromTwoAbilitiesLess(PesState& s) {
  const StackRoom room(s, 0x38);
  constexpr float kHundred = 100;
  const uint32_t what_for = uint32_t(s.gpr[RDX]);
  const uint64_t condition = ConditionOf(s, s.gpr[RCX]);
  const float one = float(int(At<uint8_t>(condition + kOne)));
  AnswerFloat(s, CallFromPesFrame<float>(s, pes_fn_140A6DE20, one, float(int(At<uint8_t>(condition + kOther))), what_for) - one / kHundred);
}
// (man, which, squad): one of his 64 skills (INF)
void HasSkill(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr uint64_t kSkills = 0x40;
  const uint32_t which = uint32_t(s.gpr[RDX]);
  const uint64_t sheet = CallFromPesFrame<uint64_t>(s, pes_fn_140A3B140, s.gpr[R8], uint32_t(s.gpr[RCX]));
  AnswerYes(s, (At<uint64_t>(sheet + kSkills) >> (which & 63) & 1) != 0);
}
// Does he play in this style where he stands now (0x1408CB0B0)? (his number, style, squad, team)
void PlaysInStyle(PesState& s, int number) {
  const uint32_t style = uint32_t(s.gpr[RDX]);
  const uint32_t place_kind = At<uint32_t>(s.gpr[R9] + kTeamPlaceKinds + (number < int(kTeamSize) ? 4 * int64_t(number) : 0));
  StackRoom room(s, 0x28);
  const uint64_t sheet = CallFromPesFrame<uint64_t>(s, pes_fn_140A3B110, s.gpr[R8], number);
  room.JumpTo(pes_fn_1408CB0B0, sheet, style, place_kind);
}
void NumberPlaysInStyle(PesState& s) { PlaysInStyle(s, int32_t(s.gpr[RCX])); }
void ManPlaysInStyle(PesState& s) { PlaysInStyle(s, int(NumberOf(uint32_t(s.gpr[RCX])))); }
// (-, man): 0 goalkeeper; 10 for nobody
void PlaceKindOfMan(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr uint32_t kNone = 10;
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = man > kLastPlayer ? kNone : At<uint32_t>(TeamOf(s, SideOfPlayer(int32_t(man))) + kTeamPlaceKinds + 4 * NumberOf(man));
}
// Place kinds 1 and 3.
void IsKindOneOrThree(PesState& s) { AnswerYes(s, int32_t(s.gpr[RCX]) == 1 || int32_t(s.gpr[RCX]) == 3); }

// --- players and men on the pitch

uint32_t ManOf(PesState& s, uint64_t squad, int32_t id) { return squad ? CallFromPesFrame<uint32_t>(s, pes_fn_140A3B320, squad, id) : kNoMan; }
uint32_t ManOfPlayer(PesState& s, Player player) { return player.side >= kSides ? kNoMan : ManOf(s, SquadOf(s, player.side), player.id); }
Player PlayerIn(uint64_t both) { return {int32_t(both), int32_t(both >> 32)}; }
// (the squad, the player)
void ManOfPlayerInSquad(PesState& s) {
  const StackRoom room(s, 0x28);
  const uint64_t squad = s.gpr[RCX];
  uint64_t both = s.gpr[RDX];
  uint32_t man = kNoMan;
  if (squad && CallFromPesFrame<bool>(s, pes_fn_140A60530, uint64_t(reinterpret_cast<uintptr_t>(&both))) && At<int32_t>(squad) == PlayerIn(both).side)
    man = ManOf(s, squad, PlayerIn(both).id);
  s.gpr[RAX] = man;
}
void ManOfIdInSquad(PesState& s) {
  const uint64_t squad = s.gpr[RCX];
  s.gpr[RAX] = squad ? StackRoom(s, 0).JumpTo<uint32_t>(pes_fn_140A3B320, squad, int32_t(s.gpr[RDX])) : kNoMan;
}
void ManOfPlayerGiven(PesState& s) {
  const StackRoom room(s, 0x28);
  s.gpr[RAX] = ManOfPlayer(s, PlayerIn(s.gpr[RDX]));
}
void ManOfSideAndId(PesState& s) {
  const int32_t side = int32_t(s.gpr[RDX]), id = int32_t(s.gpr[R8]);
  StackRoom room(s, 0x28);
  const uint64_t squad = side >= kSides ? 0 : SquadOf(s, side);
  s.gpr[RAX] = squad ? room.JumpTo<uint32_t>(pes_fn_140A3B320, squad, id) : kNoMan;
}
void IsPlayerOnThePitch(PesState& s) {
  const StackRoom room(s, 0x28);
  AnswerYes(s, ManOfPlayer(s, PlayerIn(s.gpr[RDX])) <= kLastPlayer);
}

void NoPlayer(PesState& s) { CallFromPesFrame(s, pes_fn_140A60500); }
// Which player a man on the pitch is. (the squad, the man)
void PlayerOfMan(PesState& s, uint64_t squad, int32_t man) {
  constexpr int kSquad = 40;
  if (!squad) return NoPlayer(s);
  const int side = SideOfPlayer(man);
  const int place = CallFromPesFrame<int>(s, pes_fn_140A3AEE0, squad, man);
  if (place >= kSquad || At<int32_t>(squad) != side) return NoPlayer(s);
  uint64_t player = 0;
  CallFromPesFrame(s, pes_fn_140A3D4F0, uint64_t(reinterpret_cast<uintptr_t>(&player)), side, place);
  s.gpr[RAX] = player;
}
void PlayerOfManInSquad(PesState& s) {
  const StackRoom room(s, 0x28);
  PlayerOfMan(s, s.gpr[RCX], int32_t(s.gpr[RDX]));
}
void PlayerOfManGiven(PesState& s, int32_t man) {
  if (uint32_t(man) > kLastPlayer) return NoPlayer(s);
  PlayerOfMan(s, SquadOf(s, SideOfPlayer(man)), man);
}
void PlayerOfManOnThePitch(PesState& s) {
  const StackRoom room(s, 0x28);
  PlayerOfManGiven(s, int32_t(s.gpr[RDX]));
}
void PlayerOfNumber(PesState& s) {
  const StackRoom room(s, 0x28);
  PlayerOfManGiven(s, int32_t(s.gpr[RDX]) * int(kTeamSize) + int32_t(s.gpr[R8]));
}

// (the match's AI, man, a switch): has he the ball?
void IsTheManOnTheBall(PesState& s) {
  const StackRoom room(s, 0x28);
  const uint64_t ai = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]), with = uint32_t(s.gpr[R8]);
  AnswerYes(s, man <= kLastPlayer && CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, ai, with) == man);
}
// 0x140A63DA0 when nobody wants what it writes down. (two of its own, a switch)
void AskWithoutDetail(PesState& s) {
  const StackRoom room(s, 0x28);
  uint64_t detail[2] = {};
  CallFromPesFrame(s, pes_fn_140A63DA0, s.gpr[RCX], s.gpr[RDX], uint64_t(reinterpret_cast<uintptr_t>(detail)), uint8_t(s.gpr[R8]));
}

// --- a side

// -1 for side 0, 1 for side 1, 0 for none.
void SignOfSide(PesState& s) { AnswerFloat(s, int32_t(s.gpr[RCX]) == 0 ? -1.0f : int32_t(s.gpr[RCX]) == 1 ? 1.0f : 0.0f); }
// (room, -, side)
void OwnGoal(PesState& s) {
  const StackRoom room(s, 0x38);
  const uint64_t out = s.gpr[RCX];
  const float half_length = At<float>(At<uint64_t>(TheMain() + kMainField));
  const float way = float(int(At<int8_t>(TeamOf(s, int32_t(s.gpr[R8])) + kTeamForward)));
  At<Place>(out) = {-(way * half_length), 0.0f, 0.0f};
  s.gpr[RAX] = out;
}
// The side's man with order 58 (OPEN), 255 for none. (-, side)
void ManWithOrder58(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr uint64_t kOrders = 0xA2A0;
  constexpr int kOrder = 58;
  const int side = int32_t(s.gpr[RDX]);
  const uint64_t team = TeamOf(s, side);
  s.gpr[RAX] = kNoMan;
  for (int number = int(kTeamSize) - 1; number >= 0; --number)
    if (At<int32_t>(team + kOrders + 4 * number) == kOrder) s.gpr[RAX] = uint32_t(side * int(kTeamSize) + number);
}

// --- what the analysis holds for the side that looks towards this end (dl == 1) or the other

template <uint64_t kForOne, uint64_t kForOther>
void NumberByEnd(PesState& s) {
  AnswerFloat(s, At<float>(s.gpr[RCX] + (uint8_t(s.gpr[RDX]) == 1 ? kForOne : kForOther)));
}
template <uint64_t kForOne, uint64_t kForOther>
void WhereByEnd(PesState& s) {
  s.gpr[RAX] = s.gpr[RCX] + (uint8_t(s.gpr[RDX]) == 1 ? kForOne : kForOther);
}

// --- strips of two metres across the pitch

constexpr float kStrip_m = 2;
constexpr int kStrips = 33;
// Which strip, counted from an edge, a place lies in: the nearest one. (the edge, the place)
void StripOfPlace(PesState& s) {
  const float across = At<Place>(s.gpr[RDX]).across;
  float line = s.x_f32(0), nearest = 200;
  int strip = 0;
  for (int i = 0; i < kStrips; ++i) {
    line += -kStrip_m;
    const float off = std::fabs(across - line);
    if (!(nearest > off)) break;
    nearest = off, strip = i;
  }
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(strip);
}
void LineOfStrip(PesState& s) {
  const float strip = float(int(int8_t(s.gpr[RDX])));
  s.set_x_f32(0, s.x_f32(0) - kStrip_m - (strip + strip));
}
// (a row of them, -, how far off second)
void FromRowOfStrips(PesState& s) {
  const float off = s.x_f32(1);
  const uint16_t strip = off >= 1.0f ? uint16_t(int64_t((off - 1.0f) * 0.5f)) : 0;
  s.gpr[RAX] = At<uint8_t>(s.gpr[RCX] + strip);
}
// (-, of two numbers the second, unless it is 0 or not asked for)
void SecondIfThere(PesState& s) {
  const uint32_t first = At<uint32_t>(s.gpr[RCX] + 0x24), second = At<uint32_t>(s.gpr[RCX] + 0x28);
  s.gpr[RAX] = uint8_t(s.gpr[RDX]) != 0 && second != 0 ? second : first;
}
void Never(PesState& s) { AnswerYes(s, false); }

}  // namespace

PES_REPLACE_ANSWERS(140A61E00, OfHisSheet, 4)
PES_REPLACE_ANSWERS(140A61E50, OfHisRecord, 4)
PES_REPLACE_ANSWERS(140A61E70, OfHisRecordByNumber, 4)
PES_REPLACE_ANSWERS(140A62140, MeanOfTwo, 4)
PES_REPLACE_ANSWERS(140A6DF00, FromTwoAbilities, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A6DF70, FromTwoAbilitiesLess, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A64230, HasSkill, 1)
PES_REPLACE_ANSWERS(140A63FE0, NumberPlaysInStyle, 1)
PES_REPLACE_ANSWERS(140A64030, ManPlaysInStyle, 1)
PES_REPLACE_ANSWERS(140A62D20, PlaceKindOfMan, 4)
PES_REPLACE_ANSWERS(140A63940, IsKindOneOrThree, 1)
PES_REPLACE_ANSWERS(140A62E40, ManOfPlayerInSquad, 4)
PES_REPLACE_ANSWERS(140A62E90, ManOfIdInSquad, 4)
PES_REPLACE_ANSWERS(140A62EA0, ManOfPlayerGiven, 4)
PES_REPLACE_ANSWERS(140A62EE0, ManOfSideAndId, 4)
PES_REPLACE_ANSWERS(140A63830, IsPlayerOnThePitch, 1)
PES_REPLACE_ANSWERS(140A62F20, PlayerOfManInSquad, 8)
PES_REPLACE_ANSWERS(140A62F90, PlayerOfNumber, 8)
PES_REPLACE_ANSWERS(140A62FE0, PlayerOfManOnThePitch, 8)
PES_REPLACE_ANSWERS(140A63F80, IsTheManOnTheBall, 1)
PES_REPLACE_ANSWERS(140A63F60, AskWithoutDetail, 1)
PES_REPLACE_ANSWERS(140A621D0, SignOfSide, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A62780, OwnGoal, 8, {s.gpr[RCX], 12})
PES_REPLACE_ANSWERS(140A62960, ManWithOrder58, 4)
PES_REPLACE_ANSWERS(140A71220, (NumberByEnd<0x228E8, 0x228E0>), pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A71240, (NumberByEnd<0x228E0, 0x228E8>), pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A71460, (NumberByEnd<0x228E4, 0x228DC>), pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A71480, (NumberByEnd<0x228DC, 0x228E4>), pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A71520, (NumberByEnd<0x228D8, 0x228D4>), pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A71540, (NumberByEnd<0x228D4, 0x228D8>), pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A71440, (WhereByEnd<0x22A7C, 0x22C64>), 8)
PES_REPLACE_ANSWERS(140A714E0, (WhereByEnd<0x22B9C, 0x229B4>), 8)
PES_REPLACE_ANSWERS(140A71500, (WhereByEnd<0x229B4, 0x22B9C>), 8)
PES_REPLACE_ANSWERS(140A71560, StripOfPlace, 1)
PES_REPLACE_ANSWERS(140A71990, LineOfStrip, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A72180, FromRowOfStrips, 4)
PES_REPLACE_ANSWERS(140A73E40, SecondIfThere, 4)
PES_REPLACE_ANSWERS(140A64680, Never, 1)
