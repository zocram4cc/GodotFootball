// What PES notes down tightly packed and reads again: events with their numbers, places to the sixteenth of a metre, the clock, the ball's way.
#include <bit>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"

void pes_fn_140A60520(PesState& s);
void pes_fn_140A6A020(PesState& s);
void pes_fn_140A6A200(PesState& s);
void pes_fn_141E532D0(PesState& s);
void pes_fn_140A3E8A0(PesState& s);
void pes_fn_140A74DB0(PesState& s);
void pes_fn_140A94DA0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::StackRoom;
using namespace pes::touch;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };
struct Place {
  float along, up, across;
};
void AnswerFloat(PesState& s, float value) { s.xmm[0][0] = 0, s.xmm[0][1] = 0, s.set_x_f32(0, value); }
void AnswerYes(PesState& s, bool yes) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(yes); }
void Zero(uint64_t at, uint64_t bytes) { std::memset(reinterpret_cast<void*>(at), 0, bytes); }

// --- packed notes: a share is kept in 127ths, a length in hundredths

constexpr float kShare = 127, kHundredths = 100;
constexpr uint64_t kKinds = 0x1426468F0, kKindBytes = 20;
int32_t SizeOfKind(int kind) { return At<int32_t>(kKinds + 4 + kind * int64_t(kKindBytes)); }
void FirstOfKind(PesState& s) { s.gpr[RAX] = At<uint32_t>(kKinds + int32_t(s.gpr[RCX]) * int64_t(kKindBytes)); }
void SecondOfKind(PesState& s) { s.gpr[RAX] = uint32_t(SizeOfKind(int32_t(s.gpr[RCX]))); }

struct Unpack {
  explicit Unpack(PesState& s) : from(s.gpr[RCX]), to(s.gpr[RDX]) { s.gpr[RAX] = to; }
  uint8_t Byte(int at) const { return At<uint8_t>(from + at); }
  float Share(int at) const { return float(int(Byte(at))) / kShare; }
  float Whole(int at) const { return float(int(At<uint16_t>(from + at))); }
  void Put(int at, float value) const { At<float>(to + at) = value; }
  void Put(int at, uint8_t value) const { At<uint8_t>(to + at) = value; }
  uint64_t from, to;
};
void TwoBytes(PesState& s) {
  const Unpack u(s);
  u.Put(0, u.Byte(4));
  u.Put(1, u.Byte(5));  // read after the first write, as PES has it
}
// Kind 7 only; empty for the others.
void UnpackSeven(PesState& s) {
  const Unpack u(s);
  constexpr int kHighestKind = 0xF8, kSeven = 7;
  const int kind = u.Byte(0) >= kHighestKind ? 0 : u.Byte(0) & 0x7F;
  if (SizeOfKind(kind) != kSeven) return Zero(u.to, 20);
  // In these readers the reads stand between the writes as in PES: the record may lie over the packed bytes.
  const float whole = u.Whole(4), share = u.Share(8);
  u.Put(0, whole);
  const uint8_t nine = u.Byte(9);
  const uint32_t rest = At<uint32_t>(u.from + 8);
  u.Put(8, nine), u.Put(9, uint8_t(rest >> 16 & 1)), u.Put(0x10, uint8_t(rest >> 17 & 127));
  At<uint32_t>(u.to + 0xC) = rest >> 24;
  u.Put(4, share);
}
void UnpackSix(PesState& s) {
  const Unpack u(s);
  const float whole = u.Whole(4), six = u.Share(6), seven = u.Share(7);
  u.Put(0x00, whole);
  const uint8_t eight = u.Byte(8);
  const uint32_t rest = At<uint32_t>(u.from + 8);
  u.Put(0x0C, eight), u.Put(0x04, six), u.Put(0x08, seven);
  u.Put(0x0E, u.Byte(13));
  u.Put(0x0D, u.Byte(12));
  u.Put(0x10, float(int(rest >> 8 & 0xFFFF))), u.Put(0x14, float(int(rest >> 24)) / kShare);
}
void UnpackLengths(PesState& s) {
  const Unpack u(s);
  const float share = u.Share(4);
  const uint32_t four = At<uint32_t>(u.from + 4);
  const uint16_t eight = At<uint16_t>(u.from + 8);
  u.Put(0x00, share);
  const uint8_t seven = u.Byte(7);
  const uint32_t rest = At<uint32_t>(u.from + 8);
  const auto length = [](uint32_t packed) { return float(int(int16_t(packed))) / kHundredths; };
  u.Put(0x04, length(four >> 8));
  u.Put(0x10, uint8_t(rest >> 24));
  u.Put(0x08, length(seven | uint32_t(eight) << 8));
  u.Put(0x11, u.Byte(12));
  u.Put(0x12, uint8_t(At<uint32_t>(u.from + 0xC) >> 8 & 0x7F));
  u.Put(0x0C, length(rest >> 8));
}
template <bool kWithLast>
void UnpackDegrees(PesState& s) {
  const Unpack u(s);
  const uint16_t packed = At<uint16_t>(u.from + 4);  // nine bits of a bearing, seven of a share
  if (kWithLast) u.Put(9, u.Byte(7));
  u.Put(0, float(packed & 511));
  u.Put(8, u.Byte(6));
  u.Put(4, float(packed >> 9) / kShare);
}
void EmptyNote(PesState& s) { Zero(s.gpr[RCX], 16); }
// (eleven notes, which; 11: all)
void EmptyNotes(PesState& s) {
  constexpr int kNotes = 11;
  const int which = int32_t(s.gpr[RDX]);
  for (int note = 0; note < kNotes; ++note)
    if (note == which || which == kNotes) Zero(s.gpr[RCX] + 16 * note, 16);
}

// --- places to the sixteenth of a metre

constexpr float kSixteenth_m = 0.0625f;
float Packed(uint64_t at, int which) { return float(int(At<int16_t>(at + 2 * which))) * kSixteenth_m; }
void UnpackPlace(PesState& s) {
  const uint64_t at = s.gpr[RCX], out = s.gpr[RDX];
  const float x = Packed(at, 0), y = Packed(at, 1);
  At<float>(out) = x;
  const float z = Packed(at, 2);
  At<float>(out + 4) = y, At<float>(out + 8) = z;
  s.gpr[RAX] = out;
}
void UnpackPlaceOnTheGround(PesState& s) {
  const uint64_t at = s.gpr[RCX], out = s.gpr[RDX];
  const float x = Packed(at, 0);
  At<uint32_t>(out + 4) = 0;
  const float z = Packed(at, 1);
  At<float>(out) = x, At<float>(out + 8) = z;
  s.gpr[RAX] = out;
}
void EmptyPlace(PesState& s) { Zero(s.gpr[RCX], 6); }

// --- events

void EmptyEvent(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr int kNoMan = 24, kNoNumber = 11;
  const uint64_t event = s.gpr[RCX];
  At<int32_t>(event) = 0;
  CallFromPesFrame(s, pes_fn_140A60520, event + 4);  // whose
  Zero(event + 0x50, 18);                            // three packed places
  Zero(event + 0x10, 8), Zero(event + 0x28, 7), Zero(event + 0x30, 32);
  At<int32_t>(event + 0x0C) = kNoMan;
  At<int32_t>(event + 0x18) = kNoNumber;
  At<int32_t>(event + 0x1C) = 8, At<int32_t>(event + 0x20) = 20, At<int32_t>(event + 0x24) = 10;  // OPEN
}
// Kinds 9 to 14 end the play.
void EndsThePlay(PesState& s) { AnswerYes(s, At<uint32_t>(s.gpr[RCX]) - 9u <= 5u); }

// --- the clock

constexpr uint32_t kMinute_s = 60;
constexpr uint64_t kWithSwitch_s = 0x142647C64, kWithout_s = 0x142647C68;
void HoursOf(PesState& s) { s.gpr[RAX] = uint32_t(int64_t(s.x_f32(0))) / kMinute_s / kMinute_s; }
// (seconds, room for hours, room for minutes)
void HoursAndMinutes(PesState& s) {
  const uint32_t minutes = uint32_t(int64_t(s.x_f32(0))) / kMinute_s;
  At<uint32_t>(s.gpr[R8]) = minutes;  // PES's scratch, then the hours: one room for both ends up with the hours' remainder
  At<uint32_t>(s.gpr[RDX]) = minutes / kMinute_s;
  At<uint32_t>(s.gpr[R8]) %= kMinute_s;
}
float KickOffTime(bool is_switched) { return At<float>(is_switched ? kWithSwitch_s : kWithout_s); }
void KickOffTimeOfDay(PesState& s) { AnswerFloat(s, KickOffTime(uint8_t(s.gpr[RCX]) != 0)); }
// Is it past that time of the day? (now, a time of the same day, the switch)
void IsPastKickOffTime(PesState& s) {
  const float now = s.x_f32(0);
  const int day = uint16_t(int64_t(s.x_f32(1) / 3600.0f));
  AnswerYes(s, now >= KickOffTime(uint8_t(s.gpr[R8]) != 0) + float(day) * 60.0f * 60.0f);
}
// How many match minutes a real one is worth (INF). (the clock's settings)
void ClockRate(PesState& s) {
  const StackRoom room(s, 0x48);
  const uint64_t clock = s.gpr[RCX];
  const float parts = At<float>(clock + 0x5C), whole = At<float>(clock + 0x58);
  const float ticks = parts * (60.0f / CallFromPesFrame<float>(s, pes_fn_141E532D0));
  AnswerFloat(s, 90.0f / (whole / ticks / At<float>(clock + 0x60)));
}
// Where the clock stops: 120 or 90 minutes in extra time (phases 8 to 10), else by 0x140A74DB0. (the match's AI)
void LastMinute(PesState& s) {
  constexpr uint64_t kPhase = 0x1168, kGoldenRules = 0x108DAC;
  const uint64_t ai = s.gpr[RCX], match = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainMatch);
  if (At<uint32_t>(match + kPhase) - 8u > 2u) {
    StackRoom(s, 0).JumpTo(pes_fn_140A74DB0, match, ai);
    return;
  }
  const StackRoom room(s, 0x28);
  const uint64_t rules = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E8A0, At<uint64_t>(ai + kTeamsEvents));
  s.gpr[RAX] = (At<uint8_t>(rules + kGoldenRules) & 4) != 0 ? 120 : 90;
}

// --- the ball's way, and modes of motion

constexpr uint32_t kTicks = 250;
constexpr uint64_t kWay = 0x88, kTickBytes = 40;
const Place& BallAt(uint64_t ball, uint32_t tick) { return At<Place>(ball + kWay + std::min(tick, kTicks - 1) * kTickBytes); }
void BallInTicks(PesState& s) { s.gpr[RAX] = s.gpr[RCX] + kWay + std::min(uint32_t(s.gpr[RDX]), kTicks - 1) * kTickBytes; }
// The first tick at which it is lower than this. (the ball, -, height second)
void FirstTickBelow(PesState& s) {
  uint32_t tick = 0;
  while (tick < kTicks && !(s.x_f32(1) > BallAt(s.gpr[RCX], tick).up)) ++tick;
  s.gpr[RAX] = std::min(tick, kTicks - 1);
}
// Where, when and how it meets the ground: three bounces at the most.
template <uint64_t kFrom>
void OfBounce(PesState& s) {
  s.gpr[RAX] = At<uint32_t>(s.gpr[RCX] + kFrom + 4 * std::min<uint64_t>(uint8_t(s.gpr[RDX]), 2));
}
template <uint64_t kFrom>
void PlaceOfBounce(PesState& s) {
  s.gpr[RAX] = s.gpr[RCX] + kFrom + sizeof(Place) * std::min<uint64_t>(uint8_t(s.gpr[RDX]), 2);
}
// (his motion, its mode now): how long it has been the same is counted.
void NoteMode(PesState& s) {
  constexpr uint64_t kNow = 0x5D0, kBefore = 0x5D4, kSame = 0x6B8;
  const uint64_t motion = s.gpr[RCX];
  const uint32_t before = At<uint32_t>(motion + kNow), now = uint32_t(s.gpr[RDX]);
  At<uint32_t>(motion + kBefore) = before;
  At<uint32_t>(motion + kNow) = now;
  At<int32_t>(motion + kSame) = before != now ? 0 : At<int32_t>(motion + kSame) + 1;
}

// --- a man's way

constexpr uint64_t kClips = 0x3FC, kClipCount = 0x3F4;
// One more place to run to, at 16 (INF, km/h). (his way, the place, two things 0x140A94DA0 takes) -> which it is
void AddPlace(PesState& s) {
  const StackRoom room(s, 0x38);
  constexpr uint64_t kPlaces = 288;
  constexpr float kSpeed = 16;
  const uint64_t way = s.gpr[RCX];
  const float third = s.x_f32(2);
  const uint8_t fourth = uint8_t(s.gpr[9]);
  Place place = At<Place>(s.gpr[RDX]);
  place.up = 0;
  CallFromPesFrame(s, pes_fn_140A94DA0, way + kPlaces, uint64_t(reinterpret_cast<uintptr_t>(&place)), third, fourth);
  const uint8_t count = At<uint8_t>(way + kClipCount), last = count - 1;
  if (last < count) {
    s.wr(way + kClips + 16 * last, std::bit_cast<uint32_t>(kSpeed), 4);  // through `s`: which place it is, is only known now
    s.wr(way + kClips + 16 * last + 8, 1, 1);
  }
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | last;
}
void PlaceNow(PesState& s) {
  const uint64_t way = s.gpr[RCX];
  s.gpr[RAX] = At<uint8_t>(way + 4) != 0 ? way + (At<uint8_t>(way + 3) + 2) * uint64_t{12} : way + 8;
}
void KindOfClipAt(PesState& s) {
  const uint64_t way = s.gpr[RCX];
  s.gpr[RAX] = At<uint8_t>(way + kClipCount) != 0 ? At<uint32_t>(way + kClips + 4 + 16 * uint64_t(uint8_t(s.gpr[RDX]))) : 1;
}
// (which of three, which of five)
template <uint64_t kTable>
void FromThreeByFive(PesState& s) {
  const int64_t row = int32_t(s.gpr[RCX]), column = int32_t(s.gpr[RDX]);
  AnswerFloat(s, row >= 3 || column >= 5 ? 0.0f : At<float>(kTable + (row * 5 + column) * 8));
}
// Is the referee's state (INF) another than the one wanted?
void IsInAnotherState(PesState& s) {
  const uint32_t wanted = At<uint32_t>(s.gpr[RCX] + 0x164), now = At<uint32_t>(s.gpr[RCX] + 0x14);
  s.gpr[RAX] = !(wanted <= 1 && now == wanted);
}
void IsNeitherOfTheTwo(PesState& s) {
  const StackRoom room(s, 0x28);
  const uint64_t of = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  AnswerYes(s, CallFromPesFrame<uint32_t>(s, pes_fn_140A6A020, of) != man && CallFromPesFrame<uint32_t>(s, pes_fn_140A6A200, of) != man);
}
void RecordOfPad(PesState& s) {
  constexpr uint32_t kPads = 24;
  const uint32_t pad = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = pad < kPads ? s.gpr[RCX] + pad * uint64_t{180} : 0;
}

}  // namespace

PES_REPLACE_ANSWERS(140A65850, TwoBytes, 8, {s.gpr[RDX], 2})
PES_REPLACE_ANSWERS(140A65900, UnpackSeven, 8, {s.gpr[RDX], 20})
PES_REPLACE_ANSWERS(140A65A00, UnpackSix, 8, {s.gpr[RDX], 24})
PES_REPLACE_ANSWERS(140A65A90, UnpackLengths, 8, {s.gpr[RDX], 19})
PES_REPLACE_ANSWERS(140A65B30, UnpackDegrees<false>, 8, {s.gpr[RDX], 9})
PES_REPLACE_ANSWERS(140A65B80, UnpackDegrees<true>, 8, {s.gpr[RDX], 10})
PES_REPLACE_ANSWERS(140A65C80, FirstOfKind, 4)
PES_REPLACE_ANSWERS(140A65DB0, SecondOfKind, 4)
PES_REPLACE(140A65E10, EmptyNote, {s.gpr[RCX], 16})
PES_REPLACE(140A676B0, EmptyNotes, {s.gpr[RCX], 176})
PES_REPLACE_ANSWERS(140A6CBD0, UnpackPlace, 8, {s.gpr[RDX], 12})
PES_REPLACE_ANSWERS(140A6CC20, UnpackPlaceOnTheGround, 8, {s.gpr[RDX], 12})
PES_REPLACE(140A6CC60, EmptyPlace, {s.gpr[RCX], 6})
PES_REPLACE(140A6CD70, EmptyEvent, {s.gpr[RCX], 0x62})
PES_REPLACE_ANSWERS(140A6CE00, EndsThePlay, 1)
PES_REPLACE_ANSWERS(140A6BD60, HoursOf, 4)
PES_REPLACE(140A6BD80, HoursAndMinutes, {s.gpr[RDX], 4}, {s.gpr[R8], 4})
PES_REPLACE_ANSWERS(140A6BED0, KickOffTimeOfDay, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A6BEF0, IsPastKickOffTime, 1)
PES_REPLACE_ANSWERS(140A6BCA0, ClockRate, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A74E60, LastMinute, 4)
PES_REPLACE_ANSWERS(140A6CF70, BallInTicks, 8)
PES_REPLACE_ANSWERS(140A6CF90, FirstTickBelow, 4)
PES_REPLACE_ANSWERS(140A6CEF0, OfBounce<0x40>, 4)
PES_REPLACE_ANSWERS(140A6CF10, OfBounce<0x74>, 4)
PES_REPLACE_ANSWERS(140A6CF30, PlaceOfBounce<0x1C>, 8)
PES_REPLACE_ANSWERS(140A6CF50, PlaceOfBounce<0x50>, 8)
PES_REPLACE(140A6CA10, NoteMode, {s.gpr[RCX] + 0x5D0, 8}, {s.gpr[RCX] + 0x6B8, 4})
PES_REPLACE_ANSWERS(140A75030, AddPlace, 1)
PES_REPLACE_ANSWERS(140A75720, PlaceNow, 8)
PES_REPLACE_ANSWERS(140A75B00, KindOfClipAt, 4)
PES_REPLACE_ANSWERS(140A756C0, FromThreeByFive<0x1434A2E10>, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A756F0, FromThreeByFive<0x1434A2E14>, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A6A3B0, IsInAnotherState, 4)
PES_REPLACE_ANSWERS(140A6B390, IsNeitherOfTheTwo, 1)
PES_REPLACE_ANSWERS(140A66FF0, RecordOfPad, 8)
