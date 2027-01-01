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
constexpr uint64_t kMainPads = 0x180, kMainMatch = 0x270, kMatchPhase = 0x1168, kMatchPlay = 0x116C, kMatchRestart = 0x1554;
constexpr uint64_t kPadBytes = 116, kPadOff = 0x06, kPadSteers = 0x20, kPadButtons = 0x68, kPadsNamed = 0x10E4;
constexpr int kPads = 24;
// The pads: some there, each steering a man or nobody, some of them doing something.
uint64_t Pads(Case& c) {
  const uint64_t pads = At<uint64_t>(c.Main() + kMainPads);
  const double there = c.One<double>({0.1, 0.5});
  for (int pad = 0; pad < kPads; ++pad) {
    const uint64_t at = pads + pad * kPadBytes;
    c.Poke(at, uint8_t(c.Int(0, 3))), c.Poke(at + kPadOff, uint8_t(!c.Chance(there)));
    c.Poke(at + kPadSteers, uint32_t(c.Chance(0.3) ? 255 : c.Int(0, 23))), c.Poke(at + kPadButtons, uint8_t(c.Chance(0.5) ? 3 : c.Int(0, 5)));
  }
  return pads;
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

// --- and these a match asks, but never so

MADE_UP_AT(140A62180, 140A62180) { c.Call(c.Arg(1), c.Int(0, 3), c.Int(0, 8)); }
MADE_UP_AT(142135B10, 142135B10) {
  Pads(c);
  c.CallAsGiven();
}
MADE_UP_AT(142135BB0, 142135BB0) {
  const uint64_t pads = Pads(c), match = At<uint64_t>(c.Main() + kMainMatch);
  for (int named = 0; named < 2; ++named) c.Poke(pads + kPadsNamed + named, uint8_t(c.Chance(0.2) ? 255 : c.Int(0, 25)));
  c.Poke(match + kMatchPlay, uint32_t(c.Chance(0.8) ? 3 : c.Int(0, 5))), c.Poke(match + kMatchRestart, uint32_t(c.Int(0, 9)));
  c.CallAsGiven();
}
void pes_fn_140A3E8A0(PesState& s);
MADE_UP_AT(140A74E60, 140A74E60) {
  constexpr uint64_t kTeamsEvents = 0xE0, kGoldenRules = 0x108DAC;
  const uint64_t ai = c.Arg(1), rules = pes::Call<uint64_t>(c.s, pes_fn_140A3E8A0, At<uint64_t>(ai + kTeamsEvents));
  c.Poke(rules + kGoldenRules, uint8_t(c.Int(0, 255)));
  c.Poke(At<uint64_t>(c.Main() + kMainMatch) + kMatchPhase, uint32_t(c.Int(6, 12)));
  c.Call(ai);
}
MADE_UP_AT(1409FBB40, 142110C90) {
  const int man = int(c.Int(0, 21));
  const uint64_t him = c.Room(0x30);
  c.Poke(him + 4, uint32_t(man)), c.Poke(him + 0x28, c.Chance(0.1) ? uint64_t{0} : c.Room(16));
  if (At<uint64_t>(him + 0x28) && c.Chance(0.5)) c.Poke(At<uint64_t>(him + 0x28), c.One<uint8_t>({74, 74 | 0x80, 0xF7, 0xF8, 73}));
  c.Poke(c.Record(man) + 0x14, uint32_t(c.One<int>({0, 0, 4, 5, 6})));
  c.Call(him);
}
MADE_UP_AT(140A40BD0, 142110C90) {
  const uint64_t team = c.Team(int(c.Int(0, 1)));
  c.Poke(team + 0xA29C, uint8_t(c.Int(0, 2)));
  c.Call(team, c.Room(16));
}
MADE_UP(140A75B80) {
  constexpr uint64_t kClips = 0x3FC;
  const uint64_t clips = c.Room(kClips + 16 * 8);
  c.Poke(clips + 0x3F4, uint8_t(c.Int(0, 2)));
  for (int clip = 0; clip < 8; ++clip) c.Poke(clips + kClips + 16 * clip, c.Chance(0.3) ? c.One<float>({0.0f, 0.05f, 8.0f, 13.5f, 22.0f}) : c.Float(0, 30));
  c.Call(clips, c.Int(0, 7));
}
