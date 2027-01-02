// What no match reaches of the goalkeeper group's small ones: lists, records and answers that need nothing of the match but memory.
#include "made_up.hpp"

using pes::made_up::Case;
using pes::At;

namespace {
// The teams of the man whose think the case waits in (0x140928FC0): the object the rules call the match's teams.
uint64_t TeamsOfTheThink(Case& c) { return At<uint64_t>(c.Arg(1) + 0x7E0); }
}  // namespace

// The long throw and the low punt take what the throw takes: the keeper's turn.
MADE_UP_AT(140509F60, 14050A4A0) { c.Call(c.Arg(1)); }
MADE_UP_AT(14050A210, 14050A4A0) { c.Call(c.Arg(1)); }
// Advantage: the judge the match updates, with any kind of foul, wait and end.
MADE_UP_AT(14050FF50, 14050B490) {
  const uint64_t judge = c.Arg(1);
  if (c.Chance(0.7)) c.Poke(judge + 0x10, uint32_t(c.Int(0, 900)));
  if (c.Chance(0.7)) c.Poke(judge + 0x28, int32_t(c.Int(0, 8)));
  if (c.Chance(0.3)) c.Poke(judge + 0x48, uint8_t(c.Int(0, 1)));
  c.Call(judge);
}
// As 0x14051E970 asks: the third argument is the object at main +0x2AD0, whose byte at +0xC319 picks the way.
// The table is what 0x140A3E8A0 answers there: +0x750D0 of the teams' object at +0xE0.
MADE_UP_AT(14051E5B0, 140928FC0) {
  const uint64_t side = c.Room(8), asked = At<uint64_t>(c.Main() + 0x2AD0);
  c.Poke(side, int32_t(c.Int(0, 1)));
  c.Poke(asked + 0xC319, uint8_t(c.Chance(0.2)));
  c.Call(side, At<uint64_t>(TeamsOfTheThink(c) + 0xE0) + 0x750D0, asked);
}
MADE_UP_AT(1405204D0, 142110C90) { c.Call(c.Room(8), c.Int(0, 1)); }
// GUESS: what is to be taken is an object with its side at +8, nobody excluded (+0x20) and the table the bench has at +0x368.
MADE_UP_AT(140522300, 140521090) {
  const uint64_t request = c.Room(0x400, 0);
  c.Poke(request + 0x08, int32_t(c.Int(0, 1)));
  c.Poke(request + 0x368, At<uint64_t>(c.Arg(1) + 0x368));
  c.Call(request);
}
// The bench the match tells of an event.
MADE_UP_AT(140523910, 140521090) { c.Call(c.Arg(1)); }
// Where a pass starts: (unread, the start filled, to, from, delay, wait, a byte, the teams).
MADE_UP_AT(1405B94F0, 140928FC0) {
  const uint64_t teams = TeamsOfTheThink(c), start = c.Room(0x40);
  const int64_t from = c.Int(0, 21), to = c.Chance(0.1) ? from : c.Int(0, 21);
  c.Call(c.Room(8), start, to, from, c.Float(0, 2), c.Float(0, 2), c.Int(0, 1), teams);
}
// As 0x1405BC1F0 asks with its own third argument; the settings are read at three places only.
MADE_UP_AT(1405BB1E0, 1405BC1F0) {
  const uint64_t settings = c.Room(0x50);
  for (const uint64_t at : {0x14, 0x34, 0x4C}) c.Poke(settings + at, c.Float(0, 60));
  c.Call(c.Arg(3), settings);
}
// As 0x140600A80 passes its own arguments on: (the think, its byte, its fourth, fifth and sixth).
MADE_UP_AT(140600440, 140600A80) {
  const uint64_t self = c.Arg(1);
  if (c.Chance(0.2)) c.Poke(self + 0x79, uint8_t(1));
  if (c.Chance(0.5)) c.Poke(self + 0x2D0, int32_t(c.Int(0, 12)));
  if (c.Chance(0.5)) c.Poke(self + 0x329, uint8_t(c.Int(0, 1)));
  c.Call(self, c.Arg(3), c.Arg(4), c.Arg(5), c.Arg(6));
}

// As 0x140610A30 asks: (the match AI, first in the context; a man; room for the spot across).
MADE_UP_AT(14060D4D0, 140610A30) { c.Call(At<uint64_t>(c.Arg(2)), c.Int(0, 21), c.Room(16)); }
// As 0x14061A640 asks: its context and its man, or any man.
MADE_UP_AT(14061AD10, 14061A640) { c.Call(c.Arg(2), c.Chance(0.5) ? int64_t(c.Arg(3)) : c.Int(0, 21)); }
MADE_UP_AT(14061B110, 14061A640) { c.Call(c.Arg(2), c.Chance(0.5) ? int64_t(c.Arg(3)) : c.Int(0, 21)); }
// (the teams, the man's number behind a pointer).
MADE_UP_AT(14062AF10, 140928FC0) {
  const uint64_t who = c.Room(8);
  c.Poke(who, int32_t(c.Int(0, 21)));
  c.Call(TeamsOfTheThink(c), who);
}
namespace {
// The record 0x1406315B0 makes on its stack for the places: a point at +4, a third man at +0x10, two numbers at +0x14, two places at +0x1C.
// GUESS: only what the callees are seen to read is filled; the rest is zero.
uint64_t CoverRecord(Case& c) {
  const uint64_t record = c.Room(0x60, 0);
  for (const uint64_t at : {0x04, 0x08, 0x0C, 0x1C, 0x20, 0x24, 0x28, 0x2C, 0x30}) c.Poke(record + at, c.Float(-50, 50));
  c.Poke(record + 0x10, int32_t(c.Int(0, 21)));
  c.Poke(record + 0x14, int32_t(c.Int(0, 10)));
  c.Poke(record + 0x18, int32_t(c.Int(0, 10)));
  return record;
}
}  // namespace
MADE_UP_AT(14062CCF0, 1406315B0) { c.Call(c.Arg(2), CoverRecord(c), c.Int(0, 1)); }
MADE_UP_AT(14062EF30, 1406315B0) { c.Call(c.Room(16), c.Arg(2), CoverRecord(c)); }
MADE_UP_AT(14062FE40, 1406315B0) { c.Call(c.Arg(2), c.Int(0, 21)); }
// As 0x140631CB0 asks: its own three arguments and one of the places.
MADE_UP_AT(14062D9A0, 140631CB0) { c.Call(c.Arg(1), c.Arg(2), c.Arg(3), c.Int(0, 9)); }
// As 0x14062D9A0 asks: (its context, its man, another man, its place).
MADE_UP_AT(140630880, 14062D9A0) { c.Call(c.Arg(2), c.Arg(3), c.Int(0, 21), c.Arg(4)); }
// GUESS: the third argument is the settings record PES takes from its database; it is read at a switch (+0x7C), the rest is zero.
MADE_UP_AT(1406309A0, 14062D9A0) {
  const uint64_t settings = c.Room(0x100, 0);
  c.Poke(settings + 0x7C, uint8_t(c.Int(0, 1)));
  c.Call(c.Arg(2), c.Arg(3), settings);
}

// As 0x14062D9A0 asks: (context, man, place, another man, the list it keeps at +0x14 of what it picked).
MADE_UP_AT(140630E60, 14062D9A0) { c.Call(c.Arg(2), c.Arg(3), c.Arg(4), c.Int(0, 21), c.Arg(1) + 0x14); }
// As 0x1406315B0 asks on its context and record.
MADE_UP_AT(140631160, 1406315B0) { c.Call(c.Arg(2), CoverRecord(c), c.Int(0, 1)); }
MADE_UP_AT(140631DE0, 1406315B0) { c.Call(c.Arg(2), CoverRecord(c)); }
MADE_UP_AT(140632210, 1406315B0) { c.Call(c.Arg(2), CoverRecord(c), c.Int(0, 1)); }
// As 0x140634470 asks: its three arguments and the side (+8 of the first), here also any man.
MADE_UP_AT(140632E70, 140634470) {
  c.Call(c.Arg(1), c.Arg(2), c.Arg(3), c.Chance(0.5) ? int64_t(At<int32_t>(c.Arg(1) + 8)) : c.Int(0, 21));
}
MADE_UP_AT(140633710, 140634470) {
  c.Call(c.Arg(1), c.Arg(2), c.Arg(3), c.Chance(0.5) ? int64_t(At<int32_t>(c.Arg(1) + 8)) : c.Int(0, 21));
}
// As 0x140632AE0 passes its own arguments on.
MADE_UP_AT(1406324A0, 140632AE0) { c.Call(c.Arg(1), c.Arg(2), c.Arg(3)); }
// As 0x1406BA6C0 asks: (the record, a motion, a value, a flag, the motions it was given).
MADE_UP_AT(1406BA5E0, 1406BA6C0) { c.Call(c.Arg(1), c.Int(0, 0x1124), c.Int(0, 4), c.Int(0, 1), c.Arg(3)); }
// GUESS: the rows of places come from PES's database, so any row and one past either end.
MADE_UP(140A597D0) { c.Call(c.Room(16), c.Int(-1, 40)); }
// As 0x14210BE70 has them: (a plan, its turn, what it is told, its point, a tick, what is left of a jump).
MADE_UP_AT(14210B890, 14210BE70) { c.Call(c.Room(0x3C, 0), c.Arg(3), c.Arg(4), c.Arg(5), c.Int(0, 249), c.Int(0, 100)); }
// As 0x14211FE20 asks: (the thought, from where, a target, the man of its fifth argument, a flag, the debug colour).
// GUESS: the target is any point of the pitch.
MADE_UP_AT(14211FAF0, 14211FE20) {
  const uint64_t target = c.Room(16);
  c.Poke(target, c.Float(-52, 52)), c.Poke(target + 4, c.Float(0, 2)), c.Poke(target + 8, c.Float(-34, 34));
  c.Call(c.Arg(2), c.Arg(3), target, c.Arg(5), c.Int(0, 1), uint32_t(0xFF0000FF));
}

// The four-number entry is filled the first time it is asked for: filled already, empty, and with something to fill.
MADE_UP(14063CCF0) {
  const uint64_t holder = c.Room(0x28), kept = c.Room(0x20, 0);
  c.Poke(holder + 0x20, kept);
  c.Poke(kept, uint64_t(c.Chance(0.3)));
  c.Poke(kept + 0x18, c.One<int64_t>({-1, 0, 1, 2, 7, 40}));
  c.Call(holder);
}
// The two spots change places, one spot with itself too.
MADE_UP(14063C4B0) {
  const uint64_t one = c.Room(64), other = c.Chance(0.1) ? one : c.Room(64);
  c.Call(one, other);
}
// Any man, none too; while the players think, since PES looks at his motion.
MADE_UP_AT(1406420B0, 142110C90) { c.Call(c.Room(0x20), c.Int(-1, 22)); }
// Rotations of a stretch of up to sixteen, the middle anywhere in it, both ends too.
MADE_UP(140A79180) {
  const uint64_t first = c.Room(8 * 16);
  const int64_t count = c.Int(0, 16), middle = c.Int(0, count);
  c.Call(first, first + 8 * middle, first + 8 * count);
}
MADE_UP(1421224C0) { c.Call(c.Room(0x200)); }
// A record of seventeen arguments; now and then the place handed in is the record's own.
MADE_UP(14050EE40) {
  const uint64_t record = c.Room(0x60), place = c.Chance(0.2) ? record + 0x34 : c.Room(16);
  const auto any = [&c] { return uint32_t(c.Int(0, 0x7FFFFFFF)); };
  c.Call(record, any(), any(), any(), any(), any(), place, any(), any(), any(), any(), any(), any(), any(), any(), any(), any());
}
// An object built with its block from PES's heap.
MADE_UP(1406AECF0) { c.Call(c.Room(0xE0)); }
// A place of a lane, any lane.
MADE_UP(14051C000) { c.Call(c.Room(16), c.Int(0, 255)); }

// Along the ball's way when he need not hurry (a ball that hardly moves, or any kind above 1): PES then has the quick way without asking.
MADE_UP_AT(14058BD90, 14058BD90) {
  const uint64_t kind = c.Room(4, 0), speed = c.Room(12, 0);
  c.Poke(kind, int32_t(c.Int(0, 2)));
  if (c.Chance(0.3)) c.Poke(speed, c.Float(0, 0.5f));
  c.Call(c.Arg(1), c.Arg(2), c.Arg(3), c.Arg(4), speed, c.ArgFloat(6), kind, c.Arg(8), c.Arg(9), c.Arg(10), c.Arg(11), c.Arg(12), c.Arg(13));
}

// Stands him deep in his box by the pitch's lines, at the ball, free now and no strike taken off it: the test of the ball going over his line
// that PES asks only then (0x140585995) is reached, with their first man soon or late.
void pes_fn_140A57800(PesState& s);
static void StandsDeep(pes::made_up::Case& c, uint64_t he) {
  const uint32_t me = pes::At<uint32_t>(he + 4);
  const int side = me >= 11 && me < 22;
  const uint64_t analysis = pes::At<uint64_t>(pes::At<uint64_t>(he + 0x38) + 0x18), pitch = pes::At<uint64_t>(c.Main() + 0x2AA8);
  const uint64_t ball = pes::Call<uint64_t>(c.s, pes_fn_140A57800, pes::At<uint64_t>(c.Main() + 0x40));
  const uint64_t motion = c.Motion(int(me));
  c.Poke(pitch, c.Float(0, 50));  // half the length
  c.Poke(pitch + 0x10, -1000.f);
  c.Poke(pitch + 0x18, 0.f);
  c.Poke(pitch + 0x1C, 1000.f);
  c.Poke(c.Record(int(me)) + 0x142C, int32_t(0));
  c.Poke(motion + 0x55C, pes::At<float>(ball));
  c.Poke(motion + 0x564, pes::At<float>(ball + 8));
  for (const uint64_t step : {0x574, 0x578, 0x57C}) c.Poke(motion + step, 0.f);
  c.Poke(c.Team(side) + 0x254, int8_t(c.One({-1, 1})));
  c.Poke(analysis + 0x251FA + uint64_t(side), uint8_t(0));  // not a ball in the box
  for (int k = 0; k < 22; ++k) {
    c.Poke(analysis + 0x2470C + 8 * uint64_t(k) + 4, 0.f);
    c.Poke(analysis + 0x24840 + 8 * uint64_t(k) + 4, c.Float(0, 200));
  }
}

// May he clear: a ball over the line at any frame round the 1.8 seconds PES allows (the 108th of 60 a second still counts).
MADE_UP_AT(140585020, 140585020) {
  const uint64_t he = c.Arg(1), memory = c.Arg(2), over = c.Room(4, 0), how = c.Room(1, 0);
  c.Poke(over, int32_t(9 * c.Int(0, 30)));
  if (c.Chance(0.5)) {
    c.Poke(over, int32_t(0));  // he does not meet it
    StandsDeep(c, he);
  }
  c.Call(he, memory, over, how);
}

// Where a plan heads: every kind of plan (5 looks to the side he attacks) and none at all.
MADE_UP_AT(14211E650, 14211E650) {
  c.Poke(c.Arg(1) + 0xC4, int32_t(c.Int(0, 9)));
  c.Call(c.Arg(1), c.Arg(2));
}

// The other kind of long ball: PES judges the run of the man it is for.
MADE_UP_AT(1421240B0, 1421240B0) { c.Call(c.Int(0, 21), c.Arg(2), 1, c.Arg(4)); }

// The long pass of the keeper: between two mates who may both get it, PES asks their places a second time.
MADE_UP_AT(142132020, 142132020) { c.Call(c.Arg(1), c.Int(0, 1), c.Arg(3)); }

// Whether the goalkeeper takes a field man's order: late in the match's period 3 or any other, where the clock decides.
MADE_UP_AT(140509890, 140509890) {
  const uint64_t match = pes::At<uint64_t>(c.Main() + 0x270);
  c.Poke(match + 0x1168, int32_t(c.One({3, 5})));
  c.Call(c.Arg(1), c.Int(0, 1));
}

// Every man moving at exactly 2.5 km/h: whether he is taken to head where he moves turns on the last bit of that number.
static void AtTheSlowestWalk(pes::made_up::Case& c) {
  const float a_tick = 0.6944444179534912f / 60.f;
  for (int man = 0; man < 22; ++man) {
    const uint64_t motion = c.Motion(man);
    c.Poke(motion + 0x574, a_tick);
    c.Poke(motion + 0x578, 0.f);
    c.Poke(motion + 0x57C, 0.f);
  }
  c.CallAsGiven();
}
MADE_UP_AT(1409F3930, 1409F3930) { AtTheSlowestWalk(c); }
MADE_UP_AT(1409FA0B0, 1409FA0B0) { AtTheSlowestWalk(c); }
MADE_UP_AT(140694EE0, 140694EE0) { AtTheSlowestWalk(c); }
MADE_UP_AT(140594A10, 140594A10) { AtTheSlowestWalk(c); }
