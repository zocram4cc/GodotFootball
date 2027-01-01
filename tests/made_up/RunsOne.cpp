// Made-up cases for the RunsOne functions that no match reaches: runs, their searches and the small things they ask.
#include "made_up.hpp"

namespace {

// What the managers hand out (runs::Context): the match's AI, the team's block, the registry, the side, the man the team plays around.
constexpr uint64_t kContextMatchAi = 0x0, kContextRegistry = 0x10, kContextSide = 0x18, kContextReference = 0x1C;

uint64_t MatchAiOf(uint64_t context) { return pes::At<uint64_t>(context + kContextMatchAi); }

// A man: mostly one on the pitch, at times none.
int64_t Man(pes::made_up::Case& c) { return c.Chance(0.9) ? c.Int(0, 21) : c.One<int64_t>({22, 23, 255}); }

}  // namespace

// --- Setters and single sums: between two frames. ---

// (object, flag): the flag's byte is any value, so both "on" and "off" come up.
MADE_UP(14050A9D0) { c.Call(c.Room(0xD10), c.One<int64_t>({0, 1, 2, 0x100, 0xFF})); }

// (object, value, flag)
MADE_UP(140600DB0) { c.Call(c.Room(0x30), c.Int(0, 0xFFFFFFFF), c.Int(0, 255)); }

// (number): true for 16 alone.
MADE_UP(14063C9A0) { c.Call(c.One<int64_t>({15, 16, 17, 0, 0x100000010})); }

// (first, last, out) of 0x18-byte records: none, one, several.
MADE_UP(14063C060) {
  const uint64_t from = c.Room(0x18 * 8), to = c.Room(0x18 * 8);
  c.Call(from, from + 0x18 * uint64_t(c.Int(0, 8)), to);
}

// (out, wanted): below nothing, nothing, a few.
MADE_UP(14063C410) { c.Call(c.Room(16), c.One<int64_t>({-1, 0, 1, 7, 64})); }

// (first, last, first2, last2, end of the destination, ?, keep): sorted runs of {4 bytes, float}.
MADE_UP(140A78480) {
  const uint64_t a = c.Room(8 * 8), b = c.Room(8 * 8), to = c.Room(8 * 20);
  const int64_t na = c.Int(0, 8), nb = c.Int(0, 8);
  float value = 0.0f;
  for (int64_t i = 0; i < na; ++i) c.Poke<float>(a + 8 * i + 4, value += float(c.Int(0, 2)));
  value = 0.0f;
  for (int64_t i = 0; i < nb; ++i) c.Poke<float>(b + 8 * i + 4, value += float(c.Int(0, 2)));
  c.Call(a, a + 8 * na, b, b + 8 * nb, to + 8 * 20, uint64_t{0}, c.Int(0, 1));
}

// (object {side +0x10}, place {other man +0, across +0xC, word +0x10}, man, which side of the pitch)
MADE_UP_AT(140630D50, 140602060) {
  const uint64_t self = c.Room(0x20), place = c.Room(0x20);
  c.Poke<int32_t>(self + 0x10, int32_t(c.Int(0, 1)));
  c.Poke<int32_t>(place, int32_t(c.Int(0, 10)));
  c.Poke<float>(place + 0xC, c.Float(-40.0f, 40.0f));
  c.Poke<uint32_t>(place + 0x10, uint32_t(c.Int(0, 2)));
  c.Call(self, place, Man(c), c.Int(0, 2));
}

// (object {barred +0x78, kind +0x2D0, share +0x2D8}): all but the last step, which asks 0x1405FEE00 about a real object.
MADE_UP(1405FE670) {
  const uint64_t object = c.Room(0x300);
  c.Poke<uint8_t>(object + 0x78, uint8_t(c.Chance(0.3)));
  c.Poke<uint32_t>(object + 0x2D0, uint32_t(c.One<int64_t>({0, 1, 30, 31})));  // no kind that is asked
  c.Poke<float>(object + 0x2D8, c.One<float>({0.0f, 0.4999f, 0.5f, 1.0f}));
  c.Call(object);
}

// --- Asked while the runs are chosen: (kind of run, team, context) is the call at hand. ---

// (context, man, place)
MADE_UP_AT(140609970, 140602060) {
  const uint64_t to = c.Room(16);
  c.Poke<float>(to, c.Float(-55.0f, 55.0f));
  c.Poke<float>(to + 4, 0.0f);
  c.Poke<float>(to + 8, c.Float(-35.0f, 35.0f));
  c.Call(c.Arg(3), c.Int(0, 21), to);
}

// (match AI, man, out)
MADE_UP_AT(140606860, 140602060) { c.Call(MatchAiOf(c.Arg(3)), c.Int(0, 21), c.Room(16)); }

// (context, man)
MADE_UP_AT(14061ECE0, 140602060) { c.Call(c.Arg(3), Man(c)); }

// --- The diagonal run: (runners, context, team) is the choosing's call. ---

// (context, man): the questions of one man.
MADE_UP_AT(140612FC0, 140614290) { c.Call(c.Arg(2), c.Int(0, 21)); }
MADE_UP_AT(1406134C0, 140614290) { c.Call(c.Arg(2), c.Int(0, 21)); }
MADE_UP_AT(140615380, 140614290) { c.Call(c.Arg(2), c.Int(0, 21)); }
MADE_UP_AT(1406171C0, 140614290) { c.Call(c.Arg(2), c.Int(0, 21)); }
MADE_UP_AT(140617480, 140614290) { c.Call(c.Arg(2), c.Int(0, 21)); }

// (context)
MADE_UP_AT(140613620, 140614290) { c.Call(c.Arg(2)); }

// (runners, context, team, found)
MADE_UP_AT(140614610, 140614290) {
  const uint64_t found = c.Room(8, 0);
  c.Call(c.Arg(1), c.Arg(2), c.Arg(3), found);
}
MADE_UP_AT(140614810, 140614290) {
  const uint64_t found = c.Room(8, 0);
  c.Call(c.Arg(1), c.Arg(2), c.Arg(3), found);
}

// (match AI, man)
MADE_UP_AT(140695800, 140614290) { c.Call(MatchAiOf(c.Arg(2)), c.Int(0, 21)); }
MADE_UP_AT(140696BA0, 140614290) { c.Call(MatchAiOf(c.Arg(2)), c.Int(0, 21)); }

// --- Small things asked with an object of their own. ---

// (ball path unused, side): does the ball as it goes on now end in that side's goal.
MADE_UP_AT(14050D7F0, 140602060) { c.Call(c.Arg(1), c.Int(0, 1)); }

// (list {count, entries of 12 bytes}, number): the entries naming the number go.
MADE_UP(140A3F050) {
  const uint64_t list = c.Room(4 + 12 * 16, 0);
  const int64_t count = c.Int(0, 8);
  c.Poke<uint32_t>(list, uint32_t(count));
  for (int64_t i = 0; i < count * 3; ++i) c.Poke<uint32_t>(list + 4 + 4 * i, uint32_t(c.One<int64_t>({0, 1, 2, 3, 255})));
  c.Call(list, c.One<int64_t>({0, 1, 2, 3, 255}));
}

// (object {own side at +0x10, whose +0x7C is the scale, at +0xF0}): the side's value 3 as a lean.
MADE_UP_AT(14063F230, 140602060) {
  const uint64_t self = c.Room(0x100), scale = c.Room(0x80);
  c.Poke<uint64_t>(self + 0x10, c.Team(int(c.Int(0, 1))));
  c.Poke<uint64_t>(self + 0xF0, scale);
  c.Poke<float>(scale + 0x7C, c.Float(-5.0f, 5.0f));
  c.Call(self);
}

// (object {own block +0x10, analysis +0x20, side +0x110}, block, line)
MADE_UP_AT(140687820, 140602060) {
  const uint64_t object = c.Room(0x120), analysis = c.Room(0x80), block = c.Room(0x8000, 0);
  c.Poke<uint64_t>(object + 0x10, c.Team(int(c.Int(0, 1))));
  c.Poke<uint64_t>(object + 0x20, analysis);
  c.Poke<int32_t>(object + 0x110, int32_t(c.Int(0, 1)));
  for (int side = 0; side < 2; ++side) {
    c.Poke<float>(analysis + 0x38 + 0x14 * side, c.Float(-55.0f, 55.0f));
    c.Poke<float>(analysis + 0x44 + 0x14 * side, c.Float(-55.0f, 55.0f));
  }
  const int32_t line = int32_t(c.Int(0, 3));
  for (int i = 0; i < 11; ++i) {
    c.Poke<uint32_t>(block + 0x3FB8 + 4 * i, uint32_t(c.Int(0, 2)));
    c.Poke<int32_t>(block + 0x7B88 + 8 * i, int32_t(c.Int(0, 3)));
  }
  for (int i = 0; i < 4; ++i) c.Poke<float>(block + 0x7B14 + 20 * i, c.Float(-55.0f, 55.0f));
  c.Poke<float>(block + 0x7B24, c.Float(-55.0f, 55.0f));
  c.Poke<float>(block + 0x7D58, c.Float(-55.0f, 55.0f));
  c.Call(object, block, line);
}

// (object {match AI at +0, which +0x10}, ?, man): has the man a pass forward to him of late.
MADE_UP_AT(140632320, 140602060) {
  const uint64_t object = c.Room(0x20);
  c.Poke<uint64_t>(object, MatchAiOf(c.Arg(3)));
  c.Poke<uint32_t>(object + 0x10, uint32_t(c.Int(0, 1)));
  c.Call(object, c.Room(8), c.Int(0, 21));
}

// (context {match AI, side at +0x10}, team, one, other)
MADE_UP_AT(140632C70, 140602060) {
  const uint64_t context = c.Room(0x20);
  const int side = int(c.Int(0, 1));
  c.Poke<uint64_t>(context, MatchAiOf(c.Arg(3)));
  c.Poke<uint8_t>(context + 0x10, uint8_t(side));
  c.Call(context, c.Team(side), c.Int(0, 21), c.Int(0, 21));
}

// (?, side, man, position) into a record of 16 bytes; men from 11 to 39 are rated.
MADE_UP_AT(140522970, 140602060) { c.Call(c.Room(16), c.Int(0, 2), c.Int(0, 40), c.Int(0, 12)); }

// (object {side +8, match AI +0x368}, number in the team, kind or 13 for the man's own, also for nobody)
MADE_UP_AT(140520E50, 140602060) {
  const uint64_t self = c.Room(0x370);
  c.Poke<int32_t>(self + 8, int32_t(c.Int(0, 1)));
  c.Poke<uint64_t>(self + 0x368, MatchAiOf(c.Arg(3)));
  c.Call(self, c.One<int64_t>({0, 1, 5, 10, 255}), c.Int(0, 13), c.Int(0, 1));
}

// --- Sorting entries of 24 bytes. ---

// (begin, the entry that is to come first, end): none, one, several on either side.
MADE_UP(14063C160) {
  const uint64_t begin = c.Room(24 * 16);
  const uint64_t middle = begin + 24 * uint64_t(c.Int(0, 7)), end = middle + 24 * uint64_t(c.Int(0, 7));
  c.Call(begin, middle, end);
}

// (first run's begin and end, second run's begin and end, the destination's end, the order, whether the second run's rest stays). The order is
// PES's "worthier first" (0x140602040): the float at +4, with equal ones often.
MADE_UP(14063B090) {
  const uint64_t a = c.Room(24 * 8), b = c.Room(24 * 8), to = c.Room(24 * 20), order = c.Room(16);
  const int64_t na = c.Int(0, 8), nb = c.Int(0, 8);
  for (int64_t i = 0; i < na; ++i) c.Poke<float>(a + 24 * i + 4, float(c.Int(0, 3)));
  for (int64_t i = 0; i < nb; ++i) c.Poke<float>(b + 24 * i + 4, float(c.Int(0, 3)));
  c.Poke<uint64_t>(order, 0x140602040);
  c.Call(a, a + 24 * na, b, b + 24 * nb, to + 24 * 20, order, c.Int(0, 1));
}
