// Defence's small functions no match reaches: one-field setters, the order of two candidates and the nine-fold setters.
#include "made_up.hpp"

using pes::made_up::Case;
using pes::At;

namespace {

constexpr uint64_t kSelfBytes = 0x100;
constexpr uint64_t kGridBytes = 0x8000;
constexpr int kOfATeam = 11;

// A settings object whose every byte is a number a man of a team can have.
uint64_t Numbered(Case& c) {
  const uint64_t object = c.Room(kGridBytes);
  for (uint64_t b = 0; b < kGridBytes; ++b) At<uint8_t>(object + b) = uint8_t(c.Int(1, kOfATeam));
  return object;
}
uint64_t Word(Case& c, int32_t value) {
  const uint64_t at = c.Room(8);
  c.Poke(at, value);
  return at;
}
// Two candidates that often agree in a field, so that the later ones decide too.
uint64_t Candidate(Case& c) {
  const uint64_t entry = c.Room(0x40, 0);
  for (int b = 0; b < 0x40; ++b) At<uint8_t>(entry + b) = uint8_t(c.Int(0, 2));
  return entry;
}

}  // namespace

MADE_UP(14050F570) { c.Call(c.Room(kSelfBytes)); }
MADE_UP(140510950) { c.Call(c.Room(kSelfBytes)); }
MADE_UP(140510960) { c.Call(c.Room(kSelfBytes)); }
MADE_UP(1405109A0) { c.Call(c.Room(kSelfBytes)); }
MADE_UP(140520390) { c.Call(Candidate(c), Candidate(c)); }
MADE_UP(1405FCDA0) { c.Call(Numbered(c), Word(c, int32_t(c.Int(0, kOfATeam - 1))), c.Int(0, 100), c.Int(0, 100)); }
MADE_UP(1405FD640) { c.Call(Numbered(c), Word(c, int32_t(c.Int(0, kOfATeam - 1))), Word(c, int32_t(c.Int(0, kOfATeam - 1))), c.Int(0, 100)); }
MADE_UP(1405FD950) { c.Call(Numbered(c), Word(c, int32_t(c.Int(0, kOfATeam - 1)))); }
MADE_UP(1405FDA20) { c.Call(Numbered(c), Word(c, int32_t(c.Int(0, kOfATeam - 1))), c.Int(0, 100)); }

// ---- Pure memory: made up between two frames ----
namespace {

constexpr int kMen = 22;

// A list of four-byte numbers with its count in front and a byte for each number that says where it was put (-1: nowhere).
uint64_t NumberList(Case& c) {
  const uint64_t list = c.Room(0x40, 0xFF);
  const int held = int(c.Int(0, 6));
  c.Poke(list, int32_t(held));
  for (int number = 1; number <= 8; ++number)
    if (c.Chance(0.4)) c.Poke(list + 0x2C + number, int8_t(c.Int(0, held)));
  return list;
}
// Entries (man, value) in falling or rising order, ties among them.
uint64_t Ranked(Case& c, int count, bool rising) {
  const uint64_t entries = c.Room(8 * 64, 0);
  float value = float(c.Int(0, 3));
  for (int i = 0; i < count; ++i) {
    c.Poke(entries + 8 * i, uint32_t(c.Int(0, kMen - 1)));
    c.Poke(entries + 8 * i + 4, value);
    value += float(c.Int(0, 2)) * (rising ? 1.0f : -1.0f);
  }
  return entries;
}
// A made-up body of a man, as far as its place goes.
uint64_t Placed(Case& c) {
  const uint64_t body = c.Room(0x600, 0);
  c.Poke(body + 0x55C, c.Float(-55, 55));
  c.Poke(body + 0x564, c.Float(-34, 34));
  return body;
}

}  // namespace

MADE_UP(1405FE590) { c.Call(NumberList(c)); }
MADE_UP(1405FE5E0) {  // the second argument is where 0x1408C5030 reads which of three it is asked about
  const uint64_t which = c.Room(8, 0);
  c.Poke(which, uint32_t(c.Int(0, 3)));
  c.Call(NumberList(c), which);
}
MADE_UP(1405ED220) {
  const uint64_t context = c.Room(0x120, 0), record = c.Room(0x7C00, 0), analysis = c.Room(0x80, 0), team = c.Room(0x260, 0);
  c.Poke(context + 0x10, team);
  c.Poke(context + 0x20, analysis);
  c.Poke(context + 0x110, uint32_t(c.Int(0, 2)));
  c.Poke(team + 0x254, int8_t(c.One<int>({-1, 1})));
  c.Poke(analysis + 0x38, c.Float(-55, 55));
  c.Poke(analysis + 20 + 0x38, c.Float(-55, 55));
  c.Poke(record + 0x7B50, c.Float(-60, 60));
  c.Call(context, record);
}
MADE_UP(1405CBFA0) {
  const uint64_t way = c.Room(16, 0);
  c.Poke(way, c.Float(0, 360));
  const uint64_t body = c.Chance(0.05) ? 0 : Placed(c);
  // The other man is the match's own where there is one: the callee asks him where he is going.
  c.Call(c.Room(16), way, body, uint64_t(0), c.Room(16));
}
MADE_UP(140A78640) {
  const int a = int(c.Int(0, 12)), b = int(c.Int(0, 12));
  const uint64_t first = Ranked(c, a, false), second = Ranked(c, b, false), out = c.Room(8 * 64);
  c.Call(first, first + 8 * a, second, second + 8 * b, out, c.Int(0, 100), c.Int(0, 1));
}
MADE_UP(140A78700) {
  const int a = int(c.Int(0, 12)), b = int(c.Int(0, 12));
  const uint64_t first = Ranked(c, a, false), second = Ranked(c, b, false), out = c.Room(8 * 64);
  const uint64_t list = c.Room(0x20, 0), appender = c.Room(0x28, 0), entries = c.Room(8 * 64);
  c.Poke(list + 8, entries);
  c.Poke(list + 16, entries + 8 * c.Int(0, 30));
  c.Poke(appender + 0x20, list);
  c.Call(out, first, first + 8 * a, second, second + 8 * b, appender, uint64_t(0), c.Int(0, 1));
}

// ---- Where the match has the objects: hooked on the caller, with its arguments ----

// A lone man's post play: (context, man).
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(14061F8B0, 14061F940) { c.Call(c.Arg(1), c.Chance(0.5) ? c.Arg(2) : uint64_t(c.Int(0, 21))); }
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(14061FA40, 14061F940) { c.Call(c.Arg(2), c.Arg(3), c.Arg(4)); }  // the caller hands its own second to fourth on
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(140620CA0, 14061F940) { c.Call(c.Arg(1), c.Arg(2), c.Arg(3)); }
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(1406210E0, 14061F940) { c.Call(c.Arg(1), c.Arg(2), c.Arg(3)); }

// How far a marker follows at a free kick and at a throw-in: the restart of the match is set first.
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(1406213B0, 1406216A0) {
  const uint64_t match = At<uint64_t>(c.Main() + 0x270), rate = c.Room(8);
  if (c.Chance(0.9)) c.Poke(match + 0x1554, int32_t(5));
  c.Poke(rate, c.Float(0, 100));
  c.Call(c.Arg(2), At<uint32_t>(c.Arg(4)), At<uint32_t>(c.Arg(5)), rate);
}
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(140621550, 1406216A0) {
  const uint64_t match = At<uint64_t>(c.Main() + 0x270), rate = c.Room(8);
  if (c.Chance(0.9)) c.Poke(match + 0x1554, int32_t(2));
  if (c.Chance(0.7)) {
    c.Poke(match + 0x155C, c.Float(-55, 55));
    c.Poke(match + 0x1564, c.Float(-34, 34));
  }
  c.Poke(rate, c.Float(0, 100));
  c.Call(c.Arg(2), c.Arg(5), rate);
}
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(14062ADE0, 14062ACF0) { c.Call(c.Arg(1), c.Int(0, 1)); }

// The back line's steps. What they are asked lies on the caller's stack, so it is made up: empty, or small numbers.
namespace {
uint64_t LineAsked(Case& c) {
  const uint64_t asked = c.Room(0x100, 0);
  for (int at = 0; at < 0x60; at += 4)
    if (c.Chance(0.5)) c.Poke(asked + at, c.Float(-40, 40));
  // The whole numbers among them, used as places in tables: the man (+0), the line (+0x10) and each line's man (+0x14, +0x18).
  c.Poke(asked, int32_t(c.Int(0, 10)));
  c.Poke(asked + 0x10, int32_t(c.Int(0, 1)));
  for (int line = 0; line < 2; ++line) c.Poke(asked + 0x14 + 4 * line, int32_t(c.Int(0, 11)));
  return asked;
}
}  // namespace
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(14062D150, 1406315B0) { c.Call(c.Arg(2), LineAsked(c), c.Int(0, 1)); }  // the caller's two lines
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(14062F8C0, 1406315B0) { c.Call(c.Arg(2), LineAsked(c), c.Int(0, 1)); }
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(140631B60, 1406315B0) { c.Call(c.Arg(2), LineAsked(c), c.Arg(1)); }
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(14062EDC0, 1406315B0) { c.Call(c.Arg(2), LineAsked(c)); }
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(14062FF60, 1406315B0) { c.Call(c.Arg(2), LineAsked(c), c.Int(0, 5)); }
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(140630780, 1406315B0) {
  const uint64_t list = c.Room(0x100, 0);
  c.Call(c.Arg(2), LineAsked(c), c.Int(0, 10), c.Int(0, 21), list);
}

// Partners of a run: (context, record, man ...) as 0x140634470 has them.
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(140632780, 140634470) { c.Call(c.Arg(2), c.Arg(3), At<uint32_t>(c.Arg(1) + 4), At<uint32_t>(c.Arg(1)), c.Int(0, 6)); }
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(140632850, 140634470) { c.Call(c.Arg(2), c.Arg(3), c.Int(0, 21)); }
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(140633350, 140634470) { c.Call(c.Arg(2), c.Arg(3), c.Int(0, 21), c.Int(0, 3)); }

// The bench: a keeper brought on, and the side thrown forward.
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(140523A10, 140521090) { c.Call(c.Arg(1)); }

// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(140687FB0, 140682770) { c.Call(c.Arg(1), c.Arg(2), c.Room(0x100, 0)); }
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(1409266E0, 140926B00) { c.Call(c.Arg(1), c.Arg(2), c.Arg(4)); }
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(140A4F520, 140600E40) {
  const uint64_t table = c.Room(0x400, 0);
  for (int at = 0; at < 0x400; at += 4)
    if (c.Chance(0.5)) c.Poke(table + at, int32_t(c.Int(0, 60)));
  c.Call(c.Arg(2), table, c.Arg(4), c.Int(0, 60), c.Int(0, 1));
}
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(140A6B1F0, 140927D50) { c.Call(At<uint64_t>(c.Main() + 0x400), c.Int(0, 21)); }
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(1405BBD70, 1405BC1F0) { c.Call(c.Arg(3)); }
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(1421112C0, 1421111B0) { c.Call(c.Arg(1), c.Arg(2)); }
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(142113390, 142112A50) {
  c.Call(c.Arg(1), c.Arg(2), c.Arg(3), c.Arg(4), c.Room(0x40, 0), c.Room(0x40, 0), c.Room(0x40, 0), c.Arg(5));  // three of them locals
}
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(14211F090, 142121920) {
  const uint64_t from = c.Room(16, 0);
  c.Poke(from, c.Float(-55, 55));
  c.Poke(from + 8, c.Float(-34, 34));
  c.Call(c.Room(16), c.Arg(3), c.Int(0, 21), from, c.Int(0, 1));
}
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(14211FE20, 142121920) {
  const uint64_t to = c.Room(16, 0);
  c.Poke(to, c.Float(-55, 55));
  c.Poke(to + 8, c.Float(-34, 34));
  c.Call(c.Arg(1), c.Arg(3), At<uint64_t>(c.Arg(3) + 0x20) + 64, to, c.Int(0, 21));
}
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(142120E60, 142121920) {
  const uint64_t to = c.Room(16, 0);
  c.Poke(to, c.Float(-55, 55));
  c.Poke(to + 8, c.Float(-34, 34));
  c.Call(c.Arg(1), c.Arg(3), At<uint64_t>(c.Arg(3) + 0x20) + 64, to, c.Int(0, 21));
}
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(142127FF0, 14212A700) { c.Call(c.Arg(3)); }
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(1421373A0, 142135C50) { c.CallAsGiven(); }

// No object is named by these: a chaser of one side, and a dial object.
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(14050F580, 14062ACF0) {
  const uint64_t holder = c.Room(16, 0);  // PES hands it an object (0x14050FF50's +0x3B8) whose first pointer leads to the teams' object
  c.Poke(holder, c.Arg(1));
  c.Call(holder, c.Int(0, 1), c.Int(0, 1));
}

MADE_UP(1406996C0) {
  const uint64_t view = c.Room(0x1A0);
  c.Poke(view + 0x16C, uint32_t(c.One<uint32_t>({0u, 1u, 0x800u, 0x1000u, 0x1800u, 0xFFFFE7FFu})));
  c.Poke(view + 0x170, c.One<float>({-1.0f, -0.0f, 0.0f, 2.0f}));
  c.Call(view);
}
MADE_UP(14063EA10) {
  const uint64_t list = c.Room(8 + 8 * 32, 0);
  const int held = int(c.Int(0, 16));
  c.Poke(list + 4, uint32_t(held));
  for (int i = 0; i < held; ++i) {
    c.Poke(list + 8 + 8 * i, uint32_t(c.Int(0, 40)));
    c.Poke(list + 8 + 8 * i + 4, uint32_t(c.Int(0, 3)));
  }
  c.Call(list);
}
// A rotation with nothing to move on one side, and one through a room too small for either: PES then moves in place.
MADE_UP(140A78BB0) {
  const int front = int(c.Int(0, 12)), back = int(c.Int(0, 12));
  const uint64_t entries = Ranked(c, front + back, false);
  const uint64_t room = c.Room(0x40, 0), held = c.Room(0x20, 0), memory = c.Room(8 * 32);
  c.Poke(room + 0x20, held);
  c.Poke(held, memory);
  c.Poke(held + 8, memory);
  c.Poke(held + 16, memory + 8 * c.Int(0, 32));
  c.Call(entries, entries + 8 * front, entries + 8 * (front + back), int64_t(front), int64_t(back), room);
}
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
MADE_UP_AT(140923E90, 14092D580) { c.Call(uint64_t(0), c.Int(0, 21), c.Room(0x600, 0)); }  // the counts are at +0x560
// GUESS: the arguments are read off the caller's call site or assumed; made-up memory stands in for what lies on its stack.
// The keeper's hands get what 0x1421139A0 reads at +0x38 of the man it thinks for (142112A50's second argument).
MADE_UP_AT(140586A10, 142112A50) { c.Call(At<uint64_t>(c.Arg(2) + 0x38), At<uint32_t>(c.Arg(2) + 4), c.Int(0, 120), uint64_t(0), c.Room(8, 0)); }

// ---- The stable sort's two merges: records of 24 bytes ordered by the float at +4 (PES's comparison 0x14063CD60) ----
namespace {

constexpr uint64_t kRecord = 24;

// `count` records, their floats mostly rising so that the runs are sorted as PES's are, with ties.
uint64_t Records(Case& c, int count) {
  const uint64_t records = c.Room(kRecord * 40);
  float value = float(c.Int(0, 3));
  for (int i = 0; i < count; ++i) {
    c.Poke(records + kRecord * i + 4, c.Chance(0.9) ? value : float(c.Int(0, 12)));
    value += float(c.Int(0, 2));
  }
  return records;
}

}  // namespace

MADE_UP(14063B300) {
  const int a = int(c.Int(0, 12)), b = int(c.Int(0, 12));
  const uint64_t first = Records(c, a), second = Records(c, b), comparison = c.Room(8);
  c.Poke(comparison, uint64_t{0x14063CD60});
  c.Call(first, first + kRecord * a, second, second + kRecord * b, c.Room(kRecord * 40), comparison, c.Int(0, 1));
}
MADE_UP(14063B920) {
  const int left = int(c.Int(0, 12)), right = int(c.Int(0, 12));
  const uint64_t records = Records(c, left + right), capacity = uint64_t(c.Int(1, 16));
  const uint64_t buffer = c.Room(0x40, 0), held = c.Room(0x20, 0), memory = c.Room(kRecord * 40);
  c.Poke(buffer + 0x20, held);
  c.Poke(held, memory);
  c.Poke(held + 8, memory);
  c.Poke(held + 16, memory + kRecord * capacity);
  c.Poke(held + 24, capacity);
  c.Call(records, records + kRecord * left, records + kRecord * (left + right), int64_t(left), int64_t(right), buffer);
}

// ---- The scene's two jumps take the object 0x14050CD40 is given ----
MADE_UP_AT(14050CC40, 14050CD40) { c.CallAsGiven(); }
MADE_UP_AT(14050CCE0, 14050CD40) { c.CallAsGiven(); }

// ---- A man's state handed on: its asker is the one the slide question has (+4 the man, +0x38 the teams) ----
// GUESS: what the other pointers name; the callee only reads numbers and writes its answers there.
MADE_UP_AT(14058BBE0, 140972870) {
  const uint64_t frames = c.Room(8, 0);
  c.Poke(frames, uint32_t(c.Int(0, 90)));
  c.Call(c.Room(8), c.Room(8), frames, c.Room(0x200, 0), c.Room(0x200, 0), c.Room(8, 0), c.Arg(1), c.Room(0x200, 0));
}

// ---- The gauge's light, on an object of the case's own ----
// What 0x1406F8BC0 reads of the HUD: an inner object (+0xAB8) whose methods are PES's plain getters here, the numbers behind them,
// and a widget (+0xA08) with its two nodes and sixteen children. The players it looks up are the match's own.
MADE_UP_AT(1406F8B20, 14044CE80) {
  constexpr uint64_t kInner = 0xAB8, kWidget = 0xA08;
  constexpr uint64_t kAt4 = 0x140A73E20, kAtC = 0x140A73E90, kAt20 = 0x14217D310, kAt70 = 0x14124DAD0, kAtA4 = 0x140A605C0;  // rcx + ...
  constexpr uint64_t kInt90 = 0x140A43160, kInt98 = 0x140A42FA0, kIntA8 = 0x1409184F0;                   // [rcx + ...]
  const uint64_t object = c.Room(0x4000, 0), methods = c.Room(0x80, 0), table = c.Room(4 * 24, 0), inner = object + kInner;
  const uint64_t slots[] = {kAtA4, kInt98, kAt4, kAt70, kAt20, kIntA8, kInt90, kAt4, kAtC};    // +0, +8, ... +0x40
  for (int slot = 0; slot < 9; ++slot) c.Poke(methods + 8 * slot, slots[slot]);
  c.Poke(object + kInner, methods);
  // The first method's object is at inner + 0xA4: the side's numbers at +0x18 of it, the table of values at +0xB8.
  const uint64_t numbers = c.Room(0x30000, 0);
  c.Poke(inner + 0xA4 + 0x18, numbers);
  c.Poke(inner + 0xA4 + 0xB8, table);
  for (int i = 0; i < 22; ++i) c.Poke(table + 4 * i, c.One<float>({0.0f, 0.5f, 1.0f, 2.0f}));
  for (int entry = 0; entry < 33; ++entry) {  // 0xC8 each, from +0x228D4: two men of note (+0 and +0x58 from +0x22E4C), the floats
    const uint64_t at = numbers + 0x228D4 + 0xC8 * entry;
    for (int i = 0; i < 0xC8; i += 4)
      c.Poke(at + i, c.Chance(0.5) ? uint32_t(c.Int(0, 25)) : uint32_t(0));
    for (int i = 4; i < 0xB0; i += 8)
      if (c.Chance(0.3)) c.Poke(at + i, c.Float(0, 20000));
  }
  c.Poke(inner + 0x0C, uint8_t(c.Int(0, 30)));
  c.Poke(inner + 0x70, uint16_t(c.Int(0, 30)));
  c.Poke(inner + 0x20, uint8_t(c.Int(0, 20)));
  c.Poke(inner + 0x90, int32_t(c.Int(0, 12)));
  c.Poke(inner + 0x98, int32_t(c.One<int>({-1, 22, 40, int(c.Int(0, 21)), int(c.Int(0, 21)), int(c.Int(0, 21)), int(c.Int(0, 21))})));  // the man
  c.Poke(inner + 0xA8, int32_t(c.One<int>({0x15, int(c.Int(0, 50))})));                                                          // his kind
  c.Poke(object + 0xAE2, uint16_t(c.Int(0, 3)));
  c.Poke(object + 0xAE4, uint16_t(c.Int(0, 5)));
  c.Poke(object + 0xB01, uint8_t(c.One<int>({0, 9})));
  for (int i = 0; i < 16; ++i) c.Poke(object + 0x2826 + i, uint8_t(c.Int(0, 20)));
  c.Poke(object + 0x2474, uint16_t(c.Int(0, 0xFFFF)));
  const uint64_t widget = c.Room(0x4000, 0);
  for (const uint64_t at : {0x138, 0x140}) {
    const uint64_t node = c.Room(0x200, 0);
    c.Poke(node + 0x30, c.Room(0x200, 0));
    c.Poke(widget + at, node);
  }
  // Its list: none counted (+0x10), and sixteen children (+0x18), of each of which 0x141875550 takes the word at [+0xA8].
  const uint64_t list = c.Room(0x40, 0), children = c.Room(8 * 16, 0);
  for (int i = 0; i < 16; ++i) {
    const uint64_t child = c.Room(0x100, 0), held = c.Room(8, 0);
    c.Poke(held, c.Room(0x40, 0));
    c.Poke(child + 0xA8, held);
    c.Poke(children + 8 * i, child);
  }
  c.Poke(list + 0x18, children);
  c.Poke(widget + 0x130, list);
  c.Poke(object + kWidget, widget);
  c.Call(object);
}

// ---- The computer coach's two questions, with the match's own bench: 0x140521090's, which is waited for ----
MADE_UP_AT(1405242A0, 140521090) {  // the bench, its changes so far and the match are varied (in this copy of the match)
  const uint64_t bench = c.Arg(1), match = At<uint64_t>(c.Main() + 0x270);
  c.Poke(match + 0x1168, int32_t(c.One<int>({1, 2, 2, 3, 3, 3})));    // the period
  c.Poke(bench + 0x10, int32_t(c.Int(0, 3)));                        // changes made
  c.Poke(bench + 0x14, uint8_t(c.Int(0, 12)));                       // the foremost position
  for (int man = 0; man < 22; ++man) c.Poke(match + 0x1748 + man, uint8_t(c.Chance(0.9)));
  c.Call(bench);
}
MADE_UP_AT(140520DE0, 140521090) {  // the setting it falls back on, and whose pad is asked about
  const uint64_t bench = c.Arg(1);
  c.Poke(At<uint64_t>(bench + 0x370) + 0xA290, uint8_t(c.Int(0, 12)));
  c.Poke(bench + 0x08, uint32_t(c.Int(0, 1)));
  c.Call(bench);
}

// ---- The kick order, with the contact judge's objects: anywhere on the pitch, so inside and outside the region ----
// GUESS: the arguments but the first are made up; 0x1405B7470 hands them from its own frame.
MADE_UP_AT(1405B8000, 1405B7470) {
  const uint64_t asked = c.Room(16, 0);
  c.Poke(asked, c.Float(-55, 55));
  c.Poke(asked + 8, c.Float(-34, 34));
  c.Call(c.Arg(1), asked, c.Int(0, 22), c.Int(0, 22), c.Int(0, 40), c.Int(0, 1), c.Int(0, 1), c.Int(0, 255));
}

// ---- The clock's allowance reads the match alone: its numbers are varied where the controller asks ----
MADE_UP_AT(140A6BA90, 14044CE80) {
  const uint64_t match = At<uint64_t>(c.Main() + 0x270);
  c.Poke(match + 0x1168, int32_t(c.Int(0, 8)));                                  // the period
  c.Poke(match + 0x1170, c.One<float>({0.0f, 21599.0f, 21600.0f, c.Float(0, 30000)}));  // the clock
  c.Poke(match + 0x11B0, uint8_t(c.One<int>({19, 19, 0, 5})));
  c.Poke(match + 0x11BD, uint8_t(c.Int(0, 1)));
  c.Poke(match + 0x1378, int32_t(c.Int(0, 2)));
  c.Poke(match + 0x1554, int32_t(c.Int(0, 7)));                                  // the restart
  c.Poke(match + 0x1574, int32_t(c.Int(0, 6)));                                  // the phase
  c.Call();
}

// ---- A man held by the dead ball: named by his side's analysis a moment ago, with one of the two side tests true or not ----
void pes_fn_140A3AEE0(PesState& s);
void pes_fn_140A489A0(PesState& s);
MADE_UP_AT(1409243F0, 1409243F0) {
  const uint64_t self = c.Arg(1), match = At<uint64_t>(c.Main() + 0x270), side_object = At<uint64_t>(At<uint64_t>(self + 0x7E0) + 0x18);
  const uint32_t man = At<uint32_t>(self + 0x18);
  const int side = man >= 11 && man < 22;
  c.Poke(match + 0x116C, int32_t(c.One<int>({1, 1, 1, 2, 0})));  // the tests answer only in play (1); 2 is stopped
  // The naming (the record at +0x24F2C): the tick (+8), the side (+0x14), the man's number in his squad (+0x18).
  c.Poke(side_object + 0x24F34, int32_t(At<int32_t>(match + 0x1198) - c.Int(0, 400)));
  c.Poke(side_object + 0x24F40, int32_t(c.Chance(0.9) ? side : side ^ 1));
  c.Poke(side_object + 0x24F44, pes::CallFromPesFrame<uint32_t>(c.s, pes_fn_140A3AEE0, c.Squad(side), man));
  c.Poke(side_object + 0x24FE0, int32_t(c.Chance(0.4)));  // 0x140A4C6B0
  c.Poke(side_object + 0x24FE4, int32_t(c.Chance(0.4)));  // 0x140A4C680
  const uint64_t clip = pes::CallFromPesFrame<uint64_t>(c.s, pes_fn_140A489A0, c.Main(), man);
  c.Poke(clip + 0x6C, uint8_t(c.Chance(0.2)));   // a scene runs
  c.Poke(clip + 0x04, int32_t(c.Int(0, 2)));     // its number
  c.Call(self);  // not as given: the two lookups above have used the registers
}

// ---- A free kick taker who has waited any time and no shot allowed: the ball out wide (the two times he waits for a mate), or a
// side that builds up short among men close together (the opponent nearest a mate near him now or not) ----
MADE_UP_AT(142136330, 142136330) {
  const uint64_t self = c.Arg(1), senses = At<uint64_t>(c.Arg(3) + 0x20), match = At<uint64_t>(c.Main() + 0x270);
  c.Poke(self + 0x40, uint32_t(c.Int(0, 800)));  // ticks waited
  c.Poke(self + 0x4C, uint32_t(3));              // thoughts
  c.Poke(senses + 0x71, uint8_t(1));             // no shot
  if (c.Chance(0.6)) {
    c.Poke(senses + 0x40, c.One<float>({-45.f, 45.f}));
    c.Poke(senses + 0x48, c.One<float>({-33.f, 33.f}));
  } else {
    c.Poke(senses + 0x48, 0.0f);
    c.Poke(At<uint64_t>(c.Arg(3)) + 0x3C, int32_t(1));  // builds up short
    c.Poke(match + 0x14B8, c.Float(20, 60));
    for (int man = 0; man < 22; ++man) {
      const uint64_t body = c.Motion(man);
      c.Poke(body + 0x55C, c.Float(-14, 14));
      c.Poke(body + 0x564, c.Float(-14, 14));
    }
  }
  c.CallAsGiven();
}

// ---- The place across of one who is none of the 22: his mark is looked up at place 0 ----
MADE_UP_AT(1406276B0, 1406276B0) {
  const uint64_t team = c.Arg(3);
  c.Poke(team + 0xB8D0, c.Chance(0.5) ? At<uint32_t>(team + 0x558) : uint32_t(255));  // the man singled out, or nobody
  c.s.gpr[9] = uint64_t(c.Int(20, 25));
  c.CallAsGiven();
}

// ---- The chooser of a marker's place, where the man placed stands at no number: our last man gets no less room then ----
MADE_UP_AT(140623750, 140623750) {
  const uint32_t man = uint32_t(c.Arg(5));
  if (man < 22 && c.Chance(0.5)) c.Poke(c.Motion(int(man)) + 0x55C, __builtin_nanf(""));
  c.CallAsGiven();
}

// ---- The keeper's block with him by the ball, facing about any way: the long block, and now and then a run that is no number ----
void pes_fn_140A57800(PesState& s);
MADE_UP_AT(14058CF90, 14058CF90) {
  const uint64_t frames = c.Arg(1), asker = c.Arg(2), point = c.Arg(3), to_the_ball = c.Arg(4), to_a_spot = c.Arg(5);
  const uint32_t man = At<uint32_t>(asker + 4);
  if (man < 22) {
    const uint64_t body = c.Motion(int(man));
    const uint64_t ball = pes::CallFromPesFrame<uint64_t>(c.s, pes_fn_140A57800, At<uint64_t>(c.Main() + 0x40));
    c.Poke(body + 0x55C, At<float>(ball) + c.Float(-4, 4));
    c.Poke(body + 0x564, At<float>(ball + 8) + c.Float(-4, 4));
    c.Poke(body + 0x554, c.Float(0, 360));
    if (c.Chance(0.2)) c.Poke(body + 0x574, __builtin_nanf(""));
  }
  c.Call(frames, asker, point, to_the_ball, to_a_spot);
}

// ---- The pitch's parts, asked about a value that is no number too ----
MADE_UP_AT(140A72FB0, 140A72FB0) {
  const float no_number = __builtin_nanf("");
  const float along = c.Chance(0.5) ? no_number : c.Float(-60, 60), across = c.Chance(0.5) ? no_number : c.Float(-40, 40);
  c.Call(c.Arg(1), uint8_t(c.Int(0, 15)), along, across, c.Float(0, 10));
}

// ---- A turning path toward a man who is not the last point: the branch that turns from his own line ----
MADE_UP_AT(1405BA6B0, 1405BA6B0) {
  const uint64_t wish = c.Arg(2), state = c.Arg(3);
  c.Poke(wish + 0x4C, uint8_t(0));
  c.Poke(state, uint32_t(c.Int(0, 21)));
  c.CallAsGiven();
}

// ---- The reach of a man whose run is no number: PES's compare says it is not fast ----
void pes_fn_140A48A10(PesState& s);
MADE_UP_AT(1405BBAB0, 1405BBAB0) {
  const uint64_t self = c.Arg(1), second = c.Arg(2), third = c.Arg(3), fourth = c.Arg(4), record = c.Arg(5);
  const uint32_t player = uint32_t(c.Arg(6));
  if (record != 0 && player < 22) {
    const uint64_t body = pes::CallFromPesFrame<uint64_t>(c.s, pes_fn_140A48A10, c.Main(), player);
    c.Poke(body + 0x3F4, uint8_t(1));  // 0x140A75BE0 answers 4: one reading, above 22
    c.Poke(body + 0x108, uint8_t(0));
    c.Poke(body + 0x3FC, 30.0f);
    c.Poke(body + 0x5B0, int32_t(0));
    if (c.Chance(0.5)) c.Poke(body + 0x574, __builtin_nanf(""));
  }
  c.Call(self, second, third, fourth, record, player, uint8_t(1));
}
