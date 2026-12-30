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

// A blade a far tile is drawn without would have been wholly under the ground: PES's VS sinks each corner by
// 0.06 m x (its distance from the focus / 12 m)^2, and the corners lie within 0.43 m of the tile's centre.
TEST(PesTurf, FarTilesLoseOnlyBladesThatAreUnderTheGround) {
  constexpr float CORNER_M = 0.43f;
  for (int cm = 0; cm < 1285; ++cm) {
    const float centre = cm * 0.01f;
    const float tallest_left_out = pes::TurfSunk(pes::TurfBand(centre));
    const float nearest = std::max(centre - CORNER_M, 0.0f) / 12.0f;
    EXPECT_LE(tallest_left_out, 0.06f * nearest * nearest) << "tile " << centre << " m from the focus";
  }
  // and the farthest tiles do lose most of a blade's height
  EXPECT_GT(pes::TurfSunk(pes::TurfBand(12.4f)), 0.05f);
}
