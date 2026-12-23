#include "pes/turf.hpp"

#include <cmath>
#include <gtest/gtest.h>

// The pose recovered from a PES TV frame (stadium 29); half the screen is about 7 m tall at its bottom edge.
TEST(PesTurf, NoGrassAtTheTvCamera) {
  const float tanHalf = std::tan(23.26f * 0.5f * 3.14159265f / 180.0f);
  EXPECT_FALSE(pes::TurfFocus({38.3f, 19.26f, 37.1f}, {0.055f, -0.376f, -0.925f}, {0.022f, 0.926f, -0.375f}, tanHalf));
}

// 45 degrees down with a 90 degree angle: the bottom edge looks straight down.
TEST(PesTurf, FocusIsUnderTheBottomEdge) {
  const float s = std::sqrt(0.5f);
  const auto at = pes::TurfFocus({3.0f, 1.0f, 4.0f}, {0.0f, -s, -s}, {0.0f, s, -s}, 1.0f);
  ASSERT_TRUE(at);
  EXPECT_NEAR(at->x, 3.0f, 1e-4f);
  EXPECT_NEAR(at->z, 4.0f, 1e-4f);
}

TEST(PesTurf, NoGrassWhenTheBottomEdgeMissesTheGround) {
  const float s = std::sqrt(0.5f);
  EXPECT_FALSE(pes::TurfFocus({0, 1, 0}, {0, s, -s}, {0, s, s}, 0.2f));
}
