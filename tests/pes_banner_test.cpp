#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <string>

#include "pes/banner.hpp"

namespace {

pes::Picture Solid(uint8_t r, uint8_t g, uint8_t b, uint8_t a) { return {1, 1, {r, g, b, a}}; }

std::array<uint8_t, 3> At(const pes::Picture& p, int x, int y) {
  const size_t i = (size_t(y) * p.width + x) * 4;
  return {p.rgba[i], p.rgba[i + 1], p.rgba[i + 2]};
}

// The lettering comes out as its own colour, so a test sees which one was taken: red for "b", blue for "w".
pes::Picture Load(const std::string& name) {
  if (name.starts_with("b2_txt_b")) return Solid(255, 0, 0, 255);
  if (name.starts_with("b2_txt_w")) return Solid(0, 0, 255, 255);
  return {};  // no patterns: white cloth
}

std::array<pes::BannerTeam, 2> Teams() {
  std::array<pes::BannerTeam, 2> teams;
  const uint8_t black[3] = {0, 0, 0}, white[3] = {255, 255, 255};
  for (int k = 0; k < 3; ++k) teams[0].colour[0][k] = white[k], teams[1].colour[0][k] = black[k];
  return teams;
}

// banner2 is one team over the other; each takes the lettering that reads on its own first colour.
TEST(PesBanner, EachTeamTakesTheInkItsColourCallsFor) {
  const auto atlases = pes::ComposeBanners(Teams(), Load);
  const pes::Picture& two = atlases[1];
  ASSERT_EQ(two.width, 512);
  ASSERT_EQ(two.height, 1024);
  EXPECT_EQ(At(two, 256, 64), (std::array<uint8_t, 3>{255, 0, 0}));   // home, bright cloth: dark "b"
  EXPECT_EQ(At(two, 256, 576), (std::array<uint8_t, 3>{0, 0, 255}));  // away, dark cloth: light "w"
}

// PES squeezes a team's colour into 40..230 before it paints the cloth with it.
TEST(PesBanner, ClothIsNeverBlackOrWhite) {
  const auto atlases = pes::ComposeBanners(Teams(), [](const std::string&) { return pes::Picture(); });
  EXPECT_EQ(At(atlases[1], 0, 0), (std::array<uint8_t, 3>{230, 230, 230}));
  EXPECT_EQ(At(atlases[1], 0, 512), (std::array<uint8_t, 3>{40, 40, 40}));
}

// A slot's picture paints by its alpha: an untouched cloth shows the pattern tinted, not replaced.
TEST(PesBanner, PatternsPaintOverByAlpha) {
  auto teams = Teams();
  const auto atlases = pes::ComposeBanners(teams, [](const std::string& name) {
    return name == "banner_pattern_01" ? Solid(255, 255, 255, 128) : pes::Picture();
  });
  // Pictures the install lacks paint nothing; only the first pattern, half through, over the white canvas.
  const auto top = At(atlases[0], 10, 10);
  EXPECT_NEAR(top[0], (230 * 128 + 255 * 127) / 255, 1);
  const auto bottom = At(atlases[0], 10, 600);
  EXPECT_NEAR(bottom[0], (40 * 128 + 255 * 127) / 255, 1);
}

}  // namespace
