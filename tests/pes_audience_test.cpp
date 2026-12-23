#include <gtest/gtest.h>

#include <cmath>
#include <cstring>
#include <set>

#include "pes/audience.hpp"

namespace {

struct Blob {
  std::vector<uint8_t> b;
  template <typename T>
  size_t Put(const T& v) {
    const size_t at = b.size();
    b.resize(at + sizeof(T));
    std::memcpy(b.data() + at, &v, sizeof(T));
    return at;
  }
  void Set(size_t at, uint32_t v) { std::memcpy(b.data() + at, &v, sizeof v); }
};

// An area file with one sloped quad on side `full` (all 12 slots present, the others empty).
Blob Area(int full) {
  Blob f;
  f.Put(uint32_t(0));
  f.Put(uint32_t(0));
  const size_t slots = f.b.size();
  for (int s = 0; s < 12; ++s) f.Put(uint32_t(0));
  for (int s = 0; s < 12; ++s) {
    f.Set(slots + 4 * s, uint32_t(f.b.size()));
    const bool here = s == full * 3;
    f.Put(uint16_t(s));
    f.Put(uint16_t(here ? 1 : 0));
    if (!here) continue;
    const size_t sub = f.Put(uint32_t(0));
    f.Set(sub, uint32_t(f.b.size()));
    for (int i = 0; i < 6; ++i) f.Put(0.0f);
    f.Put(uint32_t(1));  // records
    f.Put(uint32_t(0));  // tag
    f.Put(0.5f);         // five rows
    f.Put(1.0f);         // layout 0: all home
    f.Put(0.0f);         // layout 1: all away
    // front, back, back, front: 11 m wide, rising 4 m over 5 m
    for (const pes::Vec3 c : {pes::Vec3{0, 1, 40}, pes::Vec3{0, 5, 45}, pes::Vec3{11, 5, 45}, pes::Vec3{11, 1, 40}}) f.Put(c);
    for (int i = 0; i < 8; ++i) f.Put(0.0f);
  }
  return f;
}

TEST(PesAudience, RowsCarryTheSideOfTheirSlot) {
  std::string err;
  const auto rows = pes::ParseAudienceArea(Area(2).b, &err);
  ASSERT_TRUE(rows) << err;
  ASSERT_EQ(rows->size(), 1u);
  EXPECT_EQ((*rows)[0].side, 2);
}

TEST(PesAudience, ACutFileIsRefused) {
  const Blob f = Area(0);
  std::string err;
  EXPECT_FALSE(pes::ParseAudienceArea(std::span(f.b).first(f.b.size() - 40), &err));
  EXPECT_FALSE(err.empty());
}

TEST(PesAudience, SeatsFillTheSlopeAndTheLayoutPicksTheSide) {
  std::string err;
  const auto rows = pes::ParseAudienceArea(Area(0).b, &err);
  ASSERT_TRUE(rows) << err;
  const auto home = pes::AudienceSeatsOf(*rows, 0, 14);
  const auto away = pes::AudienceSeatsOf(*rows, 1, 14);
  ASSERT_FALSE(home.empty());
  ASSERT_EQ(home.size(), away.size());
  std::set<float> heights;
  for (size_t i = 0; i < home.size(); ++i) {
    const auto& s = home[i];
    heights.insert(s.pos.y);
    EXPECT_GT(s.pos.x, 0.0f);
    EXPECT_LT(s.pos.x, 11.0f);
    // on the slope of the quad, a little below it
    const float onSlope = 1.0f + (s.pos.z - 40.0f) * 0.8f;
    EXPECT_LT(s.pos.y, onSlope);
    EXPECT_GT(s.pos.y, onSlope - 0.2f);
    EXPECT_EQ(s.away, 0);
    EXPECT_EQ(away[i].away, 1);
    EXPECT_LE(s.teamColour, 2);
    EXPECT_TRUE(away[i].teamColour == 0 || away[i].teamColour >= 3);
  }
  EXPECT_EQ(heights.size(), 5u);
  // one seat width per man in a row
  EXPECT_NEAR(float(home.size()) / 5.0f, 11.0f / 0.55f, 1.0f);
}

// A packfile with one skeleton of two bones, "a" and its child "b".
Blob Skeleton() {
  Blob f;
  const auto pad = [&](size_t to) { f.b.resize(to); };
  f.Put(uint32_t(0x57E0E057));
  pad(0x10);
  f.Put(uint8_t(8));
  pad(0x14);
  f.Put(uint32_t(2));  // sections; no predicate bytes, so their headers start at 0x40
  pad(0x40);
  const size_t names = 0xC0, data = 0x100;
  const auto section = [&](const char* name, std::initializer_list<uint32_t> words) {
    const size_t at = f.b.size();
    pad(at + 0x40);
    std::memcpy(f.b.data() + at, name, std::strlen(name));
    size_t w = at + 0x14;
    for (const uint32_t v : words) f.Set(w, v), w += 4;
  };
  // data: object at 0 (0x70 bytes), parents at 0x70, bones at 0x80, pose at 0xA0, names at 0x100
  const uint32_t fixups = 0x110, classes = fixups + 5 * 8;
  section("__classnames__", {uint32_t(names)});
  section("__data__", {uint32_t(data), fixups, classes, classes, classes + 12});
  pad(names);
  for (const char c : std::string("hkaSkeleton")) f.Put(c);
  pad(data + 0x30);
  f.Put(uint32_t(2));  // bone count
  pad(data + 0x70);
  f.Put(int16_t(-1));
  f.Put(int16_t(0));
  pad(data + 0xA0 + 16);
  f.Put(pes::Quat{0, 0, 0, 1});
  pad(data + 0xA0 + 48 + 16);
  f.Put(pes::Quat{0, 0, 1, 0});
  pad(data + 0x100);
  f.Put('a');
  f.Put('\0');
  f.Put('b');
  pad(data + fixups);
  for (const auto& [from, to] : {std::pair<uint32_t, uint32_t>{0x18, 0x70}, {0x28, 0x80}, {0x38, 0xA0}, {0x80, 0x100}, {0x90, 0x102}}) {
    f.Put(from);
    f.Put(to);
  }
  f.Put(uint32_t(0));  // the object at data + 0, its class name at the start of the names
  f.Put(uint32_t(0));
  f.Put(uint32_t(0));
  return f;
}

TEST(PesAudience, TheHavokSkeletonNamesItsBonesAndTheirPose) {
  std::string err;
  const auto bones = pes::ParseHavokSkeleton(Skeleton().b, &err);
  ASSERT_TRUE(bones) << err;
  ASSERT_EQ(bones->size(), 2u);
  EXPECT_EQ((*bones)[1].name, "b");
  EXPECT_EQ((*bones)[1].parent, 0);
  EXPECT_EQ((*bones)[1].rotation.z, 1.0f);
  const Blob f = Skeleton();
  EXPECT_FALSE(pes::ParseHavokSkeleton(std::span(f.b).first(0x150), &err));
}

TEST(PesAudience, ASlotWalksItsGraphFadingFromClipToClipUntilTheEnd) {
  const auto graph = pes::ParseTransition(R"(<Transition Name="t"><Nodes Num="4">
    <Node Id="7"><Connectors Num="1"><Connector End="9"/></Connectors></Node>
    <Node Id="9"><Connectors Num="1"><Connector End="3"/></Connectors><Anime BlendFrame="10" LoopMax="2" LoopMin="2" Name="a"/></Node>
    <Node Id="3"><Connectors Num="1"><Connector End="5"/></Connectors><Anime BlendFrame="20" LoopMax="1" LoopMin="1" Name="b"/></Node>
    <Node Id="5"></Node></Nodes></Transition>)");
  ASSERT_EQ(graph.size(), 4u);
  EXPECT_EQ(graph[2].clip, "b");
  const std::vector<int> clips = {-1, 0, 1, -1}, lengths = {100, 50};
  pes::AnimePlayer p;
  p.Play(graph, clips, lengths, 0, 5);
  EXPECT_EQ(p.clip, 0);
  EXPECT_EQ(p.blend, 5);  // taken up from elsewhere: the order's fade
  EXPECT_TRUE(p.Advance(clips, lengths, 199));
  EXPECT_EQ(p.clip, 0);  // two loops of 100 frames
  EXPECT_TRUE(p.Advance(clips, lengths, 210));
  EXPECT_EQ(p.clip, 1);
  EXPECT_EQ(p.from, 0);
  EXPECT_EQ(p.start, 200);
  EXPECT_EQ(p.blend, 20);
  EXPECT_FALSE(p.Advance(clips, lengths, 251));  // the end node
}

TEST(PesAudience, AnAnimeSetOrdersItsGraphsByModel) {
  const auto orders = pes::ParseAnimeSet(
      R"(<AnimeSet><Orders Num="2"><Order BlendFrame="15" Model="1" Transition="b"/><Order BlendFrame="90" Model="0" Transition="a"/></Orders></AnimeSet>)");
  ASSERT_EQ(orders.size(), 2u);
  EXPECT_EQ(orders[0].transition, "a");
  EXPECT_EQ(orders[1].blendFrames, 15);
}

}  // namespace
