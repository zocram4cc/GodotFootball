// Made-up cases for the RunsOne functions that no match reaches: runs, their searches and the small things they ask.
#include <cmath>
#include <cstdint>
#include <cstring>

#include "made_up.hpp"

void pes_fn_140A489F0(PesState&);
void pes_fn_140A48910(PesState&);
void pes_fn_140A48A10(PesState&);
void pes_fn_140A48A30(PesState&);
void pes_fn_140A3E190(PesState&);
void pes_fn_14124DAD0(PesState&);
void pes_fn_140A57800(PesState&);
void pes_fn_141E5D4C0(PesState&);
void pes_fn_140A489D0(PesState&);
void pes_fn_140A3AF90(PesState&);
void pes_fn_141B59E20(PesState&);

namespace {

// What the managers hand out (runs::Context): the match's AI, the team's block, the registry, the side, the man the team plays around.
constexpr uint64_t kContextMatchAi = 0x0, kContextRegistry = 0x10, kContextSide = 0x18, kContextReference = 0x1C;

uint64_t MatchAiOf(uint64_t context) { return pes::At<uint64_t>(context + kContextMatchAi); }

// A man: mostly one on the pitch, at times none.
int64_t Man(pes::made_up::Case& c) { return c.Chance(0.9) ? c.Int(0, 21) : c.One<int64_t>({22, 23, 255}); }

// What PES's own functions name. The registers are put back, so the call the case waits for keeps its arguments.
template <typename... Arguments>
uint64_t Ask(pes::made_up::Case& c, void (*function)(PesState&), Arguments... arguments) {
  const PesState kept = c.s;
  const uint64_t answer = pes::Call<uint64_t>(c.s, function, arguments...);
  std::memcpy(c.s.gpr, kept.gpr, sizeof c.s.gpr);
  std::memcpy(c.s.xmm, kept.xmm, sizeof c.s.xmm);
  return answer;
}
uint64_t Think(pes::made_up::Case& c, int64_t man) { return Ask(c, pes_fn_140A489F0, c.Main(), man); }
uint64_t Doing(pes::made_up::Case& c, int64_t man) { return Ask(c, pes_fn_140A48910, c.Main(), man); }
uint64_t Body(pes::made_up::Case& c, int64_t man) { return Ask(c, pes_fn_140A48A10, c.Main(), man); }

void Place(pes::made_up::Case& c, uint64_t at, float x, float z, float spread) {
  c.Poke<float>(at, x + c.Float(-spread, spread));
  c.Poke<float>(at + 4, 0.0f);
  c.Poke<float>(at + 8, z + c.Float(-spread, spread));
}

// A man's doing: its kind, how far along and how long.
void Busy(pes::made_up::Case& c, int64_t man) {
  const uint64_t state = Doing(c, man);
  c.Poke<uint8_t>(state + 0x1, uint8_t(c.One<int64_t>({0, 1, 2, 7, 10, 13, c.Int(0, 40)})));
  c.Poke<uint16_t>(state + 0x1A, uint16_t(c.Int(0, 60)));
  c.Poke<uint16_t>(state + 0x1C, uint16_t(c.One<int64_t>({0, c.Int(1, 90)})));
  c.Poke<uint8_t>(state + 0x40, uint8_t(c.Int(0, 2)));
}

// The world about a call the match is making, moved: where the men are and look, what they are doing, what their teams have them on. Both sides read
// the same, so any mixture is a fair question; the function then takes ways this match did not lead it.
void Shake(pes::made_up::Case& c) {
  const uint64_t main = c.Main(), ball = pes::At<uint64_t>(main + 0x40);
  const uint64_t ball_at = Ask(c, pes_fn_140A57800, ball);
  const float bx = pes::At<float>(ball_at), bz = pes::At<float>(ball_at + 8);
  const float near = c.One<float>({1.0f, 6.0f, 20.0f, 60.0f});
  for (int64_t man = 0; man < 22; ++man) {
    if (c.Chance(0.5)) continue;
    const uint64_t body = Body(c, man);
    Place(c, body + 0x55C, bx, bz, near);
    c.Poke<float>(body + 0x554, c.Float(0.0f, 360.0f));
    if (c.Chance(0.5)) Place(c, body + 0x574, 0.0f, 0.0f, c.One<float>({0.001f, 0.05f, 0.15f}));
    if (c.Chance(0.3)) Busy(c, man);
    const uint64_t think = Think(c, man);
    if (c.Chance(0.3)) c.Poke<int32_t>(think + 0x1438, int32_t(c.One<int64_t>({c.Int(0, 60), c.Int(0, 300), 1000000})));
    if (c.Chance(0.3)) Place(c, think + 0x1408, bx, bz, near);
  }
  for (int64_t side = 0; side < 2; ++side) {
    const uint64_t team = Ask(c, pes_fn_140A48A30, main, side);
    for (int k = 0; k < 11; ++k) {
      if (c.Chance(0.3)) c.Poke<int32_t>(team + 0xA2A0 + 4 * k, int32_t(c.One<int64_t>({0, 0, 1, 30, 47, 50, c.Int(0, 59)})));
      if (c.Chance(0.2)) c.Poke<int32_t>(team + 0x4C00 + 4 * k, int32_t(c.Int(0, 12)));
      if (c.Chance(0.2)) c.Poke<uint32_t>(team + 0x28C + 0x40 * k, uint32_t(c.Int(0, 24)));
    }
  }
}

// Where the match AI is at hand: what it has worked out about the ball and the lines.
void ShakeAnalysis(pes::made_up::Case& c, uint64_t match_ai) {
  const uint64_t analysis = pes::At<uint64_t>(match_ai + 0x18);
  const uint64_t ball_at = Ask(c, pes_fn_140A57800, pes::At<uint64_t>(c.Main() + 0x40));
  Place(c, analysis + 0x2482C, pes::At<float>(ball_at), pes::At<float>(ball_at + 8), c.One<float>({0.5f, 10.0f, 40.0f}));
  for (int side = 0; side < 2; ++side) {
    if (c.Chance(0.5)) c.Poke<float>(analysis + 0x38 + 20 * side, c.Float(-55.0f, 55.0f));
    if (c.Chance(0.5)) c.Poke<float>(analysis + 0x40 + 20 * side, c.Float(-55.0f, 55.0f));
    if (c.Chance(0.5)) c.Poke<float>(analysis + 0x44 + 20 * side, c.Float(-55.0f, 55.0f));
  }
  for (int i = 0; i < 22; ++i)
    if (c.Chance(0.3)) c.Poke<float>(analysis + 0x247D4 + 4 * i, c.Float(0.0f, 360.0f));
}

}  // namespace

// --- Setters and single sums: between two frames. ---

// (object, flag): the flag's byte is any value, so both "on" and "off" come up.
MADE_UP(14050A9D0) { c.Call(c.Room(0xD10), c.One<int64_t>({0, 1, 2, 0x100, 0xFF})); }

// (object, value, flag)
MADE_UP(140600DB0) { c.Call(c.Room(0x30), c.Int(0, 0xFFFFFFFF), c.Int(0, 255)); }

// (number): true for 16 alone.
MADE_UP(14063C9A0) { c.Call(c.One<int64_t>({15, 16, 17, 0, 0x100000010})); }

// (pointer to a code): every code about 67 to 75, whose yes and no PES takes from a jump table.
MADE_UP(140509F10) {
  const uint64_t at = c.Room(16);
  c.Poke<uint32_t>(at, uint32_t(c.Int(60, 80)));
  c.Call(at);
}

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

// --- May the keeper (or a man) claim the ball: (out, query, keeper's words, the order, flag byte), asked where the caller asks for another man. ---

MADE_UP_AT(1421162C0, 142115100) {
  const uint64_t out = c.Arg(1), query = c.Arg(2), keeper = c.Arg(3), order = c.Arg(4), main = c.Main();
  const int64_t player = pes::At<int32_t>(query + 0x4);
  if (player < 0 || player > 21) return;
  const int64_t side = player >= 11, other = side ^ 1;
  const uint64_t context = pes::At<uint64_t>(query + 0x38), analysis = pes::At<uint64_t>(context + 0x18), table = analysis + 0x24840;
  const uint64_t asked = c.Room(8, 0);
  c.Poke<uint8_t>(asked, uint8_t(c.One<int64_t>({0, 0, 1, 2})));

  const int64_t theirs = c.One<int64_t>({c.Int(0, 21), c.Int(0, 21), 255});
  c.Poke<uint32_t>(table + 88 * other, uint32_t(theirs));
  c.Poke<int32_t>(Think(c, player) + 0x1438, int32_t(c.One<int64_t>({c.Int(0, 40), c.Int(0, 160), c.Int(0, 600), 1000000})));
  if (theirs <= 21) c.Poke<int32_t>(Think(c, theirs) + 0x1438, int32_t(c.One<int64_t>({c.Int(0, 160), c.Int(150, 400), 1000000})));
  c.Poke<uint8_t>(table + 0xB2 + player, uint8_t(c.Int(0, 2)));
  for (const uint64_t entry : {table + 88 * side, table + 88 * side + 8}) c.Poke<uint32_t>(entry, uint32_t(c.One<int64_t>({c.Int(0, 21), 255})));
  c.Poke<float>(table + 88 * side + 4, c.Float(0.0f, 300.0f));
  c.Poke<float>(table + 88 * side + 0xC, c.One<float>({c.Float(0.0f, 600.0f), 10000.0f}));

  const uint64_t ball_at = Ask(c, pes_fn_140A57800, pes::At<uint64_t>(main + 0x40));
  const float bx = pes::At<float>(ball_at), bz = pes::At<float>(ball_at + 8);
  const uint64_t think = Think(c, player);
  Place(c, think + 0x1408, bx, bz, 15.0f);
  Place(c, think + 0x1414, bx, bz, c.One<float>({0.0f, 10.0f}));
  Place(c, think + 0x143C, c.Float(-55.0f, 55.0f), c.Float(-30.0f, 30.0f), 2.0f);
  const uint64_t mate = pes::At<uint32_t>(table + 88 * side + (pes::At<uint8_t>(table + 0xB2 + player) > 0 ? 0 : 8));
  if (mate <= 21) Place(c, Think(c, int64_t(mate)) + 0x1408, bx, bz, 40.0f);
  const uint64_t bits = Ask(c, pes_fn_14124DAD0, think);
  c.Poke<uint32_t>(bits + 0x48, (pes::At<uint32_t>(bits + 0x48) & ~(3u << 19)) | uint32_t(c.One<int64_t>({0, 1, 2, 3})) << 19);

  const uint64_t event = Ask(c, pes_fn_140A3E190, pes::At<uint64_t>(context + 0xE0), 0);
  c.Poke<uint32_t>(event, uint32_t(c.One<int64_t>({0, 1, 2, 3, 4, 16})));
  c.Poke<int32_t>(event + 0x4, int32_t(c.Int(0, 1)));
  c.Poke<uint32_t>(event + 0x1C, uint32_t(c.One<int64_t>({0, 4})));
  c.Poke<uint8_t>(analysis + 0x251FA + side, uint8_t(c.Chance(0.8)));
  c.Poke<uint32_t>(analysis + 0x24838, uint32_t(c.One<int64_t>({c.Int(0, 21), player, 255})));
  c.Poke<float>(analysis + 0x247D4 + 4 * player, c.Float(0.0f, 360.0f));
  c.Poke<uint32_t>(Body(c, player) + 0x5D4, uint32_t(c.One<int64_t>({0, 62})));
  Busy(c, player);
  if (theirs <= 21) Busy(c, theirs);
  c.Poke<uint8_t>(order + 0x1329, uint8_t(c.Int(0, 1)));
  c.Poke<uint32_t>(order + 0x132C, uint32_t(c.Int(0, 300)));
  c.Poke<uint8_t>(Ask(c, pes_fn_140A48A30, main, side) + 0xB6DE, uint8_t(c.Int(0, 1)));

  // The pitch's own lines, moved about the real ball.
  const uint64_t pitch = pes::At<uint64_t>(main + 0x2AA8);
  const float end = c.One<float>({52.5f, std::fabs(bx) - 0.5f, std::fabs(bx) + 3.0f});
  c.Poke<float>(pitch + 0x0, end);
  c.Poke<float>(pitch + 0x4, c.One<float>({34.0f, std::fabs(bz)}));
  c.Poke<float>(pitch + 0x10, c.One<float>({end - 5.5f, std::fabs(bx)}));
  c.Poke<float>(pitch + 0x14, c.One<float>({9.16f, std::fabs(bz) + 1.0f, 40.0f}));
  c.Poke<float>(pitch + 0x18, c.One<float>({end - 16.5f, std::fabs(bx) - 2.0f, -10.0f}));
  c.Poke<float>(pitch + 0x1C, c.One<float>({20.16f, std::fabs(bz) + 1.0f, 40.0f}));
  c.Call(out, query, keeper, order, asked);
}

// (query, the other man, the target, flag out), asked where the caller is.
MADE_UP_AT(14096FDA0, 140970E40) {
  const uint64_t query = c.Arg(1), main = c.Main();
  const int64_t player = pes::At<int32_t>(query + 0x4);
  if (player < 0 || player > 21) return;
  const int64_t side = player >= 11;
  const int64_t him = c.Chance(0.9) ? (side ? c.Int(0, 10) : c.Int(11, 21)) : c.Int(0, 21);
  const uint64_t context = pes::At<uint64_t>(query + 0x38), analysis = pes::At<uint64_t>(context + 0x18);
  const uint64_t other = c.Room(8, 0), target = c.Room(16, 0), flag = c.Room(8);
  c.Poke<uint32_t>(other, uint32_t(him));

  const uint64_t ball_at = Ask(c, pes_fn_140A57800, pes::At<uint64_t>(main + 0x40));
  const float bx = pes::At<float>(ball_at), bz = pes::At<float>(ball_at + 8);
  const float near = c.One<float>({0.5f, 2.0f, 8.0f});
  Place(c, Body(c, player) + 0x55C, bx, bz, near);
  Place(c, Body(c, him) + 0x55C, bx, bz, near);
  Place(c, target, bx, bz, c.One<float>({2.0f, 10.0f, 40.0f}));
  for (const int64_t man : {player, him}) {
    const uint64_t body = Body(c, man);
    c.Poke<float>(body + 0x554, c.Float(0.0f, 360.0f));
    c.Poke<uint32_t>(body + 0x5D0, uint32_t(c.One<int64_t>({0, 1, 2, 5, 17, 52, 53})));
    Busy(c, man);
  }
  c.Poke<float>(analysis + 0x247D4 + 4 * player, c.Float(0.0f, 360.0f));
  c.Poke<float>(analysis + 0x40 + 20 * side, c.One<float>({bx, c.Float(-55.0f, 55.0f)}));
  for (int k = 0; k < 11; ++k) {
    const uint64_t entry = analysis + 0x22E4C + 200 * player + 8 * (side * 11 + k);
    const int64_t mate = c.One<int64_t>({side * 11 + k, 255});
    c.Poke<uint32_t>(entry, uint32_t(mate));
    c.Poke<float>(entry + 4, c.Float(0.0f, 400.0f));
    if (mate <= 21 && mate != player) {
      Busy(c, mate);
      Place(c, Body(c, mate) + 0x55C, bx, bz, 10.0f);
    }
  }
  const uint64_t event = Ask(c, pes_fn_140A3E190, pes::At<uint64_t>(context + 0xE0), 0);
  c.Poke<uint32_t>(event, uint32_t(c.One<int64_t>({0, 1, 2, 3, 5, 8, 16})));
  c.Poke<uint32_t>(event + 0x10, pes::At<uint32_t>(pes::At<uint64_t>(main + 0x270) + 0x1198) - uint32_t(c.One<int64_t>({0, 3, 12, 60, 300})));
  const uint64_t bits = Ask(c, pes_fn_14124DAD0, Think(c, player));
  c.Poke<uint32_t>(bits + 0x48, (pes::At<uint32_t>(bits + 0x48) & ~(1u << 12)) | uint32_t(c.Int(0, 1)) << 12);
  const uint64_t registry = Ask(c, pes_fn_141E5D4C0, pes::At<uint64_t>(query + 0x30), 60);
  if (registry != 0) {
    c.Poke<float>(registry + 0x74, c.Float(0.0f, 2.0f));
    c.Poke<float>(registry + 0x78, c.Float(0.0f, 2.0f));
  }
  c.Call(query, other, target, flag);
}

// --- Who of the team is to pick up a man: (orders, marker, asked, place), and the two sides' cover that asks it. ---

namespace {

// The marker's team block, the ball and the men, moved about a made-up question. Returns that question (the "asked" record).
uint64_t MarkQuestion(pes::made_up::Case& c, uint64_t marker) {
  const uint64_t main = c.Main();
  const int64_t side = pes::At<int32_t>(marker + 0x10);
  const uint64_t asked = c.Room(0x60, 0), team = Ask(c, pes_fn_140A48A30, main, side);
  const int64_t other_team = c.Int(0, 1), asker = c.Int(0, 10);
  c.Poke<int32_t>(asked, int32_t(asker));
  c.Poke<int32_t>(asked + 0x10, int32_t(other_team));
  c.Poke<int32_t>(asked + 0x14, int32_t(c.Int(-1, 10)));
  c.Poke<int32_t>(asked + 0x18, int32_t(c.One<int64_t>({-1, -1, c.Int(0, 10)})));
  const float way = float(pes::At<int8_t>(team + 0x254));
  const float spot_x = c.Float(-50.0f, 20.0f), spot_z = c.Float(-30.0f, 30.0f);
  for (int place = 0; place < 2; ++place) Place(c, asked + 0x1C + 12 * place, spot_x, spot_z, 3.0f);
  c.Poke<uint8_t>(asked + 0x34, uint8_t(c.Int(0, 3)));
  c.Poke<uint8_t>(asked + 0x36, uint8_t(c.Chance(0.6)));
  c.Poke<uint8_t>(asked + 0x37, uint8_t(c.Chance(0.15)));

  c.Poke<uint8_t>(team + 0x877C, uint8_t(c.Int(2, 5)));
  for (int t = 0; t < 2; ++t) {
    c.Poke<uint8_t>(team + 0x8768 + 20 * t, uint8_t(c.Int(2, 5)));
    c.Poke<float>(team + 0x875C + 20 * t, c.Float(-50.0f, 30.0f));
  }
  c.Poke<int32_t>(team + 0x6EC, int32_t(c.Int(0, 2)));
  const uint64_t analysis = pes::At<uint64_t>(pes::At<uint64_t>(marker) + 0x18);
  c.Poke<float>(analysis + 0x2482C, c.Float(-52.0f, 52.0f));
  c.Poke<float>(analysis + 0x24834, c.Float(-34.0f, 34.0f));
  for (int k = 0; k < 11; ++k) {
    c.Poke<int32_t>(team + 0x87D0 + 8 * k, int32_t(c.One<int64_t>({0, 1, other_team, other_team, 2})));
    c.Poke<uint8_t>(team + 0x87D4 + 8 * k, uint8_t(c.Int(0, 5)));
    c.Poke<int32_t>(team + 0x4C00 + 4 * k, int32_t(c.Chance(0.85)));
    // Seen and stood near the place, in the team's own frame.
    Place(c, team + 0x4B4C + 12 * k, way * spot_x, way * spot_z, c.One<float>({2.0f, 8.0f, 30.0f}));
    const uint64_t body = Body(c, side * 11 + k);
    Place(c, body + 0x55C, way * spot_x, way * spot_z, c.One<float>({1.0f, 6.0f, 30.0f}));
    c.Poke<uint8_t>(Doing(c, side * 11 + k) + 0x1, uint8_t(c.One<int64_t>({0, 1, 2, 3, 5, 10, 13, c.Int(0, 40)})));
  }
  c.Poke<int32_t>(team + 0x4B48, int32_t(c.One<int64_t>({side * 11 + c.Int(0, 10), 255})));
  const uint64_t tuning = Ask(c, pes_fn_141E5D4C0, pes::At<uint64_t>(marker + 8), 187);
  c.Poke<float>(tuning + 0x38, c.One<float>({8.0f, 30.0f, 200.0f}));
  c.Poke<float>(tuning + 0x3C, c.One<float>({3.0f, 15.0f, 100.0f}));
  c.Poke<float>(tuning + 0x70, c.Float(0.0f, 20.0f));
  c.Poke<float>(tuning + 0x74, c.Float(0.0f, 20.0f));
  return asked;
}

}  // namespace

MADE_UP_AT(14062E240, 1406315B0) {
  const uint64_t cover = c.Arg(1), marker = c.Arg(2);
  const uint64_t asked = MarkQuestion(c, marker);
  for (int place = 0; place < 2; ++place)
    c.Poke<int32_t>(cover + 0x28 + 4 * place, int32_t(c.One<int64_t>({-1, c.Int(0, 10)})));
  c.Call(cover, marker, asked, c.Int(0, 1));
}

// (cover, context, record): the record's two places are filled, and filled again where the man is past the team.
MADE_UP_AT(140631CB0, 1406315B0) {
  const uint64_t cover = c.Arg(1), context = c.Arg(2);
  const uint64_t record = MarkQuestion(c, context);
  for (int place = 0; place < 2; ++place) c.Poke<int32_t>(record + 0x14 + 4 * place, int32_t(c.One<int64_t>({-1, 3, 10, 11, 255})));
  c.Call(cover, context, record);
}

// --- Is there a way through for this man: (mate, the caller's object {carrier, teams, ..., ball, ...}, flag). ---

MADE_UP_AT(142123750, 14212A2D0) {
  const uint64_t context = c.Arg(3), main = c.Main();
  const uint64_t carrier_object = pes::At<uint64_t>(context), teams = pes::At<uint64_t>(context + 8);
  const int64_t carrier = pes::At<uint32_t>(carrier_object);
  if (carrier > 21) return;
  const int64_t side = carrier >= 11;
  const int64_t mate = side * 11 + c.Int(0, 10);
  const uint64_t analysis = pes::At<uint64_t>(teams + 0x18);
  const float direction = pes::At<float>(carrier_object + 0x14);

  c.Poke<int32_t>(pes::At<uint64_t>(context + 0x28) + 2924 + 0x3C + 4 * (carrier % 11), c.Chance(0.9) ? 11 : 0);
  const uint64_t ball = pes::At<uint64_t>(context + 0x20);
  Place(c, ball + 0x40, direction * c.Float(-30.0f, 40.0f), 0.0f, 20.0f);
  const float bx = pes::At<float>(ball + 0x40), bz = pes::At<float>(ball + 0x48);
  const uint64_t body = Body(c, mate);
  Place(c, body + 0x55C, bx + direction * c.Float(0.0f, 20.0f), bz, 15.0f);
  Place(c, body + 0x574, direction * 0.08f, 0.0f, c.One<float>({0.01f, 0.1f}));
  for (int s = 0; s < 2; ++s) c.Poke<float>(analysis + 0x40 + 20 * s, direction * c.Float(-10.0f, 52.0f));
  const uint64_t team = Ask(c, pes_fn_140A48A30, main, side);
  c.Poke<float>(team + 0x250, (direction > 0.0f ? 0.0f : 180.0f) + c.Float(-40.0f, 40.0f));
  c.Poke<uint8_t>(team + 0xB8A2, uint8_t(c.Chance(0.2)));
  c.Poke<uint32_t>(carrier_object + 0x3C, uint32_t(c.Int(0, 1)));
  c.Call(mate, context, c.Int(0, 1));
}

// The same asked of all the others at once: (that object, flag).
MADE_UP_AT(142125BB0, 14212A2D0) {
  const uint64_t context = c.Arg(3);
  const uint64_t carrier_object = pes::At<uint64_t>(context);
  const int64_t carrier = pes::At<uint32_t>(carrier_object);
  if (carrier > 21) return;
  const float direction = pes::At<float>(carrier_object + 0x14);
  for (int k = 0; k < 11; ++k) {
    c.Poke<int32_t>(pes::At<uint64_t>(context + 0x28) + 2924 + 0x3C + 4 * k, c.Chance(0.8) ? 11 : 0);
    const uint64_t body = Body(c, (carrier >= 11) * 11 + k);
    Place(c, body + 0x574, direction * 0.08f, 0.0f, 0.05f);
  }
  c.Call(context, c.Int(0, 1));
}

// --- Does this man go for the ball: (what is asked, whose +0x3B8 leads to the match's AI; man). ---

MADE_UP_AT(1405B5A00, 140602060) {
  const uint64_t match_ai = MatchAiOf(c.Arg(3)), main = c.Main();
  const uint64_t asked = c.Room(0x400, 0), leads = c.Room(8);
  c.Poke<uint64_t>(leads, match_ai);
  c.Poke<uint64_t>(asked + 0x3B8, leads);
  const int64_t man = c.Int(0, 21), side = man >= 11, other = side ^ 1;
  const uint64_t analysis = pes::At<uint64_t>(match_ai + 0x18), match = pes::At<uint64_t>(main + 0x270);
  const uint64_t ball = pes::At<uint64_t>(main + 0x40);

  c.Poke<int32_t>(match + 0x116C, c.Chance(0.95) ? 1 : 0);
  const uint64_t event = Ask(c, pes_fn_140A3E190, pes::At<uint64_t>(match_ai + 0xE0), 0);
  c.Poke<int32_t>(event, int32_t(c.One<int64_t>({0, 1, 2, 3, 5, 10, 13, 14, 16})));
  c.Poke<uint32_t>(event + 0x10, pes::At<uint32_t>(match + 0x1198) - uint32_t(c.One<int64_t>({0, 20, 31, 200, 1000})));

  const uint64_t ball_at = Ask(c, pes_fn_140A57800, ball);
  const float bx = pes::At<float>(ball_at), bz = pes::At<float>(ball_at + 8);
  const uint64_t keeper = Ask(c, pes_fn_140A48A10, main, other * 11);
  Place(c, keeper + 0x55C, bx, bz, c.One<float>({0.5f, 2.0f, 10.0f}));
  Place(c, Body(c, man) + 0x55C, bx, bz, c.One<float>({0.5f, 2.0f, 10.0f}));
  const uint64_t doing = Doing(c, other * 11);
  c.Poke<uint8_t>(doing + 0x1, uint8_t(c.One<int64_t>({56, 57, 58, 60, 61, 0, 7})));
  c.Poke<uint16_t>(doing + 0x1A, uint16_t(c.Int(0, 30)));
  c.Poke<uint16_t>(doing + 0x22, uint16_t(c.Int(0, 60)));
  c.Poke<float>(ball + 4, c.One<float>({0.1f, 0.5f, 3.0f}));
  c.Poke<uint8_t>(ball + 0x80, uint8_t(c.Int(0, 1)));

  c.Poke<uint32_t>(Ask(c, pes_fn_140A48A30, main, side) + 0x78, uint32_t(c.One<int64_t>({man, side * 11 + c.Int(0, 10), 255})));
  for (int t = 0; t < 2; ++t)
    for (int k = 0; k < 11; ++k) {
      const uint64_t entry = analysis + 0x24840 + 8 * (t * 11 + k);
      c.Poke<int32_t>(entry, int32_t(c.One<int64_t>({t * 11 + k, t * 11 + k, t * 11 + k, t == side ? man : t * 11, 255})));
      c.Poke<float>(entry + 4, c.Float(0.0f, 100.0f));
    }
  for (int t = 0; t < 2; ++t) {
    const uint64_t first = analysis + 0x24840 + 8 * (t * 11);
    if (t == side && c.Chance(0.7)) c.Poke<int32_t>(first, int32_t(man));
  }
  for (int i = 0; i < 8; ++i) c.Poke<uint32_t>(analysis + 0x253C4 + 4 * i, c.Chance(0.8) ? 0u : uint32_t(c.Int(0, 0x3FFFFF)));
  c.Poke<uint32_t>(Think(c, man) + 0x20, uint32_t(c.Int(0, 1)));
  Place(c, Think(c, man) + 0x1414, bx, bz, 10.0f);
  c.Call(asked, man);
}

// --- Functions the match does call, each at its own call with the world moved about it. ---

MADE_UP_AT(1406087A0, 1406087A0) { Shake(c); c.CallAsGiven(); }  // chance_who_search
MADE_UP_AT(140608AC0, 140608AC0) { Shake(c); c.CallAsGiven(); }  // chance_who_search
MADE_UP_AT(140609350, 140609350) { Shake(c); c.CallAsGiven(); }  // chance_who_search
MADE_UP_AT(140609E60, 140609E60) { Shake(c); c.CallAsGiven(); }  // chance_who_search
MADE_UP_AT(1406046B0, 1406046B0) { Shake(c); c.CallAsGiven(); }  // chance_who_search
MADE_UP_AT(140604490, 140604490) { Shake(c); c.CallAsGiven(); }  // chance_who_search
MADE_UP_AT(140609B40, 140609B40) { Shake(c); c.CallAsGiven(); }  // chance_who_search
MADE_UP_AT(14060A100, 14060A100) { Shake(c); c.CallAsGiven(); }  // chance_who_search
MADE_UP_AT(140608570, 140608570) { Shake(c); c.CallAsGiven(); }  // chance_who_search
MADE_UP_AT(1405AAF00, 1405AAF00) { Shake(c); c.CallAsGiven(); }  // chance_who_search
MADE_UP_AT(1405A5400, 1405A5400) { Shake(c); c.CallAsGiven(); }  // chance_who_search
MADE_UP_AT(1405A0D20, 1405A0D20) { Shake(c); c.CallAsGiven(); }  // chance_who_search
MADE_UP_AT(1405A5B20, 1405A5B20) { Shake(c); c.CallAsGiven(); }  // chance_who_search
MADE_UP_AT(140594470, 140594470) { Shake(c); c.CallAsGiven(); }  // spot_contest
MADE_UP_AT(1409F5840, 1409F5840) { Shake(c); c.CallAsGiven(); }  // restart_stand
MADE_UP_AT(140615090, 140615090) { Shake(c); c.CallAsGiven(); }  // diagonal_run
MADE_UP_AT(140614290, 140614290) { Shake(c); c.CallAsGiven(); }  // diagonal_run
MADE_UP_AT(140612CF0, 140612CF0) { Shake(c); c.CallAsGiven(); }  // diagonal_run
MADE_UP_AT(140613910, 140613910) { Shake(c); c.CallAsGiven(); }  // diagonal_run
MADE_UP_AT(140615180, 140615180) { Shake(c); c.CallAsGiven(); }  // diagonal_run
MADE_UP_AT(1406138B0, 1406138B0) { Shake(c); c.CallAsGiven(); }  // diagonal_run
MADE_UP_AT(140612D70, 140612D70) { Shake(c); c.CallAsGiven(); }  // diagonal_run
MADE_UP_AT(1406962C0, 1406962C0) { Shake(c); c.CallAsGiven(); }  // diagonal_run
MADE_UP_AT(140695D60, 140695D60) { Shake(c); c.CallAsGiven(); }  // diagonal_run
MADE_UP_AT(140605570, 140605570) { Shake(c); c.CallAsGiven(); }  // wide_ball_way
MADE_UP_AT(14059ED10, 14059ED10) { Shake(c); c.CallAsGiven(); }  // chance_worth
MADE_UP_AT(140603D00, 140603D00) { Shake(c); c.CallAsGiven(); }  // chance_worth
MADE_UP_AT(14060A750, 14060A750) { Shake(c); c.CallAsGiven(); }  // chance_worth
MADE_UP_AT(14059DC20, 14059DC20) { Shake(c); c.CallAsGiven(); }  // chance_worth
MADE_UP_AT(140605180, 140605180) { Shake(c); c.CallAsGiven(); }  // chance_run
MADE_UP_AT(14059F9B0, 14059F9B0) { Shake(c); c.CallAsGiven(); }  // chance_run
MADE_UP_AT(140603830, 140603830) { Shake(c); c.CallAsGiven(); }  // far_side_run
// Men with every skill, and the skills' tables speaking in all their rows.
MADE_UP_AT(140601110, 140601110) {  // runs
  Shake(c);
  const uint64_t table = c.Arg(1);
  const int64_t side = int32_t(c.Arg(3));
  const uint64_t of_side = Ask(c, pes_fn_140A489D0, c.Main(), side);
  for (int n = 0; n < 11; ++n) {
    const uint64_t record = Ask(c, pes_fn_141B59E20, Ask(c, pes_fn_140A3AF90, of_side, side * 11 + n));
    if (c.Chance(0.5)) c.Poke<uint64_t>(record + 0x48, ~uint64_t{0});
    for (int k = 0; k < 20; ++k) c.Poke<float>(table + 0x1FC + 0x2C * c.Int(0, 125) + 4 * n, -1.0f);
  }
  for (int skill = 0; skill < 41; ++skill) {
    const uint64_t says = pes::At<uint64_t>(0x1436F2110 + 8 * skill);
    if (says != 0) c.Poke<float>(says + 4 * c.Int(18, 125), c.One<float>({0.0f, 0.5f, 2.0f}));
  }
  c.CallAsGiven();
}
MADE_UP_AT(140A63680, 140A63680) { Shake(c); c.CallAsGiven(); }  // runs
MADE_UP_AT(140697050, 140697050) { Shake(c); c.CallAsGiven(); }  // run_facing
MADE_UP_AT(14063BF40, 14063BF40) { Shake(c); c.CallAsGiven(); }  // record_list
MADE_UP_AT(1409F5530, 1409F5530) { Shake(c); c.CallAsGiven(); }  // stand_place
MADE_UP_AT(140643A30, 140643A30) { Shake(c); c.CallAsGiven(); }  // run_searches
MADE_UP_AT(140642D00, 140642D00) { Shake(c); c.CallAsGiven(); }  // run_searches
MADE_UP_AT(1406431E0, 1406431E0) { Shake(c); c.CallAsGiven(); }  // run_searches
MADE_UP_AT(140645BA0, 140645BA0) { Shake(c); c.CallAsGiven(); }  // run_searches
MADE_UP_AT(140643F50, 140643F50) { Shake(c); c.CallAsGiven(); }  // run_searches
MADE_UP_AT(1405A8290, 1405A8290) { Shake(c); c.CallAsGiven(); }  // run_searches
MADE_UP_AT(1406718F0, 1406718F0) { Shake(c); c.CallAsGiven(); }  // chance_way
MADE_UP_AT(140673AD0, 140673AD0) { Shake(c); c.CallAsGiven(); }  // chance_way
MADE_UP_AT(1405938A0, 1405938A0) { Shake(c); c.CallAsGiven(); }  // counter_may
MADE_UP_AT(140593430, 140593430) { Shake(c); c.CallAsGiven(); }  // counter_may
MADE_UP_AT(140593BD0, 140593BD0) { Shake(c); c.CallAsGiven(); }  // counter_may
MADE_UP_AT(140644210, 140644210) { Shake(c); c.CallAsGiven(); }  // cross_men
MADE_UP_AT(140642810, 140642810) { Shake(c); c.CallAsGiven(); }  // cross_men
MADE_UP_AT(140644320, 140644320) { Shake(c); c.CallAsGiven(); }  // cross_men
MADE_UP_AT(1405A7BE0, 1405A7BE0) { Shake(c); c.CallAsGiven(); }  // cross_men
MADE_UP_AT(1405A7FE0, 1405A7FE0) { Shake(c); c.CallAsGiven(); }  // cross_men
MADE_UP_AT(140596240, 140596240) { Shake(c); c.CallAsGiven(); }  // cross_men
MADE_UP_AT(140596C30, 140596C30) { Shake(c); c.CallAsGiven(); }  // cross_men
MADE_UP_AT(140617A10, 140617A10) { Shake(c); c.CallAsGiven(); }  // cross_men
MADE_UP_AT(1405A9430, 1405A9430) { Shake(c); c.CallAsGiven(); }  // partner_alongside
MADE_UP_AT(140A64260, 140A64260) { Shake(c); c.CallAsGiven(); }  // singled_out
MADE_UP_AT(140581D40, 140581D40) { Shake(c); c.CallAsGiven(); }  // ball_meeting
MADE_UP_AT(14069A500, 14069A500) { Shake(c); c.CallAsGiven(); }  // receiver_room
MADE_UP_AT(140922590, 140922590) { Shake(c); c.CallAsGiven(); }  // restart_walk
MADE_UP_AT(140927AB0, 140927AB0) { Shake(c); c.CallAsGiven(); }  // restart_walk
MADE_UP_AT(140929610, 140929610) { Shake(c); c.CallAsGiven(); }  // restart_walk
MADE_UP_AT(14212CC20, 14212CC20) { Shake(c); c.CallAsGiven(); }  // feint_past
MADE_UP_AT(14060A0B0, 14060A0B0) { Shake(c); c.CallAsGiven(); }  // small_asks
MADE_UP_AT(140611BD0, 140611BD0) { Shake(c); c.CallAsGiven(); }  // small_asks
MADE_UP_AT(14061E7C0, 14061E7C0) { Shake(c); c.CallAsGiven(); }  // small_asks
MADE_UP_AT(14062AEC0, 14062AEC0) { Shake(c); c.CallAsGiven(); }  // small_asks
MADE_UP_AT(1405276C0, 1405276C0) { Shake(c); c.CallAsGiven(); }  // way_cut
MADE_UP_AT(14059BA60, 14059BA60) { Shake(c); c.CallAsGiven(); }  // chance_main
MADE_UP_AT(140A4D660, 140A4D660) { Shake(c); c.CallAsGiven(); }  // long_ball_loose
MADE_UP_AT(14210E880, 14210E880) { Shake(c); c.CallAsGiven(); }  // thought_command

// --- A man's plan drifted with the ball out wide: (what the manager handed out, the plan, which of its places). ---

MADE_UP_AT(14062C5A0, 1406315B0) {
  const uint64_t context = c.Arg(2), main = c.Main();
  const int64_t side = pes::At<uint32_t>(context + 0x10) != 0, slot = c.Int(0, 10);
  const uint64_t plan = c.Room(0x40, 0), team = Ask(c, pes_fn_140A48A30, main, side);
  const uint64_t analysis = pes::At<uint64_t>(pes::At<uint64_t>(context) + 0x18);
  const float way = float(pes::At<int8_t>(team + 0x254));
  c.Poke<int32_t>(plan, int32_t(slot));
  const float ax = c.Float(-50.0f, 30.0f), az = c.One<float>({-1.0f, 1.0f}) * c.Float(5.0f, 30.0f);
  Place(c, plan + 0x4, ax, az, 1.0f);
  for (int which = 0; which < 3; ++which) Place(c, plan + 0x1C + 12 * which, ax, az, 15.0f);
  c.Poke<uint8_t>(plan + 0x36, uint8_t(c.Chance(0.9)));
  const int64_t note = c.Int(0, 1), mark = c.One<int64_t>({0, 0, 1, 2, 3});
  c.Poke<int32_t>(team + 0x87D0 + 8 * slot, int32_t(note));
  c.Poke<uint8_t>(team + 0x87D4 + 8 * slot, uint8_t(mark));
  c.Poke<uint8_t>(team + 0x8768 + 20 * note, uint8_t(c.One<int64_t>({mark + 1, mark + 1, 5})));
  Place(c, analysis + 0x2482C, way * ax, way * c.One<float>({az, -az, 3.0f}), c.One<float>({1.0f, 12.0f}));
  const float held_x = way * ax + c.Float(-8.0f, 8.0f), held_z = way * az + c.Float(-8.0f, 8.0f);
  Place(c, Think(c, side * 11 + slot) + 0x12B0, held_x, held_z, 0.0f);
  Place(c, Body(c, side * 11 + slot) + 0x55C, held_x, held_z, c.One<float>({0.0f, 4.0f, 15.0f}));
  c.Call(context, plan, c.Int(0, 2));
}

// --- Can he reach the ball by the goal line: (the man's context, man, how far ahead, where the tick goes; flag out, kind). ---

MADE_UP_AT(140590C90, 140970E40) {
  const uint64_t context = c.Arg(1), main = c.Main();
  const int64_t man = c.Int(0, 21);
  const uint64_t tick = c.Room(8), flag = c.Room(8);
  const uint64_t ball_at = Ask(c, pes_fn_140A57800, pes::At<uint64_t>(main + 0x40));
  const float bx = pes::At<float>(ball_at), bz = pes::At<float>(ball_at + 8);
  Place(c, Body(c, man) + 0x55C, bx, bz, c.One<float>({0.3f, 2.0f, 8.0f}));
  c.Poke<float>(pes::At<uint64_t>(main + 0x2AA8), c.One<float>({52.5f, std::fabs(bx), std::fabs(bx) + 2.0f}));
  c.Call(context, man, c.Float(-2.0f, 20.0f), tick, flag, c.Int(0, 1));
}

// --- The records' walks with nothing in the list. (out, first, last, function) ---

MADE_UP(14063BFD0) {
  const uint64_t out = c.Room(0x28), record = c.Room(24), function = c.Room(0x28, 0);
  c.Poke<uint64_t>(function + 0x20, uint64_t(c.Int(0, 1000)));
  c.Call(out, record, record, function);
}

// --- Small questions that no match reached, each where the objects it needs are at hand. ---

// (place out, match AI, man, bearing, whether the whole way): where at goal he would put it.
MADE_UP_AT(14058EEE0, 140970E40) {
  const uint64_t query = c.Arg(1), main = c.Main();
  const uint64_t match_ai = pes::At<uint64_t>(query + 0x38);
  const int64_t man = c.Int(0, 21);
  const uint64_t out = c.Room(16), bearing = c.Room(8, 0);
  c.Poke<float>(bearing, c.One<float>({c.Float(0.0f, 360.0f), c.Float(-200.0f, 500.0f), NAN}));
  const uint64_t pitch = pes::At<uint64_t>(main + 0x2AA8);
  const float end = pes::At<float>(pitch);
  Place(c, Body(c, man) + 0x55C, c.One<float>({-1.0f, 1.0f}) * c.Float(end - 30.0f, end), 0.0f, c.One<float>({1.0f, 8.0f, 25.0f}));
  c.Poke<uint8_t>(Ask(c, pes_fn_14124DAD0, Think(c, man)) + 0x31, uint8_t(c.Int(40, 99)));
  c.Call(out, match_ai, man, bearing, c.Int(0, 1));
}

// (unused, who): is he near enough to the middle to touch it in.
MADE_UP_AT(140591210, 140970E40) {
  const uint64_t query = c.Arg(1), main = c.Main();
  const int64_t man = c.Int(0, 21);
  const uint64_t who = c.Room(8, 0);
  c.Poke<uint32_t>(who, uint32_t(man));
  const float wide = pes::At<float>(pes::At<uint64_t>(main + 0x2AA8) + 8);
  c.Poke<float>(Body(c, man) + 0x564, c.One<float>({c.Float(-30.0f, 30.0f), wide, wide - 1.0f, NAN}));
  c.Poke<uint8_t>(Ask(c, pes_fn_14124DAD0, Think(c, man)) + 0x31, uint8_t(c.Int(0, 99)));
  c.Call(query, who);
}

// (object, record): a value eased towards its target.
MADE_UP_AT(1405EFBD0, 1405FBCB0) {
  const uint64_t object = c.Arg(1), record = c.Arg(2);
  const uint64_t settings = pes::At<uint64_t>(object + 0x28), figures = pes::At<uint64_t>(object + 0xF0);
  c.Poke<uint8_t>(object + 0x10C, uint8_t(c.Chance(0.15)));
  c.Poke<uint32_t>(settings + 0x116C, uint32_t(c.One<int64_t>({1, 1, 0, 2})));
  c.Poke<uint32_t>(settings + 0x11D4, uint32_t(c.Int(0, 1)));
  c.Poke<float>(record + 0x7B28, c.One<float>({c.Float(-100.0f, 100.0f), 0.0f, NAN}));
  c.Poke<float>(record + 0x7B14, c.Float(-100.0f, 100.0f));
  c.Poke<float>(record + 0x7B10, c.Float(-100.0f, 100.0f));
  c.Poke<float>(figures + 0x30, c.One<float>({0.0f, 0.5f, 5.0f, 200.0f}));
  c.Poke<float>(figures + 0x26C, c.One<float>({0.0f, 1.0f, 50.0f}));
  c.Call(object, record);
}

// (what is asked, kind, flag, third, fifth, sixth): the kinds that ask nothing further.
MADE_UP(140600A80) {
  const uint64_t self = c.Room(0x400, 0);
  c.Call(self, c.One<int64_t>({-1, 0, 7, 8, 100}), c.Int(0, 1), c.Room(16, 0), c.Room(16, 0), c.Room(16, 0));
}

// (what the goal getters are handed, their orders, the man on the ball).
MADE_UP_AT(14061EF90, 14061F110) {
  const uint64_t orders = c.Arg(2), context = c.Arg(3);
  const int64_t man = c.One<int64_t>({c.Int(0, 21), c.Int(0, 21), 255});
  const int64_t side = pes::At<int32_t>(context + 0x18);
  const uint64_t team = Ask(c, pes_fn_140A48A30, c.Main(), side);
  for (int k = 0; k < 11; ++k) {
    c.Poke<int32_t>(team + 0x8828 + 8 * k, int32_t(c.One<int64_t>({2, 2, 0, 1})));
    c.Poke<int32_t>(pes::At<uint64_t>(context + 8) + 0xA2A0 + 4 * k, int32_t(c.One<int64_t>({0, 0, 42})));
  }
  if (man <= 21) Busy(c, man);
  if (man <= 21 && c.Chance(0.4)) c.Poke<uint8_t>(Doing(c, man) + 0x1, uint8_t(0x21));
  c.Call(context, orders, man);
}

// (object {match AI, side +0x10}, the man's description {his number in the team, how far forward at +4}, flag).
MADE_UP_AT(14062D350, 1406315B0) {
  const uint64_t context = c.Arg(2), main = c.Main();
  const uint64_t match_ai = pes::At<uint64_t>(context), analysis = pes::At<uint64_t>(match_ai + 0x18);
  const int64_t side = c.Int(0, 1), row = c.Int(0, 10);
  const uint64_t object = c.Room(0x20, 0), about = c.Room(0x10, 0), team = Ask(c, pes_fn_140A48A30, main, side);
  c.Poke<uint64_t>(object, match_ai);
  c.Poke<int32_t>(object + 0x10, int32_t(side));
  c.Poke<int32_t>(about, int32_t(row));
  c.Poke<float>(about + 4, c.One<float>({c.Float(-1.0f, 1.0f), 0.0f, NAN}));
  c.Poke<float>(analysis + 0x2482C, c.Float(-52.0f, 52.0f));
  for (int f = 0; f < 3; ++f) c.Poke<float>(analysis + 0x38 + 20 * side + 4 * f, c.Float(-52.0f, 52.0f));
  for (int k = 0; k < 11; ++k) {
    c.Poke<int32_t>(team + 0x87D0 + 8 * k, int32_t(c.One<int64_t>({0, 1, 1, 2, 3})));
    c.Poke<int32_t>(team + 0x4C00 + 4 * k, int32_t(c.Chance(0.6)));
    if (c.Chance(0.5)) c.Poke<float>(Body(c, side * 11 + k) + 0x55C, c.Float(-52.0f, 52.0f));
  }
  c.Call(object, about, c.Int(0, 1));
}

// (object, second): 0x14062EDC0's figure, scaled.
MADE_UP_AT(14062FE00, 1406315B0) {
  const uint64_t object = c.Arg(2), at = c.Room(16, 0);
  Place(c, at, 0.0f, 0.0f, c.One<float>({5.0f, 30.0f, 55.0f}));
  c.Call(object, at);
}

// (who asks {match AI, side}, the question, which of its places, man).
MADE_UP_AT(140630040, 1406315B0) {
  const uint64_t marker = c.Arg(2);
  const uint64_t asked = MarkQuestion(c, marker);
  c.Call(marker, asked, c.Int(0, 1), c.Int(0, 22));
}

// (who counts, man, event, tally): one more if nobody of the side is on it.
MADE_UP_AT(140923CF0, 140602060) {
  const int64_t man = c.Int(0, 21), side = man >= 11;
  const uint64_t event = c.Room(16, 0), tally = c.Room(0x600, 0);
  c.Poke<uint8_t>(event, uint8_t(c.One<int64_t>({0x10, 0x90, 0x11, 0x00, 0xF8, 0xFF})));
  const uint64_t team = Ask(c, pes_fn_140A48A30, c.Main(), side);
  const bool somebody = c.Chance(0.4);
  for (int k = 0; k < 11; ++k) c.Poke<int32_t>(team + 0xA2A0 + 4 * k, int32_t(somebody && c.Chance(0.2) ? 0x2D : 0));
  c.Call(uint64_t{0}, man, event, tally);
}

// (order out, the man's question): the ball sent on.
MADE_UP_AT(1409D8AB0, 140970E40) {
  const uint64_t query = c.Arg(1);
  c.Call(c.Room(0x200, 0), query);
}

// (record): the id behind a made name.
MADE_UP(140A6A200) {
  const uint64_t record = c.Room(0x200, 0);
  c.Poke<int32_t>(record + 0x10, int32_t(c.One<int64_t>({0, 5, 10, 11, -1})));
  c.Poke<int32_t>(record + 0x14, int32_t(c.Int(0, 3)));
  c.Poke<int32_t>(record + 0x164, int32_t(c.Int(0, 2)));
  for (uint64_t at = 0x18; at < 0x104; at += 4) c.Poke<uint32_t>(record + at, uint32_t(c.Int(0, 40)));
  c.Poke<uint32_t>(record + 0x108, uint32_t(c.Int(0, 40)));
  c.Call(record);
}

// (the match's teams, place out, which): where a man stands at a stoppage.
MADE_UP_AT(140A6A660, 140602060) { c.Call(pes::At<uint64_t>(c.Main() + 0x310), c.Room(16), c.One<int64_t>({0, 1, 5, 10, 11, 12, 21, 22, 23})); }

// (?, context, from, point, man).
MADE_UP_AT(14211FBF0, 142121920) {
  const uint64_t context = c.Arg(3);
  const int64_t man = c.Int(0, 21);
  const uint64_t point = c.Room(16, 0);
  const uint64_t body = pes::At<uint64_t>(context + 0x20);
  Place(c, point, pes::At<float>(body + 0x40), pes::At<float>(body + 0x48), 25.0f);
  c.Poke<uint32_t>(pes::At<uint64_t>(context + 0x38) + 0xA0, uint32_t(c.One<int64_t>({0, 1, 2, 3})));
  c.Poke<uint8_t>(body + 0x6C, uint8_t(c.Chance(0.85)));
  c.Poke<uint32_t>(pes::At<uint64_t>(context + 0x28) + 0xB38, uint32_t(c.Int(0, 0xFFFFFF)));
  c.Poke<float>(body + 0x38, c.Float(0.0f, 360.0f));
  c.Call(uint64_t{0}, context, body + 0x40, point, man);
}

// (the thought, team-mate, second list).
MADE_UP_AT(142124CC0, 14212A700) {
  const uint64_t thought = c.Arg(3);
  const uint64_t man = pes::At<uint64_t>(thought);
  c.Poke<float>(man + 0x10, c.Float(0.0f, 360.0f));
  const uint64_t spot = pes::At<uint64_t>(thought + 0x20) + 0x40;
  Place(c, spot, pes::At<float>(spot), pes::At<float>(spot + 8), 12.0f);
  c.Call(thought, c.One<int64_t>({c.Int(0, 21), c.Int(0, 21), 22}), c.Int(0, 1));
}

// --- The sort of records of 24 bytes: by runs of 32, then merged to a buffer and back. ---

namespace {

uint64_t Records(pes::made_up::Case& c, int64_t n) {
  const uint64_t at = c.Room(24 * (n + 1));
  for (int64_t i = 0; i < n; ++i) c.Poke<float>(at + 24 * i + 4, float(c.Int(0, 20)));
  return at;
}

}  // namespace

// (first, last, count, holder {+0x20: the buffer}, order).
MADE_UP(14063B1F0) {
  const int64_t n = c.One<int64_t>({0, 1, 31, 32, 33, 64, 65, 130, c.Int(0, 200)});
  const uint64_t first = Records(c, n), data = c.Room(24 * 512), buffer = c.Room(32, 0), holder = c.Room(0x40, 0), order = c.Room(16, 0);
  c.Poke<uint64_t>(buffer, data);
  c.Poke<uint64_t>(buffer + 8, data);
  c.Poke<uint64_t>(buffer + 16, data + 24 * 512);
  c.Poke<uint64_t>(holder + 0x20, buffer);
  c.Poke<uint64_t>(order, 0x140602040);
  c.Call(first, first + 24 * n, n, holder, order);
}

// (out, first, last, function): a walk with a copy, over nothing.
MADE_UP(14063C0F0) {
  const uint64_t out = c.Room(0x28), record = c.Room(24), function = c.Room(0x28, 0);
  c.Poke<uint64_t>(function + 0x20, uint64_t(c.Int(0, 1000)));
  c.Call(out, record, record, function);
}

// --- Orders. ---

// (object, on): two parts of it switched on or off; each part's slot is a function that only answers.
MADE_UP(1406FA9F0) {
  const uint64_t object = c.Room(0xA10, 0), holder = c.Room(0x120, 0), set = c.Room(0x100, 0);
  c.Poke<uint64_t>(object + 0xA08, holder);
  c.Poke<uint64_t>(holder + 0x118, set);
  for (int which = 3; which <= 4; ++which) {
    const uint64_t part = c.Room(0x100, 0), slots = c.Room(0x40, 0);
    c.Poke<uint64_t>(set + 0xB0 + 8 * which, part);
    c.Poke<uint64_t>(part, slots);
    c.Poke<uint32_t>(part + 0x94, uint32_t(c.Int(0, 4)));
    c.Poke<uint64_t>(slots + 0x20, 0x1405082A0);
    c.Poke<uint64_t>(slots + 0x28, 0x140508280);
  }
  c.Call(object, c.Int(0, 1));
}

// (levels, list out, list of numbers, least): the numbers whose level is high enough.
MADE_UP(140A781E0) {
  const uint64_t levels = c.Room(0x8010, 0), to = c.Room(0x120, 0), from = c.Room(0x120, 0), more = c.Room(2 * 128, 0);
  const int64_t n = c.One<int64_t>({0, 1, 60, 128, 129, c.Int(0, 200)});
  c.Poke<uint32_t>(from + 0x100, uint32_t(n));
  if (n > 128) {
    c.Poke<uint64_t>(from + 0x108, more);
    c.Poke<uint64_t>(from + 0x110, more + 2 * uint64_t(n - 128));
  }
  for (int64_t i = 0; i < n; ++i) {
    const uint16_t number = uint16_t(c.Int(0, 400));
    c.Poke<uint16_t>(i < 128 ? from + 2 * i : more + 2 * (i - 128), number);
    c.Poke<uint8_t>(levels + 0x10 + number, uint8_t(c.One<int64_t>({0xFF, 0, 50, 99, 100, 101})));
  }
  c.Call(levels, to, from, c.One<int64_t>({0, 50, 100, 101, 255}));
}

// (record out, the man's handle, what was asked).
MADE_UP_AT(14210ECA0, 14210E880) {
  const uint64_t handle = c.Arg(2);  // a man's real handle: its first word leads to his number
  const int64_t man = pes::At<uint32_t>(pes::At<uint64_t>(handle));
  if (man < 0 || man > 21) return;
  const uint64_t record = c.Room(0x80, 0), asked = c.Room(16);
  c.Poke<uint32_t>(asked, uint32_t(c.Int(0, 80)));
  Busy(c, man);
  c.Call(record, handle, asked);
}

// The requests, each to the actions object of the man whose question is at hand. (object, a, b, point[, number])
MADE_UP_AT(1406B4470, 140970E40) {
  const uint64_t actions = pes::At<uint64_t>(c.Arg(1) + 0x40), man = c.Room(0x40, 0), about = c.Room(0x40, 0), point = c.Room(16);
  c.Call(actions, man, about, point);
}
MADE_UP_AT(1406B44F0, 140970E40) {
  const uint64_t actions = pes::At<uint64_t>(c.Arg(1) + 0x40), man = c.Room(0x40, 0), about = c.Room(0x40, 0), point = c.Room(16), number = c.Room(8);
  c.Call(actions, man, about, point, number);
}

// (to, what {an object whose slots answer an id, a flag and a value}, extra): what is asked of a handler, passed on. The slots are functions of PES's
// that only answer: a man's point (an address inside the object) and two counts of ticks.
MADE_UP_AT(1406BA6C0, 140970E40) {
  const uint64_t to = c.Room(0x400, 0), what = c.Room(0x4000, 0xFF), slots = c.Room(0x40, 0);
  // The motion tables handed along: an id past their end (the object's bytes are all ones) takes the record at +8, which is empty.
  const uint64_t tables = c.Room(16, 0), record = c.Room(912, 0);
  c.Poke<uint64_t>(tables + 8, record);
  c.Poke<uint64_t>(what, slots);
  c.Poke<uint64_t>(slots + 0x18, 0x140A76240);
  c.Poke<uint64_t>(slots + 0x30, 0x1405082A0);
  c.Poke<uint64_t>(slots + 0x38, 0x140508280);
  c.Call(to, what, tables);
}
