// Small records PES keeps and empties: the steps of a plan, a motion's clips, lists of places, rankings by man.
#include <cstdint>
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"

#define PES_FUNCTIONS(X)                                                                                                                       \
  X(140A6E150) X(140A6E540) X(141E532D0) X(141E532E0) X(14063CD80) X(1421395F0) X(1421395C0) X(140699610) X(142118E00) X(14069A430)            \
  X(1406B0ED0) X(140707EE0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::StackRoom;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr int kTeam = 11;
constexpr int kNobody = 255;
constexpr uint8_t kLastPlace = 10;
struct Place {
  float along, up, across;
};
void AnswerFloat(PesState& s, float value) { s.xmm[0][0] = 0, s.xmm[0][1] = 0, s.set_x_f32(0, value); }
void AnswerYes(PesState& s, bool yes) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(yes); }
void Zero(uint64_t at, uint64_t bytes) { std::memset(reinterpret_cast<void*>(at), 0, bytes); }

// --- the steps of a plan: kind, detail, and what goes with them

struct Step {
  int32_t kind;
  uint32_t unknown_04;
  int32_t what;
  float value;      // also read as a whole number
  uint8_t flags[3];
};
enum { kKindMove = 3, kKindNothing = 6 };
void ClearMove(Step& step) {
  step.kind = kKindMove;
  step.what = 0;
  step.value = 0;
  std::memset(step.flags, 0, sizeof step.flags);
}
// A move of a kind, with the value kept at a place.
void MoveOf(PesState& s, int what) {
  auto& step = At<Step>(s.gpr[RCX]);
  const float value = At<float>(s.gpr[RDX]);
  ClearMove(step);
  step.what = what, step.value = value;
}
void MoveFourOrFive(PesState& s) { MoveOf(s, uint8_t(s.gpr[R8]) != 0 ? 5 : 4); }
void MoveSix(PesState& s) { MoveOf(s, 6); }
void MoveThree(PesState& s) { MoveOf(s, 3); }
void MoveTwo(PesState& s) {
  auto& step = At<Step>(s.gpr[RCX]);
  ClearMove(step);
  step.what = 2;
}
// (the step, 12 bytes of what goes with it)
void MoveAsGiven(PesState& s) {
  At<int32_t>(s.gpr[RCX]) = kKindMove;
  At<Place>(s.gpr[RCX] + 8) = At<Place>(s.gpr[RDX]);
}
void NoStep(PesState& s) {
  Zero(s.gpr[RCX], 17);
  At<int32_t>(s.gpr[RCX]) = kKindNothing;
}
void EmptyEleven(PesState& s) { Zero(s.gpr[RCX], 11); }
void EmptyWithKind44(PesState& s) {
  Zero(s.gpr[RCX], 11);
  At<int32_t>(s.gpr[RCX]) = 44;
}
void EmptyWithMan(PesState& s) {
  Zero(s.gpr[RCX], 14);
  At<int32_t>(s.gpr[RCX]) = kNobody;
  At<int32_t>(s.gpr[RCX] + 4) = 4;
}
// (from, to): the second, fourth and third word, in that order.
void TakeThreeWords(PesState& s) {
  const uint64_t from = s.gpr[RCX], to = s.gpr[RDX];
  At<uint32_t>(to) = At<uint32_t>(from + 0x4);
  At<uint32_t>(to + 4) = At<uint32_t>(from + 0xC);
  At<uint32_t>(to + 8) = At<uint32_t>(from + 0x8);
  s.gpr[RAX] = to;
}

// --- the clips of a motion

constexpr uint64_t kClips = 0x3FC, kClipBytes = 16, kClipNow = 0x108, kClipCount = 0x3F4;
struct Clip {
  float speed;
  int32_t kind;
  uint8_t unknown_8;
};
Clip& ClipAt(uint64_t clips, int which) { return At<Clip>(clips + kClips + which * kClipBytes); }
bool HasClips(uint64_t clips) { return At<uint8_t>(clips + kClipCount) != 0; }
Clip& ClipNow(uint64_t clips) { return ClipAt(clips, At<uint8_t>(clips + kClipNow)); }
void KindOfClip(PesState& s) { s.gpr[RAX] = HasClips(s.gpr[RCX]) ? uint32_t(ClipNow(s.gpr[RCX]).kind) : 1; }
void SpeedOfClip(PesState& s) { AnswerFloat(s, HasClips(s.gpr[RCX]) ? ClipNow(s.gpr[RCX]).speed : 0.0f); }
void FlagOfClip(PesState& s) { AnswerYes(s, false), s.gpr[RAX] |= HasClips(s.gpr[RCX]) ? ClipNow(s.gpr[RCX]).unknown_8 : 1; }
// How fast a clip is meant to go, 0 to 4. (the clips, which)
void SpeedClassOfClipAt(PesState& s) {
  constexpr float kStands = 0.05f, kWalks = 8, kJogs = 13.5f, kRuns = 22;  // INF, km/h
  const uint64_t clips = s.gpr[RCX];
  if (!HasClips(clips)) {
    s.gpr[RAX] = 0;
    return;
  }
  const float speed = ClipAt(clips, uint8_t(s.gpr[RDX])).speed;
  s.gpr[RAX] = speed > kRuns ? 4 : speed > kJogs ? 3 : speed > kWalks ? 2 : speed > kStands ? 1 : 0;
}
// (the clips, the order he carries out)
void SetKindOfClip(PesState& s) {
  const StackRoom room(s, 0x28);
  const uint64_t clips = s.gpr[RCX], order = s.gpr[RDX];
  const int now = At<uint8_t>(clips + kClipNow);
  const int kind = CallFromPesFrame<bool>(s, pes_fn_140A6E150, order) ? 0 : CallFromPesFrame<bool>(s, pes_fn_140A6E540, order) ? 2 : 1;
  ClipAt(clips, now).kind = kind;
}
// (the clips, -, a speed)
void SetSpeedOfClip(PesState& s) {
  const uint64_t clips = s.gpr[RCX];
  if (At<uint8_t>(clips + kClipNow) >= At<uint8_t>(clips + kClipCount)) return;
  ClipNow(clips).speed = s.x_f32(1);
  ClipNow(clips).unknown_8 = 0;
}

// --- a list of places; the first lies at +8, the count is a byte at +4

constexpr uint64_t kPathCount = 0x04;
uint64_t PlaceOnPath(uint64_t path, int which) { return path + (which + 1) * 12; }
// (the path, which; 255: the last one)
void PathPlace(PesState& s) {
  const uint64_t path = s.gpr[RCX];
  const uint8_t which = uint8_t(s.gpr[RDX]);
  s.gpr[RAX] = PlaceOnPath(path, which != kNobody ? which + 1 : At<uint8_t>(path + kPathCount));
}
void PathEnd(PesState& s) {
  const uint64_t path = s.gpr[RCX];
  const int count = At<uint8_t>(path + kPathCount);
  s.gpr[RAX] = count == 0 ? path + 8 : PlaceOnPath(path, count);
}
void PathStartsAt(PesState& s) {
  const uint64_t from = s.gpr[RDX], to = s.gpr[RCX] + 8;
  if (from != to)  // number by number, as PES: the places may overlap
    for (int k = 0; k < 3; ++k) At<uint32_t>(to + 4 * k) = At<uint32_t>(from + 4 * k);
  At<uint32_t>(to + 4) = 0;
}
void ForgetPath(PesState& s) {
  const uint64_t path = s.gpr[RCX];
  At<int32_t>(path) = 0;
  At<uint8_t>(path + kPathCount) = 0;
  Zero(path + 0x08, 16), Zero(path + kClipNow, 21), Zero(path + 0x3F0, 8), Zero(path + 0x538, 4);
  At<Place>(path + 0x548) = {0.0f, -1.0f, 0.0f};
}

// --- rankings of the men, and lists by number

constexpr uint64_t kRankCounts = 0xB0, kRankPlaces = 0xB2, kRankSide = 88, kRankPlayers = 22;
// Who stands in which place: turned round, man by man. 10 for a man in neither list.
void PlacesFromRanking(PesState& s) {
  const uint64_t ranking = s.gpr[RCX];
  std::memset(reinterpret_cast<void*>(ranking + kRankPlaces), kLastPlace, kRankPlayers);
  for (int side = 0; side < 2; ++side)
    for (int place = 0; place < At<uint8_t>(ranking + kRankCounts + side); ++place)
      At<uint8_t>(ranking + kRankPlaces + At<int32_t>(ranking + side * kRankSide + place * 8)) = uint8_t(place);
}
// The record the scene keeps of who is near, emptied: two such rankings' worth of men, and six for nobody.
void ForgetWhoIsNear(PesState& s) {
  constexpr uint64_t kRanking = 0x18;
  const uint64_t near = s.gpr[RCX];
  Zero(near, 0x18);
  At<int32_t>(near + 4) = At<int32_t>(near + 8) = 6;
  for (int man = 0; man < int(kRankPlayers); ++man) At<uint64_t>(near + kRanking + 8 * man) = kNobody;
  Zero(near + kRanking + kRankCounts, 2);
  std::memset(reinterpret_cast<void*>(near + kRanking + kRankPlaces), kLastPlace, kRankPlayers);
  Zero(near + 0xE0, 24);
}
// Each man's record among eleven; the first for a wrong number.
template <uint64_t kFrom, uint64_t kBytes>
void RecordOfNumber(PesState& s) {
  const uint32_t number = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = s.gpr[RCX] + kFrom + (number < uint32_t(kTeam) ? number * kBytes : 0);
}
// Signed: a number below 0 is taken as it comes.
void SmallRecordOfNumber(PesState& s) {
  const int64_t number = int32_t(s.gpr[RDX]);
  s.gpr[RAX] = s.gpr[RCX] + (number < kTeam ? number * 28 : 0);
}
void StateOfNumber(PesState& s) {
  const uint32_t number = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = number < uint32_t(kTeam) ? At<uint32_t>(s.gpr[RCX] + 0x3C + 4 * number) : 1;
}
void ForgetElevenRecords(PesState& s) { Zero(s.gpr[RCX], kTeam * 28); }
void ForgetFourParts(PesState& s) {
  At<int32_t>(s.gpr[RCX]) = 0;
  Zero(s.gpr[RCX] + 0x5C8, 32);
}
void ForgetTheScene(PesState& s) {
  const StackRoom room(s, 0x28);
  const uint64_t scene = s.gpr[RCX];
  CallFromPesFrame(s, pes_fn_1421395F0, scene + 0x2B0);
  CallFromPesFrame(s, pes_fn_1421395C0, scene + 0x898);
  CallFromPesFrame(s, pes_fn_140699610, scene + 0x9CC);
  CallFromPesFrame(s, pes_fn_142118E00, scene + 0xB6C);
  CallFromPesFrame(s, pes_fn_14069A430, scene + 0x2124);
  At<uint16_t>(scene + 0x31C0) = 0;
}
// An empty list of eleven pairs.
void EmptyPairs(PesState& s) {
  const StackRoom room(s, 0x38);
  const uint64_t list = s.gpr[RCX];
  At<int32_t>(list) = 0;
  for (int i = 0; i < kTeam; ++i) CallFromPesFrame(s, pes_fn_14063CD80, list + 4 + 8 * i);
  for (int i = 0; i < kTeam; ++i) {
    uint64_t pair = 0;
    const uint64_t at = CallFromPesFrame<uint64_t>(s, pes_fn_14063CD80, uint64_t(reinterpret_cast<uintptr_t>(&pair)));
    At<uint64_t>(list + 4 + 8 * i) = At<uint64_t>(at);
  }
  s.gpr[RAX] = list;
}
// Who marks whom in the side's plan, emptied: 255 for no man, -1 for no distance.
void ForgetMarkingPlan(PesState& s) {
  const uint64_t plan = s.gpr[RCX];
  for (int man = 0; man < kTeam; ++man) {
    for (const uint64_t at : {0x000, 0x02C, 0x058, 0x084, 0x0B0, 0x0DC, 0x114}) At<int32_t>(plan + at + 4 * man) = kNobody;
    At<uint8_t>(plan + 0x108 + man) = At<uint8_t>(plan + 0x140 + man) = 0;
    At<int32_t>(plan + 0x1D34 + 4 * man) = 0;
    for (int other = 0; other < kTeam; ++other) At<float>(plan + 0x1B50 + 4 * (man * kTeam + other)) = -1.0f;
  }
  std::memset(reinterpret_cast<void*>(plan + 0x14B), kNobody, kTeam * kTeam * kTeam);
  Zero(plan + 0x680, kTeam * kTeam * kTeam * 4);
}

// --- the rest

// An order of a man, emptied. OPEN what most of it holds.
void ForgetOrder(PesState& s) {
  const uint64_t o = s.gpr[RCX];
  constexpr uint64_t kZero[][2] = {{0x00, 4}, {0x0C, 8},  {0x14, 8},  {0x20, 3},  {0x24, 4},  {0x34, 1},   {0x38, 12},  {0x44, 4},  {0x48, 50}, {0x7C, 12}, {0x8C, 12}, {0xA4, 17},
                                   {0xC8, 12}, {0xE0, 2}, {0xE4, 4}, {0xF0, 3}, {0xF4, 4}, {0xFC, 8}, {0x108, 12}, {0x11C, 8}, {0x12C, 11}, {0x138, 18}, {0x14C, 4}};
  for (const auto& [at, bytes] : kZero) Zero(o + at, bytes);
  At<uint64_t>(o + 0x04) = 1;
  At<uint32_t>(o + 0x1C) = 0x101;
  At<uint32_t>(o + 0x28) = kNobody, At<uint32_t>(o + 0x2C) = 5, At<uint32_t>(o + 0x30) = 94;
  At<uint64_t>(o + 0x98) = At<uint64_t>(o + 0xE8) = At<uint64_t>(o + 0x124) = kNobody;
  At<uint16_t>(o + 0xA0) = 1;
  At<uint32_t>(o + 0xD8) = At<uint32_t>(o + 0xDC) = 151;
  At<uint64_t>(o + 0x114) = 19;
  s.gpr[RAX] = o;
}
// What goes with an order of this kind, as it starts out. (32 bytes, the kind)
void StartDetailOfKind(PesState& s) {
  const uint64_t detail = s.gpr[RCX];
  const int kind = int32_t(s.gpr[RDX]);
  constexpr uint32_t kFlags = 0x10100;
  Zero(detail, 32);
  if (kind == 1 || (kind >= 29 && kind <= 31)) At<uint32_t>(detail + 0x10) = kFlags;
  if (kind >= 29 && kind <= 31) At<uint64_t>(detail + 0x14) = kFlags + 1;
  if (kind == 34) At<uint16_t>(detail + 4) = 0x100, At<uint8_t>(detail + 6) = 1;
}
// The n-th number a motion file gives, in degrees, for the mirrored motion the other way. (the files, motion, mirrored, n)
void DegreesOfMotion(PesState& s) {
  constexpr uint64_t kMotions = 4389, kMotionBytes = 912, kCount = 0x06, kList = 0xC8, kNone = 0x1436F23E8;
  const uint64_t files = s.gpr[RCX];
  const uint32_t motion = uint32_t(s.gpr[RDX]), nth = uint32_t(s.gpr[R9]);
  const uint64_t file = motion < kMotions ? At<uint64_t>(files) + motion * kMotionBytes : At<uint64_t>(files + 8);
  uint64_t at = nth < At<uint8_t>(file + kCount) ? At<uint64_t>(file + kList + nth * uint64_t{8}) : 0;
  if (at == 0) at = kNone;
  const int degrees = int((At<uint32_t>(at) >> 13) & 0x7FF) - 878;
  AnswerFloat(s, float(degrees) * (uint8_t(s.gpr[R8]) != 0 ? -1.0f : 1.0f));
}
// Asks whether and when a motion fits (0x140707EE0, pes-re-move-gate.md). (the files, how well, whether, motion class, a place, mirrored, two more, what it is for)
void HowWellAMotionFits(PesState& s) {
  struct Question {
    uint64_t one, two, files, answer, more;
    Place at;
    int32_t motion_class;
    uint32_t unknown_38, unknown_3c;
    uint8_t is_mirrored;
  };
  static_assert(offsetof(Question, motion_class) == 0x34 && offsetof(Question, is_mirrored) == 0x40);
  constexpr int kClasses = 5;
  const uint64_t files = s.gpr[RCX], how_well = s.gpr[RDX], whether = s.gpr[R8], in = s.gpr[RSP];
  const int given = int32_t(s.gpr[R9]);
  Question q{};
  q.at = At<Place>(At<uint64_t>(in + 0x28));
  q.is_mirrored = At<uint8_t>(in + 0x30), q.unknown_38 = At<uint32_t>(in + 0x38), q.unknown_3c = At<uint32_t>(in + 0x40);
  const uint64_t purpose = At<uint64_t>(in + 0x48);
  const StackRoom room(s, 0x88);
  q.answer = CallFromPesFrame<uint64_t>(s, pes_fn_1406B0ED0, files);
  q.files = files, q.one = files ? files + 0xAB8 : 0, q.two = files ? files + 0xAC0 : 0, q.more = files + 0x3530;
  q.motion_class = given == 0 || given >= kClasses ? 1 : given;
  struct {
    float how_well = 0;
    uint8_t whether = 0;
  } fits;
  CallFromPesFrame(s, pes_fn_140707EE0, files + 0x34F0, uint64_t(reinterpret_cast<uintptr_t>(&q)), uint64_t(reinterpret_cast<uintptr_t>(&fits)), purpose);
  At<float>(how_well) = fits.how_well;
  At<uint8_t>(whether) = fits.whether;
}
// The middle of a cell of the pitch's grid. (the grid: half the sizes, then a cell's; room; column; row)
void MiddleOfCell(PesState& s) {
  struct Grid {
    float half_along, half_across, cell_along, cell_across;
  };
  const uint64_t grid = s.gpr[RCX], out = s.gpr[RDX];
  const float column = float(int32_t(s.gpr[R8])), row = float(int32_t(s.gpr[R9]));
  // PES's order of reads and writes (the grid may lie where the place goes), and it adds the turned-round half: a NaN's sign.
  const float back = -At<float>(grid + offsetof(Grid, half_along));
  At<float>(out) = back;
  At<uint32_t>(out + 4) = 0;
  const float aside = -At<float>(grid + offsetof(Grid, half_across));
  At<float>(out + 8) = aside;
  const float along = At<float>(grid + offsetof(Grid, cell_along));
  At<float>(out) = column * along + along * 0.5f + back;
  const float across = At<float>(grid + offsetof(Grid, cell_across));
  At<float>(out + 8) = row * across + across * 0.5f + aside;
}
// (a board of rows of 33, the row, the column) -> the cell
void CellOfBoard(PesState& s) {
  constexpr int kRow = 33;
  const int column = uint8_t(s.gpr[R8]);
  s.gpr[RAX] = s.gpr[RCX] + int64_t(int32_t(s.gpr[RDX])) * kRow + (column < kRow ? column : kRow - 1);
}
constexpr float kPesTicks_perS = 48;  // PES's own clock, whatever the rate the match runs at
void CountDown(PesState& s) {
  const StackRoom room(s, 0x28);
  const uint64_t clock = s.gpr[RCX];
  const float fps = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  At<float>(clock) -= kPesTicks_perS / fps;
}
// (the clock, match ticks)
void SetClock(PesState& s) {
  const StackRoom room(s, 0x38);
  const uint64_t clock = s.gpr[RCX];
  const float ticks = float(int32_t(s.gpr[RDX])) * kPesTicks_perS;
  At<float>(clock) = ticks / float(CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0));
}
void HasFlag(PesState& s) {
  const int which = int32_t(s.gpr[RDX]);
  constexpr int kFlagCount = 5;
  s.gpr[RAX] = which >= kFlagCount ? 0 : At<int32_t>(s.gpr[RCX] + 4) >> (which & 31) & 1;
}
void CountOfSide(PesState& s) {
  const int64_t side = int32_t(s.gpr[RDX]);
  AnswerYes(s, false), s.gpr[RAX] |= side < 2 ? At<uint8_t>(s.gpr[RCX] + kRankCounts + side) : 0;
}

}  // namespace

PES_REPLACE(142119E00, MoveAsGiven, {s.gpr[RCX], 20})
PES_REPLACE(142119E20, MoveFourOrFive, {s.gpr[RCX], 19})
PES_REPLACE(142119E60, MoveSix, {s.gpr[RCX], 19})
PES_REPLACE(142119E90, MoveTwo, {s.gpr[RCX], 19})
PES_REPLACE(142119EB0, MoveThree, {s.gpr[RCX], 19})
PES_REPLACE(142119DD0, NoStep, {s.gpr[RCX], 17})
PES_REPLACE(142119D80, EmptyEleven, {s.gpr[RCX], 11})
PES_REPLACE(142119D90, EmptyWithKind44, {s.gpr[RCX], 11})
PES_REPLACE(142119DB0, EmptyWithMan, {s.gpr[RCX], 14})
PES_REPLACE_ANSWERS(142119D40, TakeThreeWords, 8, {s.gpr[RDX], 12})
PES_REPLACE_ANSWERS(140A75B20, KindOfClip, 4)
PES_REPLACE_ANSWERS(140A75B50, SpeedOfClip, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A762E0, FlagOfClip, 1)
PES_REPLACE_ANSWERS(140A75B80, SpeedClassOfClipAt, 4)
PES_REPLACE(140A76300, SetKindOfClip, {uint64_t(reinterpret_cast<uintptr_t>(&ClipNow(s.gpr[RCX]).kind)), 4})
PES_REPLACE(140A76370, SetSpeedOfClip, {uint64_t(reinterpret_cast<uintptr_t>(&ClipNow(s.gpr[RCX]))), 9})
PES_REPLACE_ANSWERS(140A76210, PathPlace, 8)
PES_REPLACE_ANSWERS(140A76240, PathEnd, 8)
PES_REPLACE(140A76410, PathStartsAt, {s.gpr[RCX], 20})
PES_REPLACE(140A76270, ForgetPath, {s.gpr[RCX], 0x554})
PES_REPLACE(140A79B20, PlacesFromRanking, {s.gpr[RCX], 0xC8})
PES_REPLACE(142118D70, ForgetWhoIsNear, {s.gpr[RCX], 0xF8})
PES_REPLACE_ANSWERS(142118C90, (RecordOfNumber<0x68, 248>), 8)
PES_REPLACE_ANSWERS(142118D40, (RecordOfNumber<0xB10, 248>), 8)
PES_REPLACE_ANSWERS(142139630, SmallRecordOfNumber, 8)
PES_REPLACE_ANSWERS(142118D20, StateOfNumber, 4)
PES_REPLACE(1421395C0, ForgetElevenRecords, {s.gpr[RCX], 308})
PES_REPLACE(1421395F0, ForgetFourParts, {s.gpr[RCX], 0x5E8})
PES_REPLACE(142119330, ForgetTheScene, {s.gpr[RCX], 0x31C2})
PES_REPLACE_ANSWERS(1421085B0, EmptyPairs, 8, {s.gpr[RCX], 92})
PES_REPLACE(140529C20, ForgetMarkingPlan, {s.gpr[RCX], 0x1D60})
PES_REPLACE_ANSWERS(140581B70, ForgetOrder, 8, {s.gpr[RCX], 0x150})
PES_REPLACE(140A85AA0, StartDetailOfKind, {s.gpr[RCX], 32})
PES_REPLACE_ANSWERS(1406B1C70, DegreesOfMotion, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(1406B9270, HowWellAMotionFits, 1, {s.gpr[RDX], 4}, {s.gpr[R8], 1}, {s.gpr[RSP] + 0x28, 8, true})
PES_REPLACE(140A777A0, MiddleOfCell, {s.gpr[RDX], 12})
PES_REPLACE_ANSWERS(140A7B2C0, CellOfBoard, 8)
PES_REPLACE(142104C60, CountDown, {s.gpr[RCX], 4})
PES_REPLACE(14210D200, SetClock, {s.gpr[RCX], 4})
PES_REPLACE_ANSWERS(142117350, HasFlag, 1)
PES_REPLACE_ANSWERS(142124F90, CountOfSide, 1)
