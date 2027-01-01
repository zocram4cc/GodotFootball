// The small questions (src/pes/asked*, event_records, kept_thoughts, small_records, side_orders, match_registry, dribble_target) no match has asked.
#include "made_up.hpp"

using pes::made_up::Case;
using pes::At;

namespace {

constexpr int kPitchNumbers = 11;
constexpr uint64_t kTeamOrders = 0xA2A0, kTeamGroups = 0xB8F8, kRecordState = 0xC0;
constexpr int kKindsOfThought = 25;

// A packed note of any kind, or of one that is likely to be looked into.
uint64_t Note(Case& c) {
  const uint64_t note = c.Room(32);
  if (c.Chance(0.7)) c.Poke(note, uint8_t(c.Int(0, 40) | (c.Chance(0.5) ? 0x80 : 0)));
  return note;
}
// The thoughts kept: some kinds thought of, in an order.
uint64_t Thoughts(Case& c) {
  const uint64_t kept = c.Room(0x84);
  for (int kind = 0; kind < kKindsOfThought; ++kind) At<int8_t>(kept + 0x68 + kind) = -1;
  const int count = int(c.Int(0, kKindsOfThought));
  int noted = 0;
  for (int kind = 0; kind < kKindsOfThought && noted < count; ++kind)
    if (c.Chance(0.5)) At<int32_t>(kept + 4 + 4 * noted) = kind, At<int8_t>(kept + 0x68 + kind) = int8_t(noted++);
  At<int32_t>(kept) = noted;
  return kept;
}
void SceneStep(Case& c) { c.Call(c.Arg(1), c.Arg(2), c.Arg(3)); }

}  // namespace

MADE_UP_AT(1406098A0, 142110C90) {
  const int side = int(c.Int(0, 1)), state = int(c.Int(0, 3));
  for (int number = 0; number < kPitchNumbers; ++number) {
    if (c.Chance(0.3)) c.Poke(c.Team(side) + kTeamOrders + 4 * number, int32_t(30));
    if (c.Chance(0.5)) c.Poke(c.Record(side * kPitchNumbers + number) + kRecordState, uint32_t(c.Int(0, 3)));
  }
  c.Call(c.Int(0, 9), side, state);
}
// His place and another's in place of one place and a bearing.
MADE_UP_AT(14063D1C0, 14063D2F0) {
  const uint64_t from = c.Arg(5), to = c.Chance(0.1) ? from : c.Motion(int(c.Int(0, 21))) + 0x55C;
  c.Call(c.Arg(1), c.Arg(2), c.Arg(3), c.Arg(4), from, to, c.Float(0, 6), c.Float(0, 12), c.Int(0, 1), uint32_t(c.Arg(11)), c.Int(0, 1), uint32_t(c.Arg(13)));
}
MADE_UP_AT(140926940, 140926690) { SceneStep(c); }
MADE_UP_AT(1409269C0, 140926690) { SceneStep(c); }
MADE_UP_AT(140926A60, 140926690) { SceneStep(c); }
MADE_UP_AT(140A3B250, 142110C90) { c.Call(c.Squad(int(c.Int(0, 1))), c.Room(8), c.Int(0, 42)); }
MADE_UP_AT(140A42170, 142110C90) {
  const uint64_t team = c.Team(int(c.Int(0, 1)));
  for (int group = 0; group < 45; ++group)
    if (c.Chance(0.5)) c.Poke(team + kTeamGroups + 8 * group, uint32_t(c.Int(0, 2047)));
  c.Call(team, c.Int(0, 10), c.Int(0, 21), c.Int(0, 21));
}
MADE_UP(140A43710) { c.Call(c.Room(0xE664 + 32), c.Int(0, 30)); }
MADE_UP(140A621D0) { c.Call(c.Int(-2, 3)); }
MADE_UP(140A64680) { c.Call(c.Room(64), c.Int(0, 30)); }
MADE_UP(140A65850) { c.Call(Note(c), c.Room(32)); }
MADE_UP(140A65900) { c.Call(Note(c), c.Room(32)); }
MADE_UP(140A65A00) { c.Call(Note(c), c.Room(32)); }
MADE_UP(140A65A90) { c.Call(Note(c), c.Room(32)); }
MADE_UP(140A65B30) { c.Call(Note(c), c.Room(32)); }
MADE_UP(140A65B80) { c.Call(Note(c), c.Room(32)); }
MADE_UP(140A65C80) { c.Call(c.Int(0, 100)); }
MADE_UP(140A6A3B0) {
  const uint64_t of = c.Room(0x168);
  c.Poke(of + 0x14, uint32_t(c.Int(0, 3))), c.Poke(of + 0x164, uint32_t(c.Int(0, 3)));
  c.Call(of);
}
MADE_UP(140A6B390) {
  const uint64_t of = c.Room(0x400, 0);
  c.Poke(of + 0x14, uint32_t(c.Int(0, 3))), c.Poke(of + 0x164, uint32_t(c.Int(0, 3)));
  c.Call(of, c.One<int>({0, 5, 21, 255}));
}
MADE_UP_AT(142101910, 142110C90) { c.Call(c.Arg(1)); }
MADE_UP(14210D200) { c.Call(c.Room(16), c.Int(-10, 200000)); }
MADE_UP(142119DD0) { c.Call(c.Room(32)); }
MADE_UP(142119E20) { c.Call(c.Room(32), c.Room(16), c.Int(0, 1)); }
MADE_UP(142119E60) { c.Call(c.Room(32), c.Room(16)); }
MADE_UP(142119E90) { c.Call(c.Room(32), c.Room(16)); }
MADE_UP(142119EB0) { c.Call(c.Room(32), c.Room(16)); }
MADE_UP(14211CA50) {
  const uint64_t him = c.Room(0x30);
  c.Poke(him + 0x14, c.One<float>({-1.0f, 1.0f, 0.0f, -0.0f}));
  c.Call(him);
}
MADE_UP(14211EE00) { c.Call(Thoughts(c), c.Int(0, 27)); }
MADE_UP(14211EE90) { c.Call(Thoughts(c)); }
MADE_UP(14211EF60) { c.Call(Thoughts(c), c.Int(0, 27)); }
MADE_UP(14211EF80) { c.Call(Thoughts(c), c.Int(0, 27), c.Int(0, 27)); }
MADE_UP(142124FB0) {
  const uint64_t dribble = c.Room(0xC8), knows = c.Room(0x40);
  c.Poke(dribble + 0xC0, c.Float(0, 360)), c.Poke(knows + 0x38, dribble);
  c.Call(c.Room(16), knows);
}
