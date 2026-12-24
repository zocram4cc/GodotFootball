// GF's goal scene anchor (pes::FixDemoSelector::PlaceGoal: the translated calc 0x140474F00, the writer 0x14047D280's wrap
// and the flip 0x140478FF0, run on a GF-owned arena) against PES's own results for seven live-captured goals.
//
// Oracle: rendezvous captures of the anchor hooks (cut_anchor_calc_474F00 and cut_anchor_write_47D280, one writer call
// before each calc call), live2/pid2621613 and live2/pid132854. Each case pins what tools/dev/cutscene/anchor_cases.py reads
// from the snapshot at the call (the scorer's man record, run object, field info, the goal's scene id and radius, the scene
// row) and what PES's own bytes answered (the writer's scene+0x110..+0x120 after emulating the call). Values are pinned by
// that script, as floats' bits. The cases cover the scene row's modes (1,1,1) and (3,1,0), a push by the run radius, and
// both signs of x and z. Not answered by any capture: a true flip. The scorer's facing, velocity and move word are read by the
// calc, but no captured goal and none of the install's row kinds tried (explore: 8 rows x facing/velocity/move-word variants)
// changes the anchor with them, so no test can pin their wiring.
//
//   A pid2621613 seq1532  B pid132854 seq2152  C seq2962  D seq3783  E seq4195  F seq4721  G seq5566

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "pes/exe.hpp"
#include "pes/fixdemo_select.hpp"
#include "pes/vfs.hpp"

namespace {

float F(uint32_t bits) {
  float f;
  std::memcpy(&f, &bits, 4);
  return f;
}

constexpr size_t kRowBytes = 0x3C, kRowFloats = 8, kRowTail = 0x38;

struct Case {
  const char* name;
  const char* snap;
  uint32_t sceneId;
  uint32_t slot;
  std::array<float, 3> pos, vel;
  float facing;
  uint32_t moveMode;
  float halfLength, halfWidth, fps;
  std::array<float, 3> target;
  float radius;
  const char* rowHex;  // the scene row's 0x3C bytes as PES held them
  std::array<float, 3> wantPos;
  float wantRotY;
  int wantFlip;
};

const Case kCases[] = {
    {"A", "pid2621613/seq1532", 0x30034, 21, {F(0xC243860F), F(0x00000000), F(0x41828688)}, {F(0xBBA5C000), F(0x00000000), F(0x3E12FC00)}, F(0x43B2C5E6), 3,
     F(0x42523D70), F(0x42083D70), F(0x42580000), {F(0xC2463D70), F(0x00000000), F(0x42003D70)}, F(0x4158BD1D),
     "000001010100000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
     {F(0xC22697AF), F(0x00000000), F(0x4192D98F)}, F(0x43A4FE13), 0},
    {"B", "pid132854/seq2152", 0x30005, 9, {F(0x4237FAD8), F(0x00000000), F(0xC12B77C2)}, {F(0x3CEB9000), F(0x00000000), F(0xBD873B00)}, F(0x43109120), 0,
     F(0x42523D70), F(0x42083D70), F(0x42580000), {F(0x42463D70), F(0x00000000), F(0xC1FC3225)}, F(0x41E627EB),
     "0000010101bf9d7200000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
     {F(0x42097565), F(0x00000000), F(0xC0A69234)}, F(0x4315FC26), 0},
    {"C", "pid132854/seq2962", 0x30038, 10, {F(0x4228262B), F(0x00000000), F(0x4139217F)}, {F(0x3D620000), F(0x00000000), F(0x3E064880)}, F(0x41A49F00), 3,
     F(0x42523D70), F(0x42083D70), F(0x42580000), {F(0x42463D70), F(0x00000000), F(0x41FC3225)}, F(0x41ADDDA0),
     "000001010100000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
     {F(0x4217522C), F(0x00000000), F(0x413353C6)}, F(0x41F01ED2), 0},
    {"D", "pid132854/seq3783", 0x300D3, 8, {F(0x4256453A), F(0x00000000), F(0x41AD46D8)}, {F(0x3D8D9200), F(0x00000000), F(0x3D3A0800)}, F(0x4270E63D), 3,
     F(0x42523D70), F(0x42083D70), F(0x42580000), {F(0x425C3D70), F(0x00000000), F(0x41A759EA)}, F(0x40A66666),
     "03000301003971c100005cc200005c4200005cc200005c4200000000000000000000000000000000000087430000b442000087430000b44200000000",
     {F(0x425C0000), F(0x00000000), F(0x41AD46D8)}, F(0x42B40000), 0},
    {"E", "pid132854/seq4195", 0x30009, 10, {F(0x42426445), F(0x00000000), F(0x411166F7)}, {F(0x3BF3E000), F(0x00000000), F(0x3E1309C0)}, F(0x401E8965), 3,
     F(0x42523D70), F(0x42083D70), F(0x42580000), {F(0x42463D70), F(0x00000000), F(0x42003D70)}, F(0x41BA5049),
     "00000101016335bb00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
     {F(0x42138C66), F(0x00000000), F(0x4121C228)}, F(0x41F01ED2), 0},
    {"F", "pid132854/seq4721", 0x300D4, 9, {F(0x42548A29), F(0x00000000), F(0x41A5BD2F)}, {F(0x3D324C00), F(0x00000000), F(0x3D4BBE00)}, F(0x423FD470), 3,
     F(0x42523D70), F(0x42083D70), F(0x42580000), {F(0x425C3D70), F(0x00000000), F(0x41A03A53)}, F(0x40CB1A5B),
     "03000301002eea98000056c200005642000056c20000564200000000000000000000000000000000000087430000b442000087430000b44200000000",
     {F(0x42560000), F(0x00000000), F(0x41A5BD2F)}, F(0x42B40000), 0},
    {"G", "pid132854/seq5566", 0x30009, 10, {F(0x422FE577), F(0x00000000), F(0xC11DCAEF)}, {F(0x3D3C2800), F(0x00000000), F(0xBDDD2400)}, F(0x4320889E), 0,
     F(0x42523D70), F(0x42083D70), F(0x42580000), {F(0x42463D70), F(0x00000000), F(0xC2003D70)}, F(0x41B9B502),
     "00000101016335bb00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
     {F(0x42136FEF), F(0x00000000), F(0xC120FCF2)}, F(0x4315FC26), 0},
};

std::vector<uint8_t> Unhex(const char* hex) {
  std::vector<uint8_t> out;
  for (size_t i = 0; hex[i] && hex[i + 1]; i += 2) out.push_back(static_cast<uint8_t>(std::strtoul(std::string(hex + i, 2).c_str(), nullptr, 16)));
  return out;
}

pes::FixDemoSceneRow RowOf(const std::vector<uint8_t>& b) {
  pes::FixDemoSceneRow row;
  std::memcpy(row.head.data(), b.data(), row.head.size());
  std::memcpy(row.floats.data(), b.data() + kRowFloats, sizeof(float) * row.floats.size());
  std::memcpy(row.tail.data(), b.data() + kRowTail, row.tail.size());
  return row;
}

// FieldInfo F0..F8 of the captured run (the same eight floats on every goal), as bits.
constexpr uint32_t kFieldBits[] = {0x42523D70, 0x42083D70, 0x406A3D71, 0x401C28F6, 0x423C3D70,
                                   0x41128F5C, 0x42108F5C, 0x41A0F5C2, 0x42263D70};

// What goal_event_cases.py reads from each capture besides the anchor's inputs: the scene list the builder made (cuts), the
// A0 generator state before the call (rngPre, one draw of 0x140A92530 rewound), the picks PES's radius call had cached
// (cut id -> variant row), and whether the captured A0+0x30 / A0+0xC came out of the default arm: the two kind-3 goals
// (D, F) did not (A0 held a later recompute: 55.06 against the 60.06 the call gives on the same inputs).
struct Oracle {
  const char* name;
  std::vector<uint32_t> cuts;
  uint32_t rngPre;
  std::vector<std::pair<uint32_t, uint32_t>> picks;
  bool defaultArm;
};
const Oracle kOracle[] = {
    {"A", {0x30034, 0x30134, 0x3011C}, 459971373, {{0x30034, 1}, {0x3011C, 7}}, true},
    {"B", {0x3011B, 0x30005, 0x300A3, 0x30132}, 1127289236, {{0x30005, 0}, {0x300A3, 1}, {0x3011B, 9}}, true},
    {"C", {0x30111, 0x30038, 0x300A0}, 675191954, {{0x30038, 0}, {0x300A0, 1}, {0x30111, 1}}, true},
    {"D", {0x300D3}, 486850559, {}, false},
    {"E", {0x30102, 0x30009, 0x300A1, 0x30136}, 1570210949, {{0x30009, 0}, {0x300A1, 0}, {0x30102, 9}}, true},
    {"F", {0x300D4}, 511140391, {}, false},
    {"G", {0x30104, 0x30009, 0x30136, 0x3011C}, 350138786, {{0x30009, 1}, {0x30104, 5}, {0x3011C, 5}, {0x30136, 331}}, true},
};
static_assert(sizeof(kOracle) / sizeof(kOracle[0]) == sizeof(kCases) / sizeof(kCases[0]));

// The side's attacking bearing: the scorer's side attacks the end its corner spot (the captured target) is at.
pes::GoalAnchorFacts FactsOf(const Case& c, const Oracle& o) {
  pes::GoalAnchorFacts f{.scorerSlot = c.slot, .pos = c.pos, .vel = c.vel, .facing = c.facing, .moveMode = c.moveMode,
      .sceneId = c.sceneId};
  for (size_t k = 0; k < sizeof(kFieldBits) / sizeof(kFieldBits[0]); ++k) f.field[k] = F(kFieldBits[k]);
  f.fps = c.fps;
  const unsigned side = c.slot / 11;
  const float towardsPlusX = c.target[0] > 0 ? 90.0f : 270.0f;  // INF: PES's bearing of its +x end; pid132854's page is not captured
  f.attackDeg[side] = towardsPlusX;
  f.attackDeg[1 - side] = towardsPlusX > 180.0f ? 90.0f : 270.0f;
  f.cuts = o.cuts;
  f.rngState = o.rngPre;
  return f;
}
pes::GoalAnchorFacts FactsOf(const Case& c) { return FactsOf(c, kOracle[&c - kCases]); }

std::optional<pes::PeImage> OpenExe(std::string* why) {
  const char* root = std::getenv("PES21_ROOT");
  if (!root) {
    *why = "PES21_ROOT not set";
    return std::nullopt;
  }
  return pes::PeImage::Open(std::string(root) + "/PES2021.exe", why);
}

// The install's VFS, mounted once: the selector reads the cut library's constant_stadium.bin through it.
const pes::PesVfs* InstallVfs(std::string* why) {
  static std::optional<pes::PesVfs> vfs;
  if (!vfs) {
    const char* root = std::getenv("PES21_ROOT");
    if (!root) {
      *why = "PES21_ROOT not set";
      return nullptr;
    }
    vfs.emplace();
    if (!vfs->Mount(root, why)) {
      vfs.reset();
      return nullptr;
    }
  }
  return &*vfs;
}

// A selector over the install's own goal table (scenes, cut groups, variant rows), as PES's DB holds it.
std::unique_ptr<pes::FixDemoSelector> MakeInstalled(const pes::PeImage& exe, pes::FixDemoTable* table, std::string* why) {
  const pes::PesVfs* vfs = InstallVfs(why);
  if (!vfs) return nullptr;
  const auto bytes = vfs->Read(pes::FixDemoTablePath(pes::kFixDemoGoal), why);
  auto decoded = bytes ? pes::DecodeFixDemoTable(*bytes, pes::kFixDemoGoal, why) : std::nullopt;
  if (!decoded) return nullptr;
  *table = *decoded;
  // The goal anchor tests pin the stadium cut key themselves (the capture's 0x71); the home team is not read here.
  return pes::FixDemoSelector::Create({{pes::kFixDemoGoal, *table}}, exe, *vfs, 0, why);
}

// A selector whose goal table holds only the case's scene row (the rest zero), at the scene's index.
std::unique_ptr<pes::FixDemoSelector> MakeFor(const pes::PeImage& exe, const Case& c) {
  pes::FixDemoTable t;
  t.goalSceneRows.resize(c.sceneId & 0xFFFF);
  t.goalSceneRows.back() = RowOf(Unhex(c.rowHex));
  std::string err;
  const pes::PesVfs* vfs = InstallVfs(&err);
  auto sel = vfs ? pes::FixDemoSelector::Create({{pes::kFixDemoGoal, t}}, exe, *vfs, 0, &err) : nullptr;
  EXPECT_TRUE(sel) << err;
  return sel;
}

// GF's T (A0+0x30), radius (A0+0xC) and anchor on the inputs of the captured goals that took the default arm equal PES's:
// the translated 0x140476C50, 0x140474CF0, 0x140474F00 and 0x140478FF0 on GF's arena, the install's tables, and the picks
// PES's own radius call had cached. Bit for bit. `firstSlot..lastSlot` selects the scorer's side.
void ExpectEqualsPes(unsigned firstSlot, unsigned lastSlot) {
  std::string why;
  const auto exe = OpenExe(&why);
  if (!exe) GTEST_SKIP() << why;
  pes::FixDemoTable table;
  int compared = 0;
  for (const Case& c : kCases) {
    const Oracle& o = kOracle[&c - kCases];
    if (!o.defaultArm || c.slot < firstSlot || c.slot > lastSlot) continue;
    auto sel = MakeInstalled(*exe, &table, &why);
    if (!sel) GTEST_SKIP() << why;
    const uint32_t index = (c.sceneId & 0xFFFF) - 1;
    if (index >= table.goalSceneRows.size() || table.goalSceneRows[index].head != RowOf(Unhex(c.rowHex)).head)
      continue;  // the install's goal table is not the captured run's
    for (const auto& [cut, row] : o.picks) sel->RestorePick(cut, row);
    const auto got = sel->PlaceGoal(FactsOf(c, o));
    EXPECT_TRUE(got) << c.name;
    if (!got) continue;
    ++compared;
    for (int i = 0; i < 3; ++i) EXPECT_EQ(got->target[i], c.target[i]) << c.name << " " << c.snap << " T[" << i << "]";
    EXPECT_EQ(got->radius, c.radius) << c.name << " " << c.snap << " radius";
    for (int i = 0; i < 3; ++i) EXPECT_EQ(got->pos[i], c.wantPos[i]) << c.name << " " << c.snap << " pos[" << i << "]";
    EXPECT_EQ(got->rotYDeg, c.wantRotY) << c.name << " " << c.snap;
    EXPECT_EQ(got->flip, c.wantFlip != 0) << c.name << " " << c.snap;
  }
  if (compared == 0) GTEST_SKIP() << "the install's goal table matches none of the captured scenes";
}

// Side 0 scored: goals B, C, E, G (pid132854). T, radius, anchor position, rotation and flip equal PES's.
TEST(GoalAnchor, EqualsPesOnTheFourSideZeroDefaultGoals) { ExpectEqualsPes(0, 10); }

// Side 1 scored: goal A (pid2621613, scorer slot 21). T, radius, anchor position, rotation and flip equal PES's. (It failed
// with T = (0, 31.06) while the run object was 0x40 bytes: 0x140A73E30's flag byte at +0x6C read the next allocation.)
TEST(GoalAnchor, EqualsPesOnTheSideOneDefaultGoal) { ExpectEqualsPes(11, 21); }

// (OpenExe, MakeInstalled and MakeFor are defined above.)

// (the oracle test is above, beside the data it reads)

// The scorer's slot is only a table index: the same facts in another slot of the same side give the same anchor (a wrong
// table stride or a record written for another slot moves it).
TEST(GoalAnchor, DoesNotDependOnTheScorersSlot) {
  std::string why;
  const auto exe = OpenExe(&why);
  if (!exe) GTEST_SKIP() << why;
  const Case& c = kCases[1];
  auto sel = MakeFor(*exe, c);
  pes::GoalAnchorFacts f = FactsOf(c);
  const auto base = sel->PlaceGoal(f);
  ASSERT_TRUE(base);
  for (uint32_t slot : {0u, 5u, 10u}) {
    f.scorerSlot = slot;
    const auto got = sel->PlaceGoal(f);
    ASSERT_TRUE(got);
    EXPECT_EQ(got->pos, base->pos) << "slot " << slot;
    EXPECT_EQ(got->target, base->target) << "slot " << slot;
  }
}

// The anchor follows where the scorer stands, and the run radius (the translated 0x140474CF0 over the scene list) pushes it
// away from the run target (PES: the anchor closer to the target than the radius is moved out to it, along the bearing,
// before the pull-in from the pitch edge). An empty scene list has no radius.
TEST(GoalAnchor, FollowsTheScorerAndIsPushedOutByTheRunRadius) {
  std::string why;
  const auto exe = OpenExe(&why);
  if (!exe) GTEST_SKIP() << why;
  const Case& c = kCases[0];
  const Oracle& o = kOracle[0];
  pes::FixDemoTable table;
  auto sel = MakeInstalled(*exe, &table, &why);
  if (!sel) GTEST_SKIP() << why;
  for (const auto& [cut, row] : o.picks) sel->RestorePick(cut, row);
  pes::GoalAnchorFacts f = FactsOf(c, o);
  const auto distanceToTarget = [](const pes::GoalAnchor& a) {
    return std::hypot(a.pos[0] - a.target[0], a.pos[2] - a.target[2]);
  };
  f.cuts.clear();
  const auto base = sel->PlaceGoal(f);
  ASSERT_TRUE(base);
  EXPECT_EQ(base->radius, 0.0f) << "no scenes, no radius";
  f.cuts = o.cuts;
  const auto pushed = sel->PlaceGoal(f);
  ASSERT_TRUE(pushed);
  EXPECT_GT(pushed->radius, 0.0f) << "the scene list is summed";
  EXPECT_GT(distanceToTarget(*pushed), distanceToTarget(*base)) << "the radius is read";
  f.cuts.clear();
  f.pos[2] += 3.0f;
  const auto moved = sel->PlaceGoal(f);
  ASSERT_TRUE(moved);
  EXPECT_NE(moved->pos, base->pos) << "the scorer's position is read";
}

// The writer's wrap: a scene row of rotation kind 2 adds its float +0x28 (row float 8) to the anchor's rotation, so a row can
// push it out of [0, 360); the writer brings it back by one turn. Relation to the same row without the offset.
TEST(GoalAnchor, RotationIsWrappedIntoOneTurn) {
  std::string why;
  const auto exe = OpenExe(&why);
  if (!exe) GTEST_SKIP() << why;
  const Case& c = kCases[0];
  const auto rotWith = [&](float offset) {
    pes::FixDemoTable t;
    t.goalSceneRows.resize(c.sceneId & 0xFFFF);
    t.goalSceneRows.back().head = {0, 0, 1, 1, 2};
    t.goalSceneRows.back().floats[8] = offset;
    std::string err;
    const pes::PesVfs* vfs = InstallVfs(&err);
    auto sel = vfs ? pes::FixDemoSelector::Create({{pes::kFixDemoGoal, t}}, *exe, *vfs, 0, &err) : nullptr;
    const auto got = sel ? sel->PlaceGoal(FactsOf(c)) : std::nullopt;
    EXPECT_TRUE(got) << err;
    return got ? got->rotYDeg : -1.0f;
  };
  const float base = rotWith(0.0f);
  ASSERT_GE(base, 0.0f);
  EXPECT_NEAR(rotWith(30.0f), base + 30.0f, 1e-3) << "inside the turn: unchanged";
  EXPECT_NEAR(rotWith(400.0f), base + 400.0f - 360.0f, 1e-3) << "past 360 loses a turn";
  EXPECT_NEAR(rotWith(-200.0f), base - 200.0f + 360.0f, 1e-3) << "below 0 gains a turn";
}

// A scene the table has no row for, or a slot off the pitch, has no anchor.
TEST(GoalAnchor, HasNoAnchorWithoutARowOrASlot) {
  std::string why;
  const auto exe = OpenExe(&why);
  if (!exe) GTEST_SKIP() << why;
  const Case& c = kCases[0];
  auto sel = MakeFor(*exe, c);
  pes::GoalAnchorFacts f = FactsOf(c);
  f.sceneId += 1;  // one past the table's last row
  EXPECT_FALSE(sel->PlaceGoal(f));
  f = FactsOf(c);
  f.scorerSlot = 22;
  EXPECT_FALSE(sel->PlaceGoal(f));
  f = FactsOf(c);
  f.sceneId = (pes::kFixDemoFoul << 16) | 1;  // not a goal category scene
  EXPECT_FALSE(sel->PlaceGoal(f));
}

// The table's scene row, laid into the DB as PES holds it (0x3C bytes: u8 x5, pad, f32 x12 at +8, u8 x4 at +0x38), is the
// row PES had for the captured goal's scene. A relation to the install's own table, not a pinned value: skips when the
// install's table is not the captured run's (a row's modes differ).
TEST(GoalAnchor, TheInstallsSceneRowIsTheRowPesHeld) {
  const char* root = std::getenv("PES21_ROOT");
  if (!root) GTEST_SKIP() << "PES21_ROOT not set";
  std::string err;
  const pes::PesVfs* vfs = InstallVfs(&err);
  if (!vfs) GTEST_SKIP() << err;
  const auto exe = pes::PeImage::Open(std::string(root) + "/PES2021.exe", &err);
  if (!exe) GTEST_SKIP() << err;
  const auto bytes = vfs->Read(pes::FixDemoTablePath(pes::kFixDemoGoal), &err);
  const auto table = bytes ? pes::DecodeFixDemoTable(*bytes, pes::kFixDemoGoal, &err) : std::nullopt;
  if (!table) GTEST_SKIP() << err;
  auto sel = pes::FixDemoSelector::Create({{pes::kFixDemoGoal, *table}}, *exe, *vfs, 0, &err);
  ASSERT_TRUE(sel) << err;
  PesState& s = sel->State();
  const uint64_t rows = s.rd(s.rd(pes::kFixDemoDbSlotVa, 8) + 0x448, 8);
  ASSERT_NE(rows, 0u);
  EXPECT_EQ(table->goalSceneRows.size(), table->scenes.size()) << "one row per scene";
  int compared = 0;
  for (const Case& c : kCases) {
    const uint32_t index = (c.sceneId & 0xFFFF) - 1;
    if (index >= table->goalSceneRows.size()) continue;
    const auto want = Unhex(c.rowHex);
    ASSERT_EQ(want.size(), kRowBytes);
    if (RowOf(want).head != table->goalSceneRows[index].head) continue;  // the install's table differs from the captured run's
    ++compared;
    for (size_t b = 0; b < kRowBytes; ++b) {
      if (b >= 5 && b < kRowFloats) continue;  // compiler padding: PES's copy holds stack garbage there
      EXPECT_EQ(s.rd(rows + index * kRowBytes + b, 1), want[b]) << c.name << " scene " << std::hex << c.sceneId << " byte " << b;
    }
  }
  if (compared == 0) GTEST_SKIP() << "the install's goal table matches none of the captured scenes' rows";
}

// ---- The kind-2 goal (live pid2024691, goal 1): the zone decision and the else arm ----
//
// The scorer, slot 19 (side 1, place 10: MI+0x15C8/0x15CC, the squad table's index 8), stood at z = 3.04 at the writer's first
// captured call (DC 1: zone 8, and PES's writer returned 8 on that entry, replayed on seq003). When the anchor ran (seq204)
// he stood at z = 29.56, inside the wide channel (|x| < 45.56, |z| > 26.06): zone 2, A0+0xBC = 2, the recompute 0x140471A80
// takes its else arm, and the anchor is PES's spot (radius 0, T the event spot, pos z 34.0, rotY 0). The decision tick's DC is
// not captured; the writer's result does not depend on it below clock x 3 = 162, so the test runs three values in 5..161.
const Case kKindTwo = {"H", "pid2024691/seq204", 0x300D9, 19, {F(0xC226336C), F(0x00000000), F(0x41EC7598)},
                       {F(0x3A260000), F(0x00000000), F(0x3DA83700)}, F(0x43B3A520), 3,
                       F(0x42523D70), F(0x42083D70), F(0x42580000), {F(0xC2267C0E), F(0x00000000), F(0x420E3D70)}, 0.0f,
                       "0100010300000618000000000000000000000000000000000000084200000842000008c2000008c20000000000000000000034430000344300000000",
                       {F(0xC226336C), F(0x00000000), F(0x42080000)}, 0.0f, 0};

pes::GoalAnchorFacts KindTwoFacts(const Case& c, std::array<float, 3> pos, uint32_t decisionCount) {
  pes::GoalAnchorFacts f{.scorerSlot = c.slot, .pos = pos, .vel = c.vel, .facing = c.facing, .moveMode = c.moveMode,
      .sceneId = c.sceneId};
  for (size_t k = 0; k < sizeof(kFieldBits) / sizeof(kFieldBits[0]); ++k) f.field[k] = F(kFieldBits[k]);
  f.fps = c.fps;
  f.attackDeg = {90.0f, 270.0f};  // side 1 attacks the -x end its spot is at (the captured T.x < 0), as FactsOf gives
  // A0+0x114 at seq203's entry (the recompute's pre-state; the capture is read with a streamed zstd, nothing unpacked): the
  // corner-spot and scene-pick generator the recompute draws from. Its value is the capture's own.
  f.rngState = 1124239360u;
  f.decisionCount = decisionCount;
  return f;
}

// PES's stadium cut key (the capture held 0x71) in G+0x2C0's record: +0x1C is what the scene pick 0x1404B6400 reads, +0x20 the lookup
// id 0x140476C50 and 0x140476010 read (see FixDemoSelector::Create).
void SetStadiumCutKey(pes::FixDemoSelector& sel) {
  constexpr uint64_t kWorldSlotVa = 0x1436F3DC8, kWorldTimeScale = 0x2C0, kStadiumCutKey = 0x71;
  PesState& st = sel.State();
  const uint64_t record = st.rd(st.rd(kWorldSlotVa, 8) + kWorldTimeScale, 8);
  for (const uint64_t field : {0x1C, 0x20}) st.wr(record + field, kStadiumCutKey, 4);
}

// seq203's scorer: slot-19 man +0x55C (PES axes). The recompute tick ran on this position (policy 6: its own pre-state).
const std::array<float, 3> kSeq203ManPos = {F(0xC2267C0E), F(0x00000000), F(0x41D18EBC)};

// What PES's scene pick had of this goal at seq203's entry (docs/ports/pes-port-CutLane7.md 8.1): the event's facts, the category table
// 0x1437F5D58 and the session's random stream Random1000 (0x1437F6340: its seed at +0x10, its phase at +0x20).
void LoadSeq203PickState(pes::FixDemoSelector& sel) {
  SetStadiumCutKey(sel);
  sel.BeginEvent({.stadium = 0x52, .subjectSide = 1, .eventX = F(0xC2163D70), .eventY = 0.0f, .eventZ = F(0x42003D70), .eventPlayerSide = 1,
                  .eventPlayerSlot = 8, .goalDiff = -1});
  constexpr uint64_t kCategoryTableVa = 0x1437F5D58, kRandom1000Va = 0x1437F6340;
  constexpr std::array<uint32_t, 11> kCategories = {2, 13, 2, 12, 9, 13, 14, 3, 9, 2, 2};
  PesState& st = sel.State();
  for (size_t i = 0; i < kCategories.size(); ++i) st.wr(kCategoryTableVa + 4 * i, kCategories[i], 4);
  st.wr(kRandom1000Va + 0x10, 0x13CC6EFD, 4);
  st.wr(kRandom1000Va + 0x20, 0x280, 4);
}

// The two ticks PES runs for this goal (docs/re/pes-re-goal-anchor-feed.md section 2). Tick A is the DemoInfo tick that runs the
// recompute 0x140471A80 (real call seq203, the scorer at z 26.19) and writes the celebration spot. Tick B is the anchor 0x140474F00
// (real call seq204, the scorer at z 29.56, in the wide channel), which reads the scorer's position of its own tick. PES's spot is
// (-41.6211472, 0, 35.56) and its anchor (-41.5502167, 0, 34).
TEST(GoalAnchorKindTwo, WideChannelScorerTakesTheElseArmAndEqualsPes) {
  std::string why;
  const auto exe = OpenExe(&why);
  if (!exe) GTEST_SKIP() << why;
  for (uint32_t dc : {5u, 100u, 161u}) {
    pes::FixDemoTable table;
    auto sel = MakeInstalled(*exe, &table, &why);
    ASSERT_TRUE(sel) << why;
    LoadSeq203PickState(*sel);
    const auto armed = sel->ArrangeGoal(KindTwoFacts(kKindTwo, kSeq203ManPos, dc));
    ASSERT_TRUE(armed) << "DC " << dc;
    EXPECT_EQ(armed->bc, 2u) << "DC " << dc;
    EXPECT_EQ(armed->radius, kKindTwo.radius) << "DC " << dc;
    EXPECT_EQ(armed->sceneId, kKindTwo.sceneId) << "DC " << dc << " A0+8 (the scene the anchor reads its row by)";
    for (int i = 0; i < 3; ++i) EXPECT_EQ(armed->target[i], kKindTwo.target[i]) << "DC " << dc << " T[" << i << "]";
    const auto got = sel->AnchorGoal(KindTwoFacts(kKindTwo, kKindTwo.pos, dc));
    ASSERT_TRUE(got) << "DC " << dc;
    for (int i = 0; i < 3; ++i) EXPECT_EQ(got->pos[i], kKindTwo.wantPos[i]) << "DC " << dc << " pos[" << i << "]";
    EXPECT_EQ(got->rotYDeg, kKindTwo.wantRotY) << "DC " << dc;
  }
}

// The recompute tick alone (real call seq203): the scorer's run object holds PES's celebration spot at +0x18 afterwards. The run
// table (G+0x21E8, 0x28-byte entries whose first qword is the object) and the target's offset are PES's layout.
TEST(GoalAnchorKindTwo, RecomputeTickWritesTheCelebrationSpotIntoTheScorersRunObject) {
  std::string why;
  const auto exe = OpenExe(&why);
  if (!exe) GTEST_SKIP() << why;
  constexpr uint64_t kWorldSlotVa = 0x1436F3DC8, kWorldRunTable = 0x21E8, kWorldTableStride = 0x28, kRunTarget = 0x18;
  auto sel = MakeFor(*exe, kKindTwo);
  ASSERT_TRUE(sel) << why;
  SetStadiumCutKey(*sel);
  ASSERT_TRUE(sel->ArrangeGoal(KindTwoFacts(kKindTwo, kSeq203ManPos, 5)));
  PesState& st = sel->State();
  const uint64_t run = st.rd(st.rd(kWorldSlotVa, 8) + kWorldRunTable + kKindTwo.slot * kWorldTableStride, 8);
  for (int i = 0; i < 3; ++i) EXPECT_EQ(st.rdf(run + kRunTarget + 4 * i), kKindTwo.target[i]) << "T[" << i << "]";
}

// The writer's zone decides BC; the default arm's BC is 8, so a zone-8 scorer cannot tell a fed writer from none. These
// scorers are in zones 4 and 5, where PES's writer answers something else. PES's answers come from replaying the writer
// (0x1404B88B0) on the captured DC-1 entry of seq003 with only the scorer's man position poked (scratch oracle
// poke_bc.py, CutsceneAnchor 2: (60, 0) -> 4, (-60, 0) -> 4, (0, 0) -> 5). Without the writer call BC stays 8.
TEST(GoalAnchorKindTwo, NarrowChannelScorerIsZoneEightAsTheDefaultIs) {
  // The same man at the writer's first captured call (DC 1, x -41.553, z 3.039: seq003's slot 19). PES's writer answers 8, the
  // default: this case does not tell a fed writer from none.
  std::string why;
  const auto exe = OpenExe(&why);
  if (!exe) GTEST_SKIP() << why;
  auto sel = MakeFor(*exe, kKindTwo);
  ASSERT_TRUE(sel) << why;
  const auto bc = sel->ZoneDecision(KindTwoFacts(kKindTwo, {F(0xC2263646), F(0x00000000), F(0x40427EFA)}, 1), 1);
  ASSERT_TRUE(bc);
  EXPECT_EQ(*bc, 8u);
}
// The scorer where PES held him when the anchor ran (seq204: x -41.55, z 29.56, the wide channel). PES's writer answers 2 at
// that position (the replay of seq003's entry with the position poked: (-41.5, 30) -> 2). GF's arena must answer 2 too, at any
// decision count in 5..161 (below clock x 3 = 162).
TEST(GoalAnchorKindTwo, WideChannelScorerIsZoneTwoAsPes) {
  std::string why;
  const auto exe = OpenExe(&why);
  if (!exe) GTEST_SKIP() << why;
  for (uint32_t dc : {5u, 100u, 161u}) {
    auto sel = MakeFor(*exe, kKindTwo);
    ASSERT_TRUE(sel) << why;
    const auto bc = sel->ZoneDecision(KindTwoFacts(kKindTwo, kKindTwo.pos, dc), dc);
    ASSERT_TRUE(bc) << "DC " << dc;
    EXPECT_EQ(*bc, 2u) << "DC " << dc;
  }
}

TEST(GoalAnchorKindTwo, PastTheLineAndCentreScorersAreNotZoneEight) {
  // PES's writer on the same entry with only the scorer's position poked (scratch oracle poke_bc.py, CutsceneAnchor 2): (60, 0)
  // -> 4, (-60, 0) -> 4, (0, 0) -> 5. The default is 8, so these tell a fed writer from none.
  std::string why;
  const auto exe = OpenExe(&why);
  if (!exe) GTEST_SKIP() << why;
  struct Spot {
    std::array<float, 3> pos;
    uint32_t wantBc;
  };
  const Spot kSpots[] = {{{60.0f, 0.0f, 0.0f}, 4u}, {{-60.0f, 0.0f, 0.0f}, 4u}, {{0.0f, 0.0f, 0.0f}, 5u}};
  for (const Spot& s : kSpots) {
    auto sel = MakeFor(*exe, kKindTwo);
    ASSERT_TRUE(sel) << why;
    const auto bc = sel->ZoneDecision(KindTwoFacts(kKindTwo, s.pos, 1), 1);
    ASSERT_TRUE(bc) << "pos " << s.pos[0] << "," << s.pos[2];
    EXPECT_EQ(*bc, s.wantBc) << "pos " << s.pos[0] << "," << s.pos[2];
  }
}


// ---- The goal run object's gate 0x140472640 (the DemoInfo state 2 wait), on the arena of PlaceGoal ----
//
// The scorer as PES held him at the frame two goals' gates had opened (cut_anchor_write_47D280 snapshots pid2621613/seq1531, case A
// = g4, and pid132854/seq2151, case B; read by script: his anime record's class byte +1 and +0x54, as floats' bits; position and
// facing are the anchor cases'). A is 15.8 m from the spot with a radius of 13.5 m: PES's run-object timer decided it. B is 21.1 m
// from the spot inside a radius of 28.8 m and faces it within 26 degrees: the distance decided it.
struct GateScorer {
  size_t anchorCase;
  uint8_t animeClass;
  uint32_t speedBits;
};
constexpr GateScorer kGateA = {0, 74, 0x41DF5EFF}, kGateB = {1, 73, 0x416002DC};
constexpr uint8_t kShootClass = 10;  // PES's anime class SHOOT: in neither class set the gate's tail accepts

pes::GoalGateFacts GateFacts(const GateScorer& g) {
  const Case& c = kCases[g.anchorCase];
  pes::GoalGateFacts f{.pos = c.pos, .facing = c.facing, .animeClass = g.animeClass, .animeSpeed = F(g.speedBits)};
  return f;
}

// A selector with the goal of kCases[g.anchorCase] placed on the install's tables; null (with the skip reason in *why) without them.
std::unique_ptr<pes::FixDemoSelector> PlacedGoal(const pes::PeImage& exe, const GateScorer& g, pes::FixDemoTable* table, std::string* why) {
  auto sel = MakeInstalled(exe, table, why);
  if (!sel) return nullptr;
  const Case& c = kCases[g.anchorCase];
  const Oracle& o = kOracle[g.anchorCase];
  for (const auto& [cut, row] : o.picks) sel->RestorePick(cut, row);
  if (!sel->PlaceGoal(FactsOf(c, o))) {
    *why = "the install's goal table has no row for the scene";
    return nullptr;
  }
  return sel;
}

// The 1-based call on which the gate answers true, 0 if it does not within `limit` calls.
unsigned CallsToOpen(pes::FixDemoSelector& sel, const pes::GoalGateFacts& f, unsigned limit) {
  for (unsigned call = 1; call <= limit; ++call)
    if (sel.GoalGateReady(f)) return call;
  return 0;
}

// Every GoalGate test needs the install; they skip together.
#define GATE_SETUP(g, sel)                                    \
  std::string why;                                            \
  const auto exe = OpenExe(&why);                             \
  if (!exe) GTEST_SKIP() << why;                              \
  pes::FixDemoTable table;                                    \
  auto sel = PlacedGoal(*exe, g, &table, &why);               \
  if (!sel) GTEST_SKIP() << why

// A scorer outside the radius waits for the run object's timer: four seconds of PES frames (A0+0x14, 0x14047A710), the 216th
// call of the gate. (g4's logged gate was 215 on PES's poll: the gate call of the DemoInfo's creation frame comes before the
// timeline's first tick, gf_match.cpp step().)
TEST(GoalGate, ScorerOutsideTheRadiusWaitsForTheTimer) {
  GATE_SETUP(kGateA, sel);
  const unsigned frames = static_cast<unsigned>(kCases[kGateA.anchorCase].fps) * 4;
  EXPECT_EQ(CallsToOpen(*sel, GateFacts(kGateA), 400), frames);
}

// A scorer inside the radius and facing the spot opens it at once (g2's logged gate opened 213 frames in, before its timer).
TEST(GoalGate, ScorerInsideTheRadiusAndFacingTheSpotOpensAtOnce) {
  GATE_SETUP(kGateB, sel);
  EXPECT_EQ(CallsToOpen(*sel, GateFacts(kGateB), 400), 1u);
}

// Facing away (more than 30 degrees off the bearing to the spot) clears it again each call: only the timer opens it.
TEST(GoalGate, ScorerFacingAwayHoldsTheGateUntilTheTimer) {
  GATE_SETUP(kGateB, sel);
  pes::GoalGateFacts f = GateFacts(kGateB);
  f.facing += 90.0f;
  EXPECT_EQ(CallsToOpen(*sel, f, 400), static_cast<unsigned>(kCases[kGateB.anchorCase].fps) * 4);
}

// What he is doing counts: a scorer still shooting (anime class SHOOT) holds it, a runner does not.
TEST(GoalGate, ScorerStillShootingHoldsTheGateUntilTheTimer) {
  GATE_SETUP(kGateB, sel);
  pes::GoalGateFacts f = GateFacts(kGateB);
  f.animeClass = kShootClass;
  EXPECT_EQ(CallsToOpen(*sel, f, 400), static_cast<unsigned>(kCases[kGateB.anchorCase].fps) * 4);
}

// The gate runs on the scorer of each frame: he arrives after 100 frames and it opens on the next call, the timer counting on.
TEST(GoalGate, OpensTheFrameTheScorerArrives) {
  GATE_SETUP(kGateB, sel);
  pes::GoalGateFacts away = GateFacts(kGateB);
  away.pos[0] += 200.0f;
  constexpr unsigned kWaited = 100;
  for (unsigned i = 0; i < kWaited; ++i) ASSERT_FALSE(sel->GoalGateReady(away)) << "call " << i + 1;
  EXPECT_TRUE(sel->GoalGateReady(GateFacts(kGateB)));
}

// It latches: once open the run object's ready byte stays set, whatever the scorer does next (PES copies it every frame).
TEST(GoalGate, StaysOpenOnceOpened) {
  GATE_SETUP(kGateB, sel);
  ASSERT_TRUE(sel->GoalGateReady(GateFacts(kGateB)));
  pes::GoalGateFacts away = GateFacts(kGateB);
  away.pos[0] += 200.0f;
  away.animeClass = kShootClass;
  EXPECT_TRUE(sel->GoalGateReady(away));
}

// Before a goal is placed there is no run object: the gate is closed.
TEST(GoalGate, IsClosedBeforeAGoalIsPlaced) {
  std::string why;
  const auto exe = OpenExe(&why);
  if (!exe) GTEST_SKIP() << why;
  pes::FixDemoTable table;
  auto sel = MakeInstalled(*exe, &table, &why);
  if (!sel) GTEST_SKIP() << why;
  EXPECT_FALSE(sel->GoalGateReady(GateFacts(kGateB)));
}

// ---- The foul run object's gate 0x14047EB00 ----
//
// PES's foul object counts down from fps x 3 (0x14047FEB0); each frame the gate opens it once the count is down to the integer
// frame rate (0x141E532E0 returns 0x14351AE50) and the referee is within 5 m of the fouler (2 m between the fouler and the
// fouled man for the scenes 0x20015..0x20018). Ordinary foul scene 0x20008.
constexpr uint32_t kFoulScene = 0x20008, kFoulerSlot = 3, kVictimSlot = 14;
constexpr float kFps = 54.0f;

pes::FoulGateStart FoulStart(uint32_t scene = kFoulScene) {
  pes::FoulGateStart s{.sceneId = scene, .foulerSlot = kFoulerSlot, .victimSlot = kVictimSlot, .fps = kFps};
  return s;
}

pes::FoulGateFacts FoulFacts(float refereeDistance, float victimDistance) {
  pes::FoulGateFacts f{.foulerPos = {10.0f, 0.0f, 10.0f}, .victimPos = {10.0f + victimDistance, 0.0f, 10.0f},
      .refereePos = {10.0f, 0.0f, 10.0f + refereeDistance}};
  return f;
}

unsigned FoulCallsToOpen(pes::FixDemoSelector& sel, const pes::FoulGateFacts& f, unsigned limit) {
  for (unsigned call = 1; call <= limit; ++call)
    if (sel.FoulGateReady(f)) return call;
  return 0;
}

#define FOUL_SETUP(sel, scene)                                \
  std::string why;                                            \
  const auto exe = OpenExe(&why);                             \
  if (!exe) GTEST_SKIP() << why;                              \
  pes::FixDemoTable table;                                    \
  auto sel = MakeInstalled(*exe, &table, &why);               \
  if (!sel) GTEST_SKIP() << why;                              \
  sel->BeginFoulGate(FoulStart(scene))

// With the referee at the fouler the gate opens when the countdown is down to the frame rate: call 3 x fps - fps (the count
// decrements before the test, so the 108th call sees 54, which is not above the frame rate).
TEST(FoulGate, OpensWhenTheCountdownIsDownToTheFrameRateWithTheRefereeAtTheFouler) {
  FOUL_SETUP(sel, kFoulScene);
  EXPECT_EQ(FoulCallsToOpen(*sel, FoulFacts(1.0f, 10.0f), 400), static_cast<unsigned>(2 * kFps));
}

// A referee 20 m away holds it: the countdown runs out (call 3 x fps, count 0 skips the tests) and PES opens it then.
TEST(FoulGate, ARefereeFarFromTheFoulerHoldsItUntilTheCountdownRunsOut) {
  FOUL_SETUP(sel, kFoulScene);
  EXPECT_EQ(FoulCallsToOpen(*sel, FoulFacts(20.0f, 10.0f), 400), static_cast<unsigned>(3 * kFps));
}

// The scenes 0x20015..0x20018 test the fouler against the fouled man instead (2 m): far apart holds, together opens.
TEST(FoulGate, ExciteScenesWaitForTheTwoMenToBeWithinTwoMetres) {
  {
    FOUL_SETUP(sel, 0x20016);
    EXPECT_EQ(FoulCallsToOpen(*sel, FoulFacts(1.0f, 10.0f), 400), static_cast<unsigned>(3 * kFps));
  }
  {
    FOUL_SETUP(sel, 0x20016);
    EXPECT_EQ(FoulCallsToOpen(*sel, FoulFacts(20.0f, 1.0f), 400), static_cast<unsigned>(2 * kFps));
  }
}

// It latches too.
TEST(FoulGate, StaysOpenOnceOpened) {
  FOUL_SETUP(sel, kFoulScene);
  ASSERT_GT(FoulCallsToOpen(*sel, FoulFacts(1.0f, 10.0f), 400), 0u);
  EXPECT_TRUE(sel->FoulGateReady(FoulFacts(50.0f, 50.0f)));
}

// The scene list: PES's builder 0x140477BC0 (the pick 0x140475A90 and the list around it) run on GF's arena from the facts GF has.
// Goal A (pid2621613, the builder's own call at seq1532 over seq1531's memory; tools/dev/cutscene/goal_event_calls.py): the
// DemoInfo's list was {0x30034, 0x30134, 0x3011C}: the scorer's own celebration (edit-scene slot 53 of his two, 0x30034), the closing
// scene 0x30130 + A0+0x20 - 1 with A0+0x20 = 5, the lead 0x3011C. Pinned from that call (snapshot read by script): the generator at
// entry (A0+0x114 = 179127131: the snapshot's state rewound three draws, two in the builder and the one T draws, the oracle's rngPre
// above), the previous pick A0+0x13C = 0x30129, the clock 60590.0 + 616.0 (MI+0x1178 protected + MI+0x1174), the team counters (1, 1),
// MI+0x162C = {1, key 0x14} = the team-mate in slot 7 of PES's squad table, the scorer's celebration slots {53, 98}, period 1.
pes::GoalAnchorFacts SceneBuildFacts(const Case& c, const Oracle& o) {
  pes::GoalAnchorFacts f = FactsOf(c, o);
  f.sceneId = 0;
  f.cuts.clear();
  f.rngState = 179127131u;
  f.build = pes::GoalAnchorFacts::SceneBuild{1, F(0x476F1600), 0x30129, 7u, {1, 1}, {53, 98}, {}};
  // The men the builder reads (man records +0x55C / +0x564 in the snapshot): the keepers (slots 0 and 11) and the assisting man (18).
  f.build->men[0] = {F(0xC228A737), 0.0f, F(0xC0DC705D)};
  f.build->men[11] = {F(0x42164A65), 0.0f, F(0x3E85BFBF)};
  f.build->men[18] = {F(0xC202A283), 0.0f, 0.0f};
  return f;
}

TEST(GoalScenes, BuilderListsGoalAsScenesOnTheCapturedInputs) {
  std::string why;
  const auto exe = OpenExe(&why);
  if (!exe) GTEST_SKIP() << why;
  pes::FixDemoTable table;
  auto sel = MakeInstalled(*exe, &table, &why);
  if (!sel) GTEST_SKIP() << why;
  const Case& c = kCases[0];
  const Oracle& o = kOracle[0];
  for (const auto& [cut, row] : o.picks) sel->RestorePick(cut, row);
  const auto got = sel->PlaceGoal(SceneBuildFacts(c, o));
  ASSERT_TRUE(got);
  EXPECT_EQ(got->sceneId, 0x30034u);
  EXPECT_EQ(got->scenes, o.cuts);
  // The radius and the spot are computed over the builder's own list, as PES does.
  EXPECT_EQ(got->radius, c.radius);
  for (int i = 0; i < 3; ++i) EXPECT_EQ(got->target[i], c.target[i]) << "T[" << i << "]";
}

// The team counters reach the builder: on goal A's inputs a goal that leaves the scorer's side level (1-1, the captured case) picks the
// scorer's own celebration, and the same goal leaving him one behind (1-2) does not: PES's pick (0x140475A90, through the decider tests
// 0x1404770A0/0x140471590/0x140479210 over the score difference 0x140A80D10) is 0, not a goal scene. OPEN: PES then plays the list
// {0, 0, closing, lead} (the builder's list for that input); GF's PlaceGoal refuses a pick outside the goal table, so such a goal
// plays no scene until PES's handling of a 0 pick is decoded (what its anchor and radius read for scene 0).
TEST(GoalScenes, ATrailingScorersGoalDoesNotPickTheScorersCelebration) {
  std::string why;
  const auto exe = OpenExe(&why);
  if (!exe) GTEST_SKIP() << why;
  const Case& c = kCases[0];
  const Oracle& o = kOracle[0];
  const auto pickFor = [&](std::array<uint32_t, 2> score) -> uint32_t {
    pes::FixDemoTable table;
    auto sel = MakeInstalled(*exe, &table, &why);
    if (!sel) return ~0u;
    for (const auto& [cut, row] : o.picks) sel->RestorePick(cut, row);
    pes::GoalAnchorFacts f = SceneBuildFacts(c, o);
    f.build->score = score;
    const auto got = sel->PlaceGoal(f);
    return got ? got->sceneId : 0;
  };
  const uint32_t level = pickFor({1, 1});
  if (level == ~0u) GTEST_SKIP() << why;
  EXPECT_EQ(level, 0x30034u);
  EXPECT_NE(pickFor({1, 2}), level);
}

// The event facts go in before the goal's arrangement, whose else arm runs the recompute and the event builder over the arena.
// BeginEvent used to zero the whole ctx, which left the second std::map's head null, so the arrangement's map walk faulted.
// The facts are PES's: the seq204 ctx (stadium 0x52, subject and event side 1, slot 8, goal difference -1, 11 players a side).
TEST(GoalAnchorKindTwo, EventFactsBeforeTheArrangementKeepTheArenaValid) {
  std::string why;
  const auto exe = OpenExe(&why);
  if (!exe) GTEST_SKIP() << why;
  pes::FixDemoTable table;
  auto sel = MakeInstalled(*exe, &table, &why);
  ASSERT_TRUE(sel) << why;
  pes::FixDemoFacts facts{.stadium = 0x52, .subjectSide = 1, .eventX = F(0xC2267C0E), .eventZ = F(0x420E3D70),
      .eventPlayerSide = 1, .eventPlayerSlot = 8, .goalDiff = -1, .playersHome = 11, .playersAway = 11};
  sel->BeginEvent(facts);
  SetStadiumCutKey(*sel);
  const auto armed = sel->ArrangeGoal(KindTwoFacts(kKindTwo, kSeq203ManPos, 5));
  ASSERT_TRUE(armed);
  EXPECT_EQ(armed->bc, 2u);
  EXPECT_EQ(armed->radius, kKindTwo.radius);
  for (int i = 0; i < 3; ++i) EXPECT_EQ(armed->target[i], kKindTwo.target[i]) << "T[" << i << "]";
}

}  // namespace
