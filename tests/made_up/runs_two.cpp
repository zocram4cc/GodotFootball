// What ends a run, support, the second line, who centres: cases for functions of that group no match reaches.
#include <cmath>
#include <cstring>
#include <limits>

#include "made_up.hpp"

void pes_fn_140A57800(PesState& s);
void pes_fn_140A3E190(PesState& s);
void pes_fn_140A3E880(PesState& s);
void pes_fn_140A48910(PesState& s);
void pes_fn_14063BD70(PesState& s);
void pes_fn_140A489D0(PesState& s);
void pes_fn_140A3AF90(PesState& s);
void pes_fn_141B59E20(PesState& s);

using pes::made_up::Case;
using pes::At;

namespace {

constexpr uint64_t kMainMatch = 0x270, kMatchPlay = 0x116C, kMatchRestart = 0x1554, kMatchTaker = 0x173C;

const float kNan = std::numeric_limits<float>::quiet_NaN();
// One of a test's limits and its neighbours, or no number at all.
float Edge(Case& c, std::initializer_list<float> limits) {
  if (c.Chance(0.08)) return kNan;
  const float at = c.One(limits);
  return c.Chance(0.5) ? at : std::nextafter(at, c.Chance(0.5) ? 1e9f : -1e9f);
}
// PES's function at `address`, asked from a case for where an object lies.
template <typename... A>
uint64_t Where(Case& c, void (*function)(PesState&), A... arguments) {
  return pes::Call<uint64_t>(c.s, function, arguments...);
}

}  // namespace

// (record, what, a, b, c): the record made ready.
MADE_UP(140600D30) { c.Call(c.Room(0x48), c.Int(0, 40), c.Room(8), c.Room(8), c.Room(8)); }
// (126 words, which): the word, 0 past the last.
MADE_UP(140600E30) { c.Call(c.Room(126 * 4 + 16), c.One<int>({0, 1, 124, 125, 126, 127, -1, 1000})); }
// (the record): is it due. A switch, two times and two counts.
MADE_UP(140699750) {
  const uint64_t record = c.Room(0x190, 0);
  c.Poke(record + 0x16C, uint32_t(c.Int(0, 3)));
  c.Poke(record + 0x170, c.One<float>({0.0f, 1.0f, 2.0f})), c.Poke(record + 0x184, c.One<float>({0.0f, 1.0f, 2.0f, 5.0f}));
  c.Poke(record + 0x178, int32_t(c.Int(-1, 3))), c.Poke(record + 0x17C, int32_t(c.Int(-1, 3)));
  c.Call(record);
}
// (the record, a kind): frames to wait; kinds 2, 5 and 3 only while the record is not off.
MADE_UP(142110700) {
  const uint64_t record = c.Room(0x80, 0);
  c.Poke(record + 0x78, int32_t(c.Chance(0.2)));
  c.Poke(record + 0x60, int32_t(c.Int(0, 100000)));
  c.Call(record, c.One<int>({0, 1, 2, 3, 4, 5, 6}));
}
// (-, a man, an event, the tally): a restart counted to its taker, from an event of kind 12, 13 or 14.
MADE_UP_AT(140923DB0, 140639100) {
  const uint64_t match = At<uint64_t>(c.Main() + kMainMatch);
  c.Poke(match + kMatchPlay, int32_t(c.One<int>({1, 2, 3})));
  c.Poke(match + kMatchRestart, int32_t(c.Int(0, 7)));
  c.Poke(match + kMatchTaker, uint32_t(c.One<int>({0, 5, 11, 21, 22, 255})));
  const uint64_t event = c.Room(8, 0);
  c.Poke(event, uint8_t(c.One<int>({11, 12, 13, 14, 15, 140, 141, 248, 255})));
  c.Call(c.Arg(2), c.Int(0, 21), event, c.Room(0x600, 0));
}
// (the asker: a side and the men already chosen): the defender to give up.
MADE_UP_AT(140521BB0, 140639100) {
  const uint64_t asker = c.Room(0x80, 0);
  c.Poke(asker + 8, int32_t(c.Int(0, 1)));
  c.Call(asker);
}

// The cases below wait for 140639100 (out, teams, a man), asked many times while the players think: its second argument is the teams.

// (an asker: [0] the teams; a man): the newest events of the ball decide; men of both sides and nobody.
MADE_UP_AT(14050D8C0, 140639100) {
  const uint64_t asker = c.Room(0x40, 0);
  c.Poke(asker, c.Arg(2));
  c.Call(asker, c.Int(0, 23));
}
// (an asker: [0] the teams, +0x10 its side; a man; a place whose z, at +8, may be narrowed).
MADE_UP_AT(140631420, 140639100) {
  const uint64_t asker = c.Room(0x40, 0), place = c.Room(16, 0);
  c.Poke(asker, c.Arg(2)), c.Poke(asker + 0x10, int32_t(c.Int(0, 1)));
  c.Poke(place + 8, c.Float(-34.0f, 34.0f));
  c.Call(asker, c.Int(0, 22), place);
}
// (a side, the teams): the man on the ball, or the one for it.
MADE_UP_AT(140632BC0, 140639100) { c.Call(c.Int(0, 1), c.Arg(2)); }
// (-, a side, out, out): the side's two deepest men.
MADE_UP_AT(14063FBC0, 140639100) { c.Call(c.Arg(2), c.Int(0, 1), c.Room(4), c.Room(4)); }
// (the teams, a man, his record of the match): only the man on the ball counts anything; two words at +0x650 and +0x65C.
MADE_UP_AT(140923B40, 140639100) { c.Call(c.Arg(2), c.Int(0, 21), c.Room(0x700, 0)); }
// (out, a record: +0 a goal with its end, 1 or -1, at +0x14; +0x20 angles with his at +0x38; a man): a corner of the goal, by post.
MADE_UP_AT(14211F930, 140639100) {
  const uint64_t record = c.Room(0x40, 0), goal = c.Room(0x40, 0), angles = c.Room(0x40, 0);
  c.Poke(record, goal), c.Poke(record + 0x20, angles);
  c.Poke(goal + 0x14, c.One<float>({1.0f, -1.0f}));
  c.Poke(angles + 0x38, c.One<float>({0.0f, 45.0f, 90.0f, 180.0f, 270.0f, 359.0f, c.Float(0.0f, 360.0f)}));
  c.Call(c.Room(16), record, c.Int(0, 22));
}
// (a side's record: its side at +0x10; that side's team): every place's order is reset, the role 0x36 taken away.
MADE_UP_AT(14052F460, 140639100) {
  const int side = int(c.Int(0, 1));
  const uint64_t record = c.Room(0x200, 0), team = c.Team(side);
  c.Poke(record + 0x10, int32_t(side));
  for (int place = 0; place < 11; ++place)
    if (c.Chance(0.3)) c.Poke(team + 0xA2A0 + 4 * place, uint32_t(0x36));
  c.Call(record, team);
}

// ---- Read off the callers' calls: real arguments of a running match where there are any. ----

// (a record of three numbers' worth of player object): 1 down to 0.915 as its value goes from 0.9166 to 1.0833.
MADE_UP(1406EAE00) {
  const uint64_t actor = c.Room(0xA10, 0), player = c.Room(0x100, 0), of = c.Room(0x100, 0);
  c.Poke(actor + 0xA08, player), c.Poke(player + 0xF0, of);
  c.Poke(of + 0xC0, Edge(c, {0.9165999889373779f, 1.083299994468689f, 0.0f, 1.0f, 2.0f}));
  c.Call(actor);
}
// (out, lengths {+0x28, +0x2C}, a bearing source, a frame {place, +0x14 bearing}).
MADE_UP(1405BC000) {
  const uint64_t out = c.Room(12, 0), lengths = c.Room(0x30, 0), source = c.Room(4), frame = c.Room(0x20, 0);
  c.Poke(lengths + 0x28, Edge(c, {0.0f, 5.0f})), c.Poke(lengths + 0x2C, Edge(c, {0.0f, -3.0f}));
  c.Poke(source, Edge(c, {0.0f, 180.0f, 360.0f, 500.0f, -90.0f})), c.Poke(frame + 0x14, Edge(c, {0.0f, 90.0f, 360.0f}));
  for (int axis = 0; axis < 3; ++axis) c.Poke(frame + 4 * axis, c.Float(-50.0f, 50.0f));
  c.Call(out, lengths, source, frame);
}
// (-, out): a point of the goal line by a counter, the ball's end, or the pad's buttons.
MADE_UP_AT(142134A40, 140639100) {
  const uint64_t counter = At<uint64_t>(c.Main() + 0x360), ball = At<uint64_t>(c.Main() + 0x40);
  c.Poke(counter, int32_t(c.One<int>({-1, -8, 0, 1, 2, 3, 4, 5, 6, 7, 13})));
  c.Poke(Where(c, pes_fn_140A57800, ball), Edge(c, {0.0f, -20.0f, 20.0f}));
  const uint64_t pad = c.Chance(0.25) ? 0 : c.Room(0xE580, 0);
  if (pad) c.Poke(pad + 0xE574, uint32_t(c.One<int>({0, 1, 0x100, 0x10000, 0x1000000, 0x10001, 0x1000100, 2})));
  c.Poke(c.Main() + 0x3B0, pad);
  c.Call(uint64_t{0}, c.Room(12, 0));
}
// (-, teams, the first man, a man, the ball, a target, frames, a flag out, keep the width)
MADE_UP_AT(142118700, 140639100) {
  const uint64_t teams = c.Arg(2), ball = At<uint64_t>(c.Main() + 0x40);
  const int man = int(c.Int(0, 21)), other = int(c.Int(0, 21));
  const uint64_t record = c.Room(0x100, 0), first = c.Room(4, 0), target = c.Room(12, 0), flag = c.Room(1), body = c.Motion(man);
  c.Poke(first, uint32_t(other));
  const float x = c.Float(-40.0f, 40.0f), z = c.Float(-25.0f, 25.0f);
  c.Poke(ball + 0x40, x), c.Poke(ball + 0x44, 0.0f), c.Poke(ball + 0x48, z);
  const float tx = x + c.One<float>({0.0f, 0.1f, 1.0f, 5.0f, 20.0f}), tz = z + c.One<float>({0.0f, 0.2f, 3.0f, -10.0f});
  c.Poke(target, tx), c.Poke(target + 4, 0.0f), c.Poke(target + 8, tz);
  // The opponent on, beside or behind the stretch from the ball to the target.
  const float along = c.One<float>({-0.5f, 0.0f, 0.3f, 0.7f, 1.0f, 1.3f, 2.0f, 4.0f}), aside = c.One<float>({0.0f, 0.5f, 1.4f, 2.0f, 6.0f, 40.0f});
  c.Poke(body + 0x55C, x + (tx - x) * along + aside), c.Poke(body + 0x564, z + (tz - z) * along + (c.Chance(0.5) ? aside : -aside));
  c.Poke(body + 0x574, c.Float(-0.1f, 0.1f)), c.Poke(body + 0x57C, c.Float(-0.1f, 0.1f));
  c.Poke(body + 0x5D0, uint32_t(c.One<int>({0, 50, 51, 52, 53})));
  if (c.Chance(0.05)) c.Poke(body + 0x55C, kNan);
  c.Poke(record + 0xE0, c.Float(0.0f, 360.0f)), c.Poke(record + 0xEC, Edge(c, {0.0f, 2.0f, 10.0f, 30.0f}));
  c.Poke(record + 0xF0, Edge(c, {0.0f, 1.0f, 2.0f})), c.Poke(record + 0xF4, Edge(c, {0.0f, 50.0f, 225.0f, 1000.0f}));
  c.Call(record, teams, first, uint32_t(c.Int(0, 100)), uint32_t(man), ball, target, uint32_t(c.One<int>({0, 1, 10, 60, 200})), flag, uint8_t(c.Int(0, 1)));
}
// (an asker {[0] teams, +0x10 side}, spots {+0x1C, 12 bytes each}, holders {+0x14}, a man, which spot)
MADE_UP_AT(140630BA0, 140639100) {
  const uint64_t teams = c.Arg(2), asker = c.Room(0x40, 0), spots = c.Room(0x100, 0), holders = c.Room(0x100, 0);
  const int side = int(c.Int(0, 1)), index = int(c.Int(0, 5)), man = int(c.Int(0, 23));
  c.Poke(asker, teams), c.Poke(asker + 0x10, int32_t(side));
  const uint64_t team = c.Team(side), analysis = At<uint64_t>(teams + 0x18), pitch = At<uint64_t>(c.Main() + 0x2AA8);
  c.Poke(team + 0x87D0 + 8 * (man <= 21 ? man % 11 : 0), int32_t(c.Chance(0.15)));
  c.Poke(team + 0x8769, uint8_t(c.One<int>({0, 3, 4, 200})));
  c.Poke(analysis + 0x2482C, Edge(c, {5.0f - At<float>(pitch + 0x18), -(5.0f - At<float>(pitch + 0x18)), 0.0f, 50.0f, -50.0f}));
  c.Poke(analysis + 0x24834, Edge(c, {At<float>(pitch + 0x1C), -At<float>(pitch + 0x1C), 0.0f, 33.0f}));
  const float width = At<float>(pitch + 0x1C) + 2.0f;
  c.Poke(spots + 0x1C + 12 * index, Edge(c, {0.0f, -10.0f, 20.0f, -30.0f}));
  c.Poke(spots + 0x1C + 12 * index + 8, Edge(c, {width, -width, width + 1.2f, 0.0f, 33.0f}));
  c.Poke(holders + 0x14 + 4 * index, uint32_t(c.Chance(0.4) ? man % 11 : int(c.Int(0, 11))));
  c.Call(asker, spots, holders, uint32_t(man), int32_t(index));
}
// (a record, a team, a man): as 0x140634470 asks it.
MADE_UP_AT(140632AE0, 140634470) {
  const uint64_t record = c.Arg(2), team = c.Arg(3);
  const uint32_t third = At<uint32_t>(c.Arg(1));
  c.Poke(team + 0xB716, uint8_t(c.Int(0, 1)));
  c.Call(record, team, c.Chance(0.7) ? third : uint32_t(c.Int(0, 22)));
}
// (a record {+0x3B8 -> teams}, a request {man, +0x14 kind, +0x3C second kind}): has what is asked for just happened?
MADE_UP_AT(14050DD10, 14050B490) {
  const uint64_t owner = c.Arg(1), record = At<uint64_t>(owner + 0x3B8), request = owner + 0x14;
  c.Poke(request, int32_t(c.Int(0, 22)));
  c.Poke(request + 0x14, int32_t(c.One<int>({0, 1, 2, 2, 2, 3})));
  c.Poke(request + 0x3C, int32_t(c.Int(1, 3)));
  const uint64_t events = At<uint64_t>(At<uint64_t>(record) + 0xE0);
  const uint64_t event = Where(c, pes_fn_140A3E190, events, 0);
  const uint32_t clock = At<uint32_t>(At<uint64_t>(c.Main() + kMainMatch) + 0x1198);
  c.Poke(event + 0x10, clock - uint32_t(c.One<int>({0, 4, 5, 6, 100})));
  c.Poke(event, int32_t(c.One<int>({0, 1, 5, 8, 16})));
  for (int man = 0; man < 22; ++man)
    if (c.Chance(0.4)) {
      if (c.Chance(0.5)) c.Poke(c.Record(man) + 0x20, int32_t(25));
      else c.Poke(Where(c, pes_fn_140A48910, c.Main(), man) + 1, uint8_t{10});
    }
  c.Call(record, request);
}
// (the chooser): the man the referee is for.
MADE_UP_AT(1405B6490, 14050DF20) {
  const uint64_t asker = c.Arg(1), teams = At<uint64_t>(At<uint64_t>(asker + 0x3B8)), analysis = At<uint64_t>(teams + 0x18);
  const uint64_t settings = At<uint64_t>(c.Main() + 0x2C0);
  for (int side = 0; side < 2; ++side) c.Poke(settings + 0x6E + side, uint8_t(c.Chance(0.75)));
  for (int n = 0; n < 8; ++n)
    c.Poke(analysis + 0x253C4 + 4 * n, uint32_t(c.Chance(0.4) ? 0 : c.Int(0, (1 << 22) - 1)));
  c.Poke(analysis + 0x2483C, uint32_t(c.One<int>({0, 5, 15, 21, 22, 255})));
  c.Poke(analysis + 0x2470C + 4, Edge(c, {1.0f, 4.0f})), c.Poke(analysis + 0x2470C + 0x58 + 4, Edge(c, {1.0f, 4.0f}));
  c.Poke(analysis + 0x2470C, uint32_t(c.One<int>({0, 9, 255}))), c.Poke(analysis + 0x2470C + 0x58, uint32_t(c.One<int>({11, 20, 255})));
  if (c.Chance(0.2)) c.Poke(c.Main() + 0x400, uint64_t{0});
  c.Call(asker);
}
// (the chooser, a man): his order gathered and given.
MADE_UP_AT(1405B6660, 14050DF20) {
  const uint64_t record = c.Arg(1), analysis = At<uint64_t>(At<uint64_t>(At<uint64_t>(record + 0x3B8)) + 0x18);
  for (int mask = 0; mask < 8; ++mask) c.Poke(analysis + (38129 + mask) * 4, uint32_t(c.Chance(0.4) ? c.Int(0, (1 << 22) - 1) : 0));
  c.Call(record, uint32_t(c.Int(0, 21)));
}
// (a context {+0x3B8 -> teams}, a man, the other): how marked a clash leaves him. Both men's motion records are the match's own.
MADE_UP_AT(1405B6D40, 1405B7470) {
  const uint64_t context = c.Arg(1), teams = At<uint64_t>(At<uint64_t>(context + 0x3B8));
  const int man = int(c.Arg(2) & 31), other = int(c.Arg(3) & 31);
  const uint64_t mine = Where(c, pes_fn_140A48910, c.Main(), man), his = Where(c, pes_fn_140A48910, c.Main(), other);
  c.Poke(mine + 1, int8_t(c.One<int>({0, 16, 17})));
  c.Poke(his + 1, int8_t(c.One<int>({0, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 56, 61, -1})));
  for (const uint64_t of : {mine, his}) c.Poke(of + 8, uint32_t(c.Int(0, INT32_MAX)) | (c.Chance(0.5) ? 0x40000000u : 0u));
  c.Poke(his + 0x3C, uint8_t(c.One<int>({0, 7})));
  c.Poke(his + 0x44, int8_t(c.One<int>({0, 1, 2, 3, 4})));
  const uint64_t event = Where(c, pes_fn_140A3E190, At<uint64_t>(teams + 0xE0), 0);
  c.Poke(event, int32_t(c.One<int>({5, 6, 7, 8})));
  const uint64_t my_body = c.Motion(man), ball = At<uint64_t>(c.Main() + 0x40);
  c.Poke(my_body + 0x554, c.Float(0.0f, 360.0f)), c.Poke(his + 0x124, c.Float(0.0f, 360.0f));
  const uint64_t at = Where(c, pes_fn_140A57800, ball);
  c.Poke(his + 0x64, At<float>(at) + c.One<float>({0.0f, 1.0f, 2.0f, 2.5f, 3.0f, 4.0f})), c.Poke(his + 0x6C, At<float>(at + 8));
  if (c.Chance(0.05)) c.Poke(his + 0x124, kNan);
  c.Call(context, uint32_t(man), uint32_t(other));
}
// (a record of marks, the analysis, the events, two teams, two squads, the match, the bodies, the men)
MADE_UP_AT(140A7B7A0, 1404621D0) {
  const uint64_t owner = c.Arg(1), teams = At<uint64_t>(owner + 8), analysis = At<uint64_t>(owner + 0x508);
  const uint64_t record = analysis + 150896 + 1544, events = At<uint64_t>(teams + 0x38), match = At<uint64_t>(teams);
  const uint64_t latest = Where(c, pes_fn_140A3E880, events);
  const int side = int(c.One<int>({0, 1, 0, 1, 2, 255}));
  c.Poke(latest, int32_t(side));
  if (side < 2) {
    const int other = side ^ 1;
    const float line = c.Float(-40.0f, 40.0f);
    c.Poke(analysis + 0x44 + 0x14 * other, c.Chance(0.05) ? kNan : line);
    const uint64_t team = At<uint64_t>(teams + 0x260 + 8 * side);
    if (c.Chance(0.15)) c.Poke(team + 0x254, uint8_t(c.One<int>({0, 1, 255})));
    const float forward = At<int8_t>(team + 0x254);
    for (int k = 0; k < 11; ++k) {
      const uint64_t body = At<uint64_t>(teams + 0x40 + 8 * (side * 11 + k));
      const float past = c.One<float>({-6.0f, -4.0f, -2.0f, -1.0f, -0.3f, -0.15f, 0.0f, 0.15f, 0.3f, 0.5f, 1.0f, 2.0f, 4.0f, 6.0f});
      c.Poke(body + 0x55C, c.Chance(0.05) ? kNan : line + forward * past);
      if (c.Chance(0.15)) c.Poke(match + 0x1748 + side * 11 + k, uint8_t{0});
    }
  }
  c.Call(record, analysis, events, teams + 0x260, teams + 0x250, match, teams + 0x40, teams + 0x1A0);
}
// (an action): not held, under way by one of three numbers, of one of eight kinds, then 0x1405FFD60 decides. No match asks 0x140600A80, so the
// action is made here; kinds 0x1405FFD60 would read the man of are left to it with an action of zeroes.
MADE_UP(140600620) {
  const uint64_t action = c.Room(0x400, 0);
  c.Poke(action + 0x77, uint8_t(c.Chance(0.15)));
  c.Poke(action + 0x2D8, Edge(c, {0.1599999964237213f, 0.0f, 1.0f}));
  c.Poke(action + 0x2DC, Edge(c, {0.5f, 0.0f, 1.0f})), c.Poke(action + 0x2E0, Edge(c, {0.5f, 0.0f, 1.0f}));
  c.Poke(action + 0x2D0, int32_t(c.One<int>({0, 6, 8, 10, 11, 12, 13, 16, 17, 18, 19, 23, 24, 25, 26, 27, 29, 40})));
  c.Call(action, uint64_t{0}, uint64_t{0}, uint64_t{0});
}
// ---- PES's stable sort of records of 24 bytes: the comparison is the one its insertion sort (0x14063BD70) is handed. ----
namespace {

// `count` records made of the ones being sorted, some of them twice; `sorted`: as PES's own insertion sort leaves them.
uint64_t Records(Case& c, uint64_t first, int have, uint64_t order, int count, bool sorted) {
  const uint64_t list = c.Room(24 * (count + 1), 0);
  for (int n = 0; n < count; ++n)
    std::memcpy(reinterpret_cast<void*>(list + 24 * n), reinterpret_cast<void*>(first + 24 * c.Int(0, have - 1)), 24);
  if (sorted && count > 1) pes::Call(c.s, pes_fn_14063BD70, list, list + 24 * count, order);
  return list;
}

}  // namespace
MADE_UP_AT(14063C360, 14063BD70) {
  const uint64_t first = c.Arg(1), last = c.Arg(2), order = c.Arg(3);
  const int have = int((last - first) / 24);
  if (have <= 0) return;
  const int count = int(c.Int(0, 12));
  const uint64_t value = Records(c, first, have, order, 1, false), list = Records(c, first, have, order, count, true);
  c.Call(list, list + 24 * count, value, order);
}
MADE_UP_AT(14063BAD0, 14063BD70) {
  const uint64_t first = c.Arg(1), last = c.Arg(2), order = c.Arg(3);
  const int have = int((last - first) / 24);
  if (have <= 0) return;
  const int count = int(c.One<int>({0, 1, 3, 7, 8, 13, 16, 20})), chunk = int(c.One<int>({1, 2, 4, 8}));
  const uint64_t list = Records(c, first, have, order, count, false), to = c.Room(24 * (count + 1), 0);
  for (int from = 0; from < count; from += chunk) {
    const int end = from + chunk < count ? from + chunk : count;
    if (end - from > 1) pes::Call(c.s, pes_fn_14063BD70, list + 24 * from, list + 24 * end, order);
  }
  c.Call(list, list + 24 * count, to, int64_t{chunk}, int64_t{count}, order);
}
// (out, first run, its end, second run, its end, where to, the comparison, leave the second's rest)
MADE_UP_AT(14063B450, 14063BD70) {
  const uint64_t first = c.Arg(1), last = c.Arg(2), order = c.Arg(3);
  const int have = int((last - first) / 24);
  if (have <= 0) return;
  const int left = int(c.Int(0, 6)), right = int(c.Int(0, 6));
  const uint64_t a = Records(c, first, have, order, left, true), b = Records(c, first, have, order, right, true);
  const uint64_t room = c.Room(24 * 40, 0), ends = c.Room(0x18, 0), to = c.Room(0x28, 0);
  c.Poke(ends + 8, room), c.Poke(ends + 0x10, room + 24 * 40), c.Poke(to + 0x20, ends);
  const uint64_t out = c.Room(0x28, 0);
  c.Call(out, a, a + 24 * left, b, b + 24 * right, to, order, uint8_t(c.Int(0, 1)));
}
// (first, last, count, the room, the comparison): the merge sort through the room, asked as the stable sort asks it.
MADE_UP_AT(140A78530, 140A79240) {
  const uint64_t first = c.Arg(1), last = c.Arg(2), buffer = c.Arg(4), order = c.Arg(5);
  const int have = int((last - first) / 8);
  if (have <= 0) return;
  const int count = int(c.One<int>({0, 1, 31, 32, 33, 64, 65, 100, 129, 200}));
  const uint64_t list = c.Room(8 * (count + 1), 0), room = c.Room(0x30, 0), ends = c.Room(0x18, 0), store = c.Room(8 * 256, 0);
  for (int n = 0; n < count; ++n) c.Poke(list + 8 * n, At<uint64_t>(first + 8 * c.Int(0, have - 1)));
  c.Poke(ends, store), c.Poke(ends + 8, store), c.Poke(ends + 0x10, store + 8 * 256), c.Poke(room + 0x20, ends);
  (void)buffer;
  c.Call(list, list + 8 * count, int64_t{count}, room, order);
}

// ---- Those that give orders: compared in a copy of the match, like any other (pes_check.cpp). ----

// (the thinking object): what 0x14050B490 is handed.
MADE_UP_AT(14050C3E0, 14050B490) {
  const uint64_t object = c.Arg(1);
  const uint64_t match = At<uint64_t>(c.Main() + kMainMatch);
  c.Poke(match + 0x1168, int32_t(c.One<int>({-1, 0, 1, 2, 3, 6, 9, 10, 11, 100})));
  c.Poke(object + 0x0C, uint32_t(c.Int(0, 2))), c.Poke(object + 0x10, uint32_t(c.Int(0, 2)));
  c.Poke(object + 0x9C, uint8_t(c.Int(0, 1))), c.Poke(object + 0xDC, uint32_t(c.Int(0, 1)));
  c.Call(object);
}
// (an AI object's record): what 0x140925470 keeps at +0x1A488.
MADE_UP_AT(140921170, 140928FC0) {
  const uint64_t record = c.Arg(1) + 0x1A488;
  if (c.Chance(0.25)) c.Poke(record + 0x20, uint64_t{0});
  const uint64_t resource = At<uint64_t>(record + 0x10);
  if (resource) c.Poke(resource + 0x18, int32_t(c.Int(0, 1)));
  c.Call(record);
}
MADE_UP_AT(140922FF0, 140928FC0) {
  const uint64_t record = c.Arg(1) + 0x1A488;
  if (c.Chance(0.5)) c.Poke(record + 0x20, uint64_t{0});
  c.Call(record);
}
MADE_UP_AT(140923200, 140928FC0) {
  const uint64_t record = c.Arg(1) + 0x1A488, first = c.Room(16, 0), second = c.Room(16, 0);
  c.Poke(first, uint8_t{'a'}), c.Poke(second, uint8_t{'b'});
  if (c.Chance(0.7)) c.Poke(record + 0x08, uint8_t{0});
  c.Call(record, c.Chance(0.2) ? 0 : first, c.Chance(0.2) ? 0 : second);
}
// (the shoot-out {+0x14 who began, +0x164 turn, +0x16C the other's number, +0x170 this one's}): the man to shoot.
MADE_UP_AT(140A6A020, 140639100) {
  const uint64_t shoot_out = c.Room(0x180, 0);
  c.Poke(shoot_out + 0x14, int32_t(c.Int(0, 1))), c.Poke(shoot_out + 0x164, int32_t(c.Int(0, 2)));
  c.Poke(shoot_out + 0x16C, int32_t(c.Int(0, 10))), c.Poke(shoot_out + 0x170, int32_t(c.Int(0, 10)));
  c.Call(shoot_out);
}
// (the man's asker, the match, the team, the pad): the asker and the pad are those 0x140928FC0 has.
MADE_UP_AT(140926C90, 140928FC0) {
  const uint64_t asker = c.Arg(1), pad = c.Arg(2), match = At<uint64_t>(c.Main() + kMainMatch);
  const int side = int(c.Int(0, 1));
  c.Poke(match + 0x1558, int32_t(c.One<int>({0, 1, side, 1 - side})));
  c.Call(asker, c.Chance(0.05) ? 0 : match, c.Chance(0.05) ? 0 : c.Team(side), pad);
}
// (a run's asker, the answer): as 0x140928FC0 asks it.
MADE_UP_AT(14092ED30, 140928FC0) { c.Call(c.Arg(1), c.Arg(2)); }
// (a man's record, his tick's asker, a man): as 0x142110C90 asks it.
MADE_UP_AT(14063C9F0, 142110C90) {
  const uint64_t owner = c.Arg(1), tick = c.Arg(2);
  const uint64_t asker = At<uint64_t>(tick + 0x38);
  c.Call(owner + 0x1C, asker, c.Chance(0.9) ? uint32_t(c.Int(0, 21)) : uint32_t(c.One<int>({22, 25, 255})));
}
// (the coach's bench): the side's own man brought on.
MADE_UP_AT(140523390, 140521090) {
  const uint64_t bench = c.Arg(1);
  const int side = At<int32_t>(bench + 8);
  const uint64_t match = At<uint64_t>(c.Main() + kMainMatch), pads = At<uint64_t>(c.Main() + 0x180);
  const uint64_t team = Where(c, pes_fn_140A489D0, c.Main(), side);
  // The controller's own man: one of the sheet's, as a rule from the bench.
  const int slot = int(c.Chance(0.85) ? c.Int(11, 22) : c.Int(0, 39));
  c.Poke(pads + 0x10DC, At<uint64_t>(team + 0xD8 + 296 * slot));
  c.Poke(match + 0x1168, int32_t(c.One<int>({0, 1, 2, 2, 3, 3, 3, 4})));
  c.Call(bench);
}
// (the coach's bench): who goes off.
MADE_UP_AT(140521E40, 140521090) {
  const uint64_t bench = c.Arg(1);
  const int side = At<int32_t>(bench + 8);
  const uint64_t team = c.Team(side), match = At<uint64_t>(c.Main() + kMainMatch);
  for (int place = 0; place < 11; ++place) {
    if (c.Chance(0.6)) c.Poke(team + 0x4C00 + 4 * place, int32_t(c.One<int>({0, 7, 8, 9, 7, 8, 9, 12})));
    if (c.Chance(0.1)) c.Poke(match + 0x1748 + side * 11 + place, uint8_t{0});
  }
  c.Call(bench);
}
// (the choice, what asks, the detail, a flag byte, an int, a byte, a byte, the mind): as 0x142112A50 asks it.
MADE_UP_AT(1421139A0, 142112A50) {
  const uint64_t choice = c.Arg(1), asking = c.Arg(2), detail = c.Arg(3), flag9 = c.Arg(4), mind = c.Arg(5);
  const uint64_t fifth = c.Room(4, 0), sixth = c.Room(1, 0);
  c.Poke(fifth, int32_t(c.Int(0, 3))), c.Poke(sixth, uint8_t(c.Int(0, 1)));
  c.Call(choice, asking, detail, flag9, fifth, sixth, uint64_t(c.Int(0, 1)), mind);
}

// (an object with each side's list of places at +68 and +33284, the man, the limit, the match): whether he is among the first. No match asks
// either of the two, so the object is made here: per place what kind it is (+0x3FB8) and where it stands ((1251 + place) * 12).
void FirstToPlaceCase(Case& c, bool plain) {
  const uint64_t asker = c.Room(0x10400, 0), match = At<uint64_t>(c.Main() + kMainMatch);
  for (const uint64_t list : {uint64_t{68}, uint64_t{33284}})
    for (int place = 0; place < 11; ++place) {
      c.Poke(asker + list + 0x3FB8 + 4 * place, int32_t(c.Int(0, 11)));
      c.Poke(asker + list + (1251 + place) * 12, c.Chance(0.05) ? kNan : Edge(c, {0.0f, 10.0f, -10.0f}));
    }
  c.Poke(asker + 0x14, int32_t(c.One<int>({0, 0, 1, 2})));
  const uint32_t man = uint32_t(c.One<int>({int(c.Int(0, 21)), int(c.Int(0, 21)), int(c.Int(0, 21)), 21, 22, 255}));
  // The translation holds the third table (the byte's) only as far as its twentieth rank, so the second side is not asked by it.
  c.Poke(asker + 0x18, uint8_t(man < 11 ? c.Int(0, 2) : c.One<int>({0, 2})));
  c.Poke(match + 0x116C, int32_t(c.Int(0, 5)));
  c.Poke(match + 0x1554, int32_t(c.One<int>({0, 5, 5})));
  c.Poke(match + 0x1486, uint8_t(c.Int(0, 1)));
  for (int n = 0; n < 2; ++n) c.Poke(match + 0x173C + 4 * n, uint32_t(c.Chance(0.5) ? man : uint32_t(c.Int(0, 21))));
  c.Call(asker, man, int32_t(c.Int(-1, 12)), plain ? 0 : match);
}
MADE_UP_AT(140A59CA0, 14063BD70) { FirstToPlaceCase(c, false); }
MADE_UP_AT(140A59B20, 14063BD70) { FirstToPlaceCase(c, true); }

// (what he knows, how far he may turn is asked, 1, the way is looked at): whom the pass to his feet goes to by his own goal. Every mate can get it, openness 4
// or 5, and the squared distances to the nearest of the man's own side and of the opponents run in opposite order, so that a comparison by the wrong side of the
// list keeps another mate.
MADE_UP_AT(142126B70, 14212B520) {
  const uint64_t t = c.Arg(3);
  const uint64_t he = At<uint64_t>(t), senses = At<uint64_t>(t + 0x20), view = At<uint64_t>(t + 0x28);
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(t + 8) + 0x18);
  const int side = At<int32_t>(he) >= 11;
  const float forward = At<float>(he + 0x14);
  c.Poke(senses + 0x40, -forward * c.Float(30.0f, 50.0f)), c.Poke(senses + 0x48, c.Float(-10.0f, 10.0f));
  c.Poke(senses + 0x6C, uint8_t{1});
  const uint64_t passes = view + 0xB6C, to_feet = passes + 0x68;
  const uint64_t mates = passes + 12 * 4 + 12;  // offsetof(Passes, mate)
  for (int nth = 0; nth < 11; ++nth) {
    const uint64_t pass = to_feet + 248 * nth, distances = analysis + 0x22E4C + 200 * (side * 11 + nth);
    c.Poke(mates + 4 * nth, int32_t{11});
    c.Poke(pass, int32_t(c.Chance(0.85) ? 5 : 4));
    c.Poke(pass + 0xE4, c.Float(0.0f, 60.0f)), c.Poke(pass + 0xE8, c.Float(0.0f, 40.0f));
    c.Poke(pass + 0xEC, c.Float(6.0f, 14.0f)), c.Poke(pass + 0xF0, 0.0f);
    const float own = c.Float(1.0f, 400.0f);
    c.Poke(distances + 88 * side + 4, own), c.Poke(distances + 88 * (1 - side) + 4, 401.0f - own);
  }
  c.Poke(analysis + 0x2470C + 88 * (1 - side) + 4, c.Chance(0.15) ? 4.0f : 100.0f);
  c.Call(t, uint64_t{0}, uint64_t{1}, uint64_t{0});
}

// (the run, what the manager handed out, the man, the spot): the man picked with a partner (+0x290, the partner +0x294) is not let through at once. The spot
// is put beside a mate: refused, unless that mate is his partner.
MADE_UP_AT(14060CB50, 14060CB50) {
  const uint64_t run = c.Arg(1), ctx = c.Arg(2), spot = c.Room(16, 0);
  const uint32_t man = uint32_t(c.Arg(3));
  if (man > 21) return;
  const uint32_t mate = man / 11 * 11 + (man % 11 + uint32_t(c.Int(1, 10))) % 11;
  const uint64_t body = c.Motion(int(mate));
  if (!body) return;
  c.Poke(run + 0x28C, uint32_t{255}), c.Poke(run + 0x298, uint32_t{255});
  c.Poke(run + 0x290, man), c.Poke(run + 0x294, c.Chance(0.5) ? mate : uint32_t{255});
  c.Poke(spot, At<float>(body + 0x55C) + c.Float(-1.0f, 1.0f)), c.Poke(spot + 4, 0.0f);
  c.Poke(spot + 8, At<float>(body + 0x564) + c.Float(-1.0f, 1.0f));
  c.Call(run, ctx, man, spot);
}

// (the teams, a man): the rules that turn by which of two stands further across, and the cut-out's tests of his speed, with no number among the places
// and the velocities: PES's comparisons send it one way.
void NoNumberCase(Case& c) {
  for (int man = 0; man < 22; ++man) {
    const uint64_t body = c.Motion(man);
    if (!body) continue;
    if (c.Chance(0.1)) c.Poke(body + 0x564, kNan);
    if (c.Chance(0.1)) c.Poke(body + 0x574, kNan);
  }
  c.CallAsGiven();
}
MADE_UP_AT(140694D10, 140694D10) { NoNumberCase(c); }
MADE_UP_AT(14068E300, 14068E300) { NoNumberCase(c); }
MADE_UP_AT(14068DE30, 14068DE30) { NoNumberCase(c); }
MADE_UP_AT(1405A1CC0, 1405A1CC0) { NoNumberCase(c); }
MADE_UP_AT(140617CA0, 140617CA0) { NoNumberCase(c); }  // which post: the gap between the two best is no number

// (match AI, passer, area): how good an area is to play into, with men who are nowhere along the pitch: they are in no area.
MADE_UP_AT(14059A790, 14059A790) {
  for (int man = 0; man < 22; ++man)
    if (const uint64_t body = c.Motion(man); body && c.Chance(0.2)) c.Poke(body + 0x55C, kNan);
  c.CallAsGiven();
}

// (out, the match's AI, man): the point on the line with his motion no number, and every lane asked of him.
MADE_UP_AT(14059B180, 14059B180) {
  const uint32_t man = uint32_t(c.Arg(3));
  if (man > 21) return;
  const uint64_t team = c.Team(int(man / 11));
  if (!team) return;
  c.Poke(team + 0xA2A0 + 4 * (man % 11), int32_t{30});
  c.Poke(team + 0x290 + 0x40 * (man % 11), int32_t(c.Int(0, 5)));
  c.Poke(team + 0x2A4 + 0x40 * (man % 11), c.One<float>({1.0f, -1.0f}));
  NoNumberCase(c);
}

// (the teams, a man, a place, the mask): who runs for it, with the place or the ball no number across or along.
MADE_UP_AT(1405AB380, 1405AB380) {
  const uint64_t place = c.Arg(3), analysis = At<uint64_t>(c.Arg(1) + 0x18);
  if (c.Chance(0.5)) c.Poke(place + 8, kNan);
  if (c.Chance(0.3)) c.Poke(analysis + 0x2482C, kNan);
  c.CallAsGiven();
}

// (state, command, record, input): the speed asked for is no number, so the point is not moved onto a man already there.
MADE_UP_AT(1405BA100, 1405BA100) {
  if (c.Chance(0.5)) c.Poke(c.Arg(4) + 0x24, kNan);
  c.CallAsGiven();
}

// (the teams, a man): under the order to the line, with his place no number.
MADE_UP_AT(14068F600, 14068F600) {
  const uint32_t man = uint32_t(c.Arg(2));
  if (man < 22 && c.Chance(0.5)) {
    c.Poke(c.Team(man >= 11) + 0x28C + (man % 11) * 0x40, int32_t(10));
    c.Poke(c.Motion(int(man)) + 0x55C, kNan);
  }
  c.CallAsGiven();
}
// (the teams, a man): the ball no number along the pitch, so the pass's length is none.
MADE_UP_AT(140692580, 140692580) {
  if (c.Chance(0.5)) c.Poke(At<uint64_t>(c.Arg(1) + 0x18) + 0x2482C, kNan);
  c.CallAsGiven();
}

// (the teams, a man): of the kind asked for and with its word, his place and his distance to the ball no number.
MADE_UP_AT(1405948D0, 1405948D0) {
  const uint32_t man = uint32_t(c.Arg(2));
  if (man < 22 && c.Chance(0.7)) {
    const int side = man >= 11;
    const uint64_t record = Where(c, pes_fn_140A489D0, c.Main(), side);
    const uint64_t sheet = Where(c, pes_fn_141B59E20, Where(c, pes_fn_140A3AF90, record, man));
    c.Poke(sheet + 0xE8, int32_t(0x3CC));
    c.Poke(c.Team(side) + 0x8828 + 8 * (man % 11), int32_t(2));
    c.Poke(c.Motion(int(man)) + 0x55C, kNan);
    if (c.Chance(0.5)) c.Poke(c.Motion(int(man)) + 0x564, kNan);
    const uint64_t analysis = At<uint64_t>(c.Arg(1) + 0x18);
    const uint64_t at = At<uint8_t>(analysis + 0x247BE + man) + 11 * side;
    if (c.Chance(0.5)) c.Poke(analysis + 0x24710 + 8 * at, kNan);
  }
  c.CallAsGiven();
}

// (the AI, his path, a man, the spot): places across and speeds that are no number.
MADE_UP_AT(140593E30, 140593E30) {
  for (int man = 0; man < 22; ++man) {
    if (c.Chance(0.05)) c.Poke(c.Motion(man) + 0x564, kNan);
    if (c.Chance(0.05)) c.Poke(c.Motion(man) + 0x574, kNan);
  }
  if (c.Chance(0.2)) c.Poke(At<uint64_t>(c.Arg(1) + 0x18) + 0x2482C + 8, kNan);
  c.CallAsGiven();
}

// (the AI, a man, a spot, a mate): his or the mate's place no number.
MADE_UP_AT(1405A2850, 1405A2850) {
  const uint32_t man = uint32_t(c.Arg(2)), mate = uint32_t(c.Arg(4));
  if (man < 22 && c.Chance(0.2)) c.Poke(c.Motion(int(man)) + 0x55C, kNan);
  if (mate < 22 && c.Chance(0.2)) c.Poke(c.Motion(int(mate)) + 0x564, kNan);
  c.CallAsGiven();
}

// (the AI, a man, a spot, watch the passer): the spot no number along or across, so how near a mate may be is none.
MADE_UP_AT(1405A3080, 1405A3080) {
  const uint64_t spot = c.Arg(3);
  if (c.Chance(0.2)) c.Poke(spot, kNan);
  if (c.Chance(0.2)) c.Poke(spot + 8, kNan);
  c.CallAsGiven();
}

// (the teams, a man, his team's record or 0): the number his chance is held against is none: PES answers yes.
MADE_UP_AT(140A54220, 140A54220) {
  const uint32_t man = uint32_t(c.Arg(2));
  if (man > 21) return;
  const uint64_t team = c.Team(int(man / 11));
  if (!team) return;
  c.Poke(team + 0x224 + 4 * (man % 11), kNan);
  c.CallAsGiven();
}

// (the teams, the man): he has no coach's word and the coach's zone is any: PES answers no whoever runs at his depth.
MADE_UP_AT(14068BD90, 14068BD90) {
  const uint32_t man = uint32_t(c.Arg(2));
  if (man > 21) return;
  const uint64_t team = c.Team(int(man / 11));
  if (!team) return;
  c.Poke(team + 0xB748 + 4 * (man % 11), int32_t{48});
  c.Poke(team + 0xB824, int32_t(c.Int(0, 11)));
  c.Poke(team + 0xB6F6, uint8_t{0});
  c.CallAsGiven();
}
