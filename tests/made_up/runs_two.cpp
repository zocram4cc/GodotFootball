// What ends a run, support, the second line, who centres: cases for functions of that group no match reaches.
#include "made_up.hpp"

using pes::made_up::Case;
using pes::At;

namespace {

constexpr uint64_t kMainMatch = 0x270, kMatchPlay = 0x116C, kMatchRestart = 0x1554, kMatchTaker = 0x173C;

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
