// Where PES keeps the match's parts: teams, squads, men and events, and who of a squad stands on the pitch.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"

void pes_fn_140A60500(PesState& s);
void pes_fn_140A62EA0(PesState& s);
void pes_fn_140A3C070(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::StackRoom;
using namespace pes::touch;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };
constexpr uint32_t kLastPlayer = 21, kNone = 255;
constexpr int kNumbers = int(kTeamSize);
struct Place {
  float along, up, across;
};
void AnswerYes(PesState& s, bool yes) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(yes); }
void AnswerByte(PesState& s, uint32_t value) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(value & 0xFF); }

// --- the parts of the match: one list after another of handles; the first for a wrong number

constexpr uint64_t kHandleBytes = 40;
template <uint64_t kFrom, uint32_t kCount>
void PartOfMatch(PesState& s) {
  const uint32_t which = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = At<uint64_t>(s.gpr[RCX] + kFrom + (which < kCount ? which * kHandleBytes : 0));
}

// --- a squad: whose, who stands at each number (the first eleven are on the pitch), and the 40 players

constexpr uint32_t kSquad = 40;
constexpr uint64_t kNumberToPlayer = 4, kPlayers_ = 0xA8, kPlayerBytes = 296, kPlayerId = 0x30, kSheet = 0x38, kNoPlayer = 0x14351AE30;
int32_t SideOfMan(int32_t man) { return man >= kNumbers && man <= int32_t(kLastPlayer); }
int32_t PlayerAtNumber(uint64_t squad, int64_t number) { return At<int32_t>(squad + kNumberToPlayer + 4 * number); }
uint64_t Player(uint64_t squad, int64_t which) { return squad + kPlayers_ + (uint64_t(which) < kSquad ? which * kPlayerBytes : 0); }
uint64_t PlayerWithNumber(uint64_t squad, int32_t number) { return number < int32_t(kSquad) ? Player(squad, PlayerAtNumber(squad, number)) : squad + kPlayers_; }
// Who of the squad wears a number.
void WhoAtNumber(PesState& s) {
  const uint32_t number = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = number < kSquad ? uint32_t(PlayerAtNumber(s.gpr[RCX], number)) : kNone;
}
void WhoIsTheMan(PesState& s) {
  const int32_t man = int32_t(s.gpr[RDX]);
  const int number = uint32_t(man) <= kLastPlayer ? man % kNumbers : 0;
  s.gpr[RAX] = At<int32_t>(s.gpr[RCX]) != SideOfMan(man) ? kNone : uint32_t(PlayerAtNumber(s.gpr[RCX], number));
}
void PlayerRecord(PesState& s) {
  const uint32_t which = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = Player(s.gpr[RCX], which);
}
void PlayerRecordOfNumber(PesState& s) { s.gpr[RAX] = PlayerWithNumber(s.gpr[RCX], int32_t(s.gpr[RDX])); }
void SheetOfNumber(PesState& s) { s.gpr[RAX] = PlayerWithNumber(s.gpr[RCX], int32_t(s.gpr[RDX])) + kSheet; }
// The sheet of a man on the pitch; the squad's first for a man of the other side.
void SheetOfMan(PesState& s) {
  const uint64_t squad = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  const bool is_ours = uint32_t(man) <= kLastPlayer && At<int32_t>(squad) == SideOfMan(man);
  s.gpr[RAX] = (is_ours ? PlayerWithNumber(squad, man % kNumbers) : squad + kPlayers_) + kSheet;
}
uint32_t NumberOfPlayer(uint64_t squad, int32_t which) {
  if (uint32_t(which) < kSquad)
    for (uint32_t number = 0; number < kSquad; ++number)
      if (PlayerAtNumber(squad, number) == which) return number;
  return kNone;
}
void NumberOf(PesState& s) { s.gpr[RAX] = NumberOfPlayer(s.gpr[RCX], int32_t(s.gpr[RDX])); }
// Which man on the pitch he is; 255 for one on the bench.
void ManOnThePitch(PesState& s) {
  const uint32_t number = NumberOfPlayer(s.gpr[RCX], int32_t(s.gpr[RDX]));
  s.gpr[RAX] = number < uint32_t(kNumbers) ? uint32_t(At<int32_t>(s.gpr[RCX]) * kNumbers) + number : kNone;
}
void IdOfPlayer(PesState& s) {
  At<uint64_t>(s.gpr[RDX]) = At<uint64_t>(s.gpr[RCX] + kPlayerId);
  s.gpr[RAX] = s.gpr[RDX];
}
// (the squad, room, a number)
void IdOfNumber(PesState& s) {
  const uint64_t squad = s.gpr[RCX];
  const uint32_t number = uint32_t(s.gpr[R8]);
  const bool is_there = number < kSquad && PlayerAtNumber(squad, number) < int32_t(kSquad);
  At<uint64_t>(s.gpr[RDX]) = At<uint64_t>(is_there ? PlayerWithNumber(squad, int32_t(number)) + kPlayerId : kNoPlayer);
  s.gpr[RAX] = s.gpr[RDX];
}
void IsAPlayer(PesState& s) {
  const uint64_t id = At<uint64_t>(s.gpr[RCX] + kPlayerId), none = At<uint64_t>(kNoPlayer);
  const bool same_second = id >> 32 == none >> 32;
  AnswerYes(s, !(same_second && (none >> 32 == 0 || uint16_t(id) == uint16_t(none))));
}

// --- who is on the pitch

bool IsOnThePitch(uint64_t match, int64_t man) { return uint64_t(man) <= kLastPlayer && At<uint8_t>(match + kMatchOnPitch + man) != 0; }
uint32_t MenOnThePitch(uint64_t match, int64_t first, int64_t count) {
  uint32_t men = 0;
  for (int64_t man = first; man < first + count; ++man) men += IsOnThePitch(match, man);
  return men;
}
void MenOfSide(PesState& s) { s.gpr[RAX] = MenOnThePitch(s.gpr[RCX], int64_t(int32_t(s.gpr[RDX])) * kNumbers, kNumbers); }
// How many of his side's men on the pitch come before him; 255 when he is off.
void PlaceAmongHisSide(PesState& s) {
  const uint64_t match = s.gpr[RCX];
  const int64_t man = int32_t(s.gpr[RDX]);
  AnswerByte(s, IsOnThePitch(match, man) ? MenOnThePitch(match, man - man % kNumbers, man % kNumbers) : kNone);
}

// --- the match

constexpr uint64_t kRestart = 0x1554, kNamedCount = 0x1486, kNamed = 0x1488, kPhase = 0x116C;
// At a restart of kind 5: the men it names (who comes to the corner, INF).
int PlaceAmongNamed(uint64_t match, uint32_t man) {
  constexpr int kWithNames = 5;
  if (At<int32_t>(match + kRestart) != kWithNames) return -1;
  for (int i = 0; i < At<uint8_t>(match + kNamedCount); ++i)
    if (At<uint32_t>(match + kNamed + 4 * i) == man) return i;
  return -1;
}
void WhichOfTheNamed(PesState& s) { AnswerByte(s, uint32_t(PlaceAmongNamed(s.gpr[RCX], uint32_t(s.gpr[RDX])))); }
void IsNamed(PesState& s) { AnswerYes(s, PlaceAmongNamed(s.gpr[RCX], uint32_t(s.gpr[RDX])) >= 0); }
void IsOneOfTheTwo(PesState& s) {
  constexpr uint64_t kTwo = 0x173C;
  const uint32_t man = uint32_t(s.gpr[RDX]);
  AnswerYes(s, At<uint32_t>(s.gpr[RCX] + kTwo) == man || At<uint32_t>(s.gpr[RCX] + kTwo + 4) == man);
}
void IsPlayOnOrAboutToBe(PesState& s) {  // INF
  const int phase = At<int32_t>(s.gpr[RCX] + kPhase);
  AnswerYes(s, phase == 1 || (phase == 2 && At<int32_t>(s.gpr[RCX] + 0x1574) == 1));
}
void KeepTwice(PesState& s) {
  const Place place = At<Place>(s.gpr[RDX]);
  At<Place>(s.gpr[RCX] + 0x14) = At<Place>(s.gpr[RCX] + 0x08) = place;
}
void SumOfTwoParts(PesState& s) {
  const StackRoom room(s, 0x28);
  const uint64_t of = s.gpr[RCX];
  const float one = CallFromPesFrame<float>(s, pes_fn_140A3C070, of);
  s.set_x_f32(0, one + At<float>(of + 0xC));
}

// --- events: ten lists of the last eight

constexpr uint64_t kListBytes = 6408, kListCount = 0x1900, kListHead = 0x1904, kEventBytes = 800;
constexpr uint64_t kNoEvent = 0x1436F3A40, kNoEventsPart = 0x1436F3D60, kNow = 0x180698;
constexpr int kLists = 10, kKept = 8, kNoKind = 55;
uint64_t EventOf(uint64_t events, int64_t list, uint32_t nth) {
  const uint64_t at = events + list * int64_t(kListBytes);
  if (At<uint32_t>(at + kListCount) <= nth) return kNoEvent;
  const int32_t slot = int32_t(At<uint32_t>(at + kListHead) - nth);
  return at + int64_t(slot < 0 ? slot + kKept : slot) * int64_t(kEventBytes);
}
bool IsEvent(uint64_t event) { return At<int32_t>(event) != kNoKind; }
// (the events, the list, n)
void NthEvent(PesState& s) {
  const int list = int32_t(s.gpr[RDX]);
  s.gpr[RAX] = list < kLists ? EventOf(s.gpr[RCX], list, uint32_t(s.gpr[R8])) : kNoEvent;
}
void EventsInList(PesState& s) {
  const int64_t list = int32_t(s.gpr[RDX]);
  s.gpr[RAX] = list < kLists ? At<uint32_t>(s.gpr[RCX] + list * int64_t(kListBytes) + kListCount) : 0;
}
// The state of the ball (0: now; 1 and more: before). (the events, n)
void NthBallState(PesState& s) {
  constexpr uint64_t kItsPart = 20;
  const uint32_t nth = uint32_t(s.gpr[RDX]);
  if (nth == 0) {
    s.gpr[RAX] = s.gpr[RCX] + kNow;
    return;
  }
  const uint64_t event = EventOf(s.gpr[RCX], 0, nth);
  s.gpr[RAX] = IsEvent(event) ? event + kItsPart : kNoEventsPart;
}
// Of the n-th latest touch (list 1): a number of it, or 0.
template <uint64_t kWhat>
void OfTouch(PesState& s) {
  const uint64_t event = EventOf(s.gpr[RCX], 1, uint32_t(s.gpr[RDX]));
  s.gpr[RAX] = IsEvent(event) ? At<uint32_t>(event + kWhat) : 0;
}
void GivePlayer(PesState& s, uint64_t out, uint64_t player_at) {
  At<uint64_t>(out) = player_at ? At<uint64_t>(player_at) : CallFromPesFrame<uint64_t>(s, pes_fn_140A60500);
  s.gpr[RAX] = out;
}
// (the events, room, n)
void WhoTouched(PesState& s) {
  const StackRoom room(s, 0x28);
  const uint64_t event = EventOf(s.gpr[RCX], 1, uint32_t(s.gpr[R8]));
  GivePlayer(s, s.gpr[RDX], IsEvent(event) ? event + 0x1C : 0);
}
// Who has the ball in states 1 to 3 and 16. (the events, room)
void WhoHasTheBall(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr uint64_t kWho = 0x1806D0;
  const uint32_t state = At<uint32_t>(s.gpr[RCX] + kNow);
  GivePlayer(s, s.gpr[RDX], state - 1u <= 2u || state == 16 ? s.gpr[RCX] + kWho : 0);
}
// The latest event of one of 55 kinds.
void LatestOfKind(PesState& s) {
  constexpr uint64_t kByKind = 0x1C258, kKindBytes = 808, kCount = 0x320, kHead = 0x324;
  const int64_t kind = int32_t(s.gpr[RDX]);
  const uint64_t at = s.gpr[RCX] + kByKind + kind * int64_t(kKindBytes);
  if (kind >= kNoKind || At<uint32_t>(at + kCount) == 0) {
    s.gpr[RAX] = kNoEvent;
    return;
  }
  const int32_t head = At<int32_t>(at + kHead);
  s.gpr[RAX] = at + int64_t(head < 0 ? head + 1 : head) * int64_t(kEventBytes);
}

}  // namespace

PES_REPLACE_ANSWERS(140A48A30, (PartOfMatch<0x1928, 2>), 8)   // teams
PES_REPLACE_ANSWERS(140A489D0, (PartOfMatch<0x1978, 2>), 8)   // squads
PES_REPLACE_ANSWERS(140A48910, (PartOfMatch<0x19C8, 26>), 8)
PES_REPLACE_ANSWERS(140A48A10, (PartOfMatch<0x1DD8, 26>), 8)  // motions, the referees' too
PES_REPLACE_ANSWERS(140A489A0, (PartOfMatch<0x21E8, 26>), 8)
PES_REPLACE_ANSWERS(140A489F0, (PartOfMatch<0x25F8, 22>), 8)  // the men's records
PES_REPLACE_ANSWERS(140A3AE30, WhoAtNumber, 4)
PES_REPLACE_ANSWERS(140A3AEE0, WhoIsTheMan, 4)
PES_REPLACE_ANSWERS(140A3AF30, PlayerRecord, 8)
PES_REPLACE_ANSWERS(140A3AF60, PlayerRecordOfNumber, 8)
PES_REPLACE_ANSWERS(140A3B110, SheetOfNumber, 8)
PES_REPLACE_ANSWERS(140A3B140, SheetOfMan, 8)
PES_REPLACE_ANSWERS(140A3B000, NumberOf, 4)
PES_REPLACE_ANSWERS(140A3B320, ManOnThePitch, 4)
PES_REPLACE_ANSWERS(140A3B1E0, IdOfPlayer, 8, {s.gpr[RDX], 8})
PES_REPLACE_ANSWERS(140A3B250, IdOfNumber, 8, {s.gpr[RDX], 8})
PES_REPLACE_ANSWERS(140A3B520, IsAPlayer, 1)
PES_REPLACE_ANSWERS(140A3BFC0, MenOfSide, 4)
PES_REPLACE_ANSWERS(140A3BF10, PlaceAmongHisSide, 1)
PES_REPLACE_ANSWERS(140A3C1C0, WhichOfTheNamed, 1)
PES_REPLACE_ANSWERS(140A3C9B0, IsNamed, 1)
PES_REPLACE_ANSWERS(140A3C8F0, IsOneOfTheTwo, 1)
PES_REPLACE_ANSWERS(140A3C950, IsPlayOnOrAboutToBe, 1)
PES_REPLACE(140A3CD10, KeepTwice, {s.gpr[RCX] + 8, 24})
PES_REPLACE_ANSWERS(140A3C050, SumOfTwoParts, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A3E150, NthEvent, 8)
PES_REPLACE_ANSWERS(140A3E8C0, EventsInList, 4)
PES_REPLACE_ANSWERS(140A3E190, NthBallState, 8)
PES_REPLACE_ANSWERS(140A3E790, OfTouch<0x18>, 4)
PES_REPLACE_ANSWERS(140A3E840, OfTouch<0x14>, 4)
PES_REPLACE_ANSWERS(140A3E7D0, WhoTouched, 8, {s.gpr[RDX], 8})
PES_REPLACE_ANSWERS(140A3E900, WhoHasTheBall, 8, {s.gpr[RDX], 8})
PES_REPLACE_ANSWERS(140A3E940, LatestOfKind, 8)
