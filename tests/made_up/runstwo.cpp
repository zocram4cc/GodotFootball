// What ends a run, support, the second line, who centres: cases for functions of that group no match reaches.
#include "made_up.hpp"

using pes::made_up::Case;
using pes::At;

namespace {

constexpr uint64_t kMainMatch = 0x270, kMatchPlay = 0x116C, kMatchRestart = 0x1554, kMatchTaker = 0x173C;

}  // namespace

// (an action): not held, under way by one of three numbers, of one of eight kinds, then 0x1405FFD60 decides.
MADE_UP(140600620) {
  const uint64_t action = c.Room(0x400, 0);
  c.Poke(action + 0x77, uint8_t(c.Chance(0.15)));
  c.Poke(action + 0x2D8, c.One<float>({0.0f, 0.1599999964237213f, 0.16f, 0.2f, 1.0f}));
  c.Poke(action + 0x2DC, c.One<float>({0.0f, 0.5f, 0.51f, 1.0f}));
  c.Poke(action + 0x2E0, c.One<float>({0.0f, 0.5f, 0.51f, 1.0f}));
  c.Poke(action + 0x2D0, int32_t(c.Int(0, 30)));
  c.Poke(action + 0x278, int32_t(c.Int(0, 3))), c.Poke(action + 0x24C, int32_t(c.Int(0, 3)));
  c.Call(action, c.Int(0, 1), c.Int(0, 1), c.Int(0, 1));
}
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
// (-, a side, out, out): the side's two deepest men.
MADE_UP_AT(14063FBC0, 142110C90) { c.Call(c.Arg(1), c.Int(0, 1), c.Room(4), c.Room(4)); }
// (-, a man, an event, the tally): a restart counted to its taker, from an event of kind 12, 13 or 14.
MADE_UP_AT(140923DB0, 142110C90) {
  const uint64_t match = At<uint64_t>(c.Main() + kMainMatch);
  c.Poke(match + kMatchPlay, int32_t(c.One<int>({1, 2, 3})));
  c.Poke(match + kMatchRestart, int32_t(c.Int(0, 7)));
  c.Poke(match + kMatchTaker, uint32_t(c.One<int>({0, 5, 11, 21, 22, 255})));
  const uint64_t event = c.Room(8, 0);
  c.Poke(event, uint8_t(c.One<int>({11, 12, 13, 14, 15, 140, 141, 248, 255})));
  c.Call(c.Arg(1), c.Int(0, 21), event, c.Room(0x600, 0));
}
// (the asker: a side and the men already chosen): the defender to give up.
MADE_UP_AT(140521BB0, 142110C90) {
  const uint64_t asker = c.Room(0x80, 0);
  c.Poke(asker + 8, int32_t(c.Int(0, 1)));
  c.Call(asker);
}
