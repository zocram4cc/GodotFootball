#include <gtest/gtest.h>

#include <algorithm>
#include <set>

#include "pes/officials/draw.hpp"

// What 0x141551080 left when it was run from these states of its generator. In 200 such runs ours drew the same five every time.
TEST(Officials, DrawnAsPesDrawsThem) {
  const auto state = [](uint32_t n) { return pes::GeneratorState{n * 2654435761u + 7, n * 40503u + 362436069, 521288629 ^ (n << 13), 88675123 + n * 99991}; };
  EXPECT_EQ(pes::DrawOfficials(state(0)), (pes::OfficialsOfMatch{8, 23, 6, 22, 25}));
  EXPECT_EQ(pes::DrawOfficials(state(1)), (pes::OfficialsOfMatch{20, 5, 6, 31, 17}));
  EXPECT_EQ(pes::DrawOfficials(state(2)), (pes::OfficialsOfMatch{17, 33, 31, 1, 4}));
  EXPECT_EQ(pes::DrawOfficials(state(3)), (pes::OfficialsOfMatch{10, 20, 8, 31, 3}));
}

TEST(Officials, EveryoneOfThePoolRefereesAsOftenAndNobodyElse) {
  constexpr int kDraws = 50000, kPool = 25;
  std::array<int, pes::kOfficialCount + 1> led{};
  for (int seed = 1; seed <= kDraws; ++seed) {
    const auto drawn = pes::ChooseOfficials(seed, {});
    ASSERT_EQ(std::set<uint32_t>(drawn.begin(), drawn.end()).size(), drawn.size()) << seed;
    ++led[drawn[0]];
  }
  for (uint32_t id = 1; id <= pes::kOfficialCount; ++id) {
    const bool left_out = (id > 10 && id <= 15) || (id > 25 && id <= 30);
    if (left_out) EXPECT_EQ(led[id], 0) << id;
    else EXPECT_NEAR(led[id], kDraws / kPool, kDraws / kPool / 8) << id;  // five and a half standard deviations
  }
}

TEST(Officials, ThoseAskedForServeAndNobodyTwice) {
  for (int seed = 0; seed < 2000; ++seed) {
    const auto drawn = pes::ChooseOfficials(seed, {});
    EXPECT_EQ(pes::ChooseOfficials(seed, {0, 13, 0})[1], 13u);
    const auto with = pes::ChooseOfficials(seed, {drawn[1], 0, 0});  // asked for as the referee, drawn as an assistant
    EXPECT_EQ(with[0], drawn[1]);
    EXPECT_EQ(std::set<uint32_t>(with.begin(), with.end()).size(), with.size()) << seed;
  }
}
