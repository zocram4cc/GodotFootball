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

}  // namespace
