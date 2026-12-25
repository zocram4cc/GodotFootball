#include "pes/match_lists.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <set>

namespace {

using pes::Bytes;

void Put(Bytes& to, size_t at, std::initializer_list<uint8_t> bytes) { std::copy(bytes.begin(), bytes.end(), to.begin() + long(at)); }
void Put(Bytes& to, size_t at, const char* text) { std::memcpy(to.data() + at, text, std::strlen(text)); }

TEST(MatchLists, BallsComeInTheOrderOfTheirRecords) {
  Bytes file(2 * 140);
  Put(file, 0, {22, 0, 9, 0}), Put(file, 4, "Second");
  Put(file, 140, {4, 1, 1, 0}), Put(file, 144, "First");
  const auto balls = pes::ParseBalls(file);
  ASSERT_EQ(balls.size(), 2u);
  EXPECT_EQ(balls[0].id, 0x104);
  EXPECT_EQ(balls[0].name, "First");
  EXPECT_EQ(balls[1].name, "Second");
  EXPECT_TRUE(pes::ParseBalls(Bytes(139)).empty()) << "not a whole record";
}

TEST(MatchLists, StadiumsFollowTheOrderFile) {
  Bytes file(3 * 392);
  for (int i = 0; i < 3; ++i) Put(file, size_t(392 * i + 4), {uint8_t(10 + i)}), Put(file, size_t(392 * i + 8), i == 0 ? "Ten" : i == 1 ? "Eleven" : "Twelve");
  const Bytes order = {2, 0, 10, 0, 2, 0, 0, 0, 1, 0, 12, 0, 1, 0, 0, 0, 3, 0, 99, 0, 3, 0, 0, 0};
  const auto stadiums = pes::ParseStadiums(file, order);
  ASSERT_EQ(stadiums.size(), 2u) << "11 has no place in the order, 99 no record";
  EXPECT_EQ(stadiums[0].name, "Twelve");
  EXPECT_EQ(stadiums[1].id, 10);
}

TEST(MatchLists, ALeagueHoldsItsTeamsByPlace) {
  Bytes regulation(3 * 2352);
  Put(regulation, 8, {9, 4, 0xFF}), Put(regulation, 480, "League");
  Put(regulation, 2352 + 8, {9, 4, 0}), Put(regulation, 2352 + 480, "Its first phase");
  Put(regulation, 2 * 2352 + 8, {7, 4, 0xFF}), Put(regulation, 2 * 2352 + 480, "Without teams");
  Bytes entries(2 * 12);
  Put(entries, 0, {0xBE, 2, 0, 0, 1, 0, 0, 0, 9, 2});
  Put(entries, 12, {0xBD, 2, 0, 0, 2, 0, 0, 0, 9, 1});
  Bytes competitions(2 * 36);
  Put(competitions, 5, {9}), Put(competitions, 8, "SPAIN_D1_LEAGUE");
  Put(competitions, 36 + 5, {7}), Put(competitions, 36 + 8, "AFC_CHAMPIONS_LEAGUE");
  Bytes countries(2 * 1420);
  Put(countries, 0, {0xCA, 0x2C, 0x03}), Put(countries, 300, "SPAINLAND");
  Put(countries, 1420, {0x39, 0xB0, 0x53, 0x4A}), Put(countries, 1420 + 8, "ESPA"), Put(countries, 1420 + 300, "SPAIN");
  const auto leagues = pes::ParseLeagues(entries, regulation, competitions, countries);
  ASSERT_EQ(leagues.size(), 1u);
  EXPECT_EQ(leagues[0].name, "League");
  EXPECT_EQ(leagues[0].competition, 9);
  EXPECT_EQ(leagues[0].flag, 236) << "of the country its name begins with";
  EXPECT_EQ(leagues[0].teams, (std::vector<uint32_t>{701, 702}));
}

TEST(MatchLists, ATextIsFoundBySectionAndId) {
  Bytes file = {1, 0, 0, 0, 8, 0, 0, 0, 24, 0, 0, 0, 26, 0, 0, 0, 20, 0, 0, 0, 'S', '1', 'W', 0};
  const Bytes section = {1, 0, 0, 0, 2, 0, 0, 0, 5, 0, 0, 0, 3, 0, 2, 0, 20, 0, 0, 0, 'H', 'i', 0, 0, 0, 0};
  file.insert(file.end(), section.begin(), section.end());
  const auto texts = pes::MenuTexts::Parse(file);
  ASSERT_TRUE(texts);
  EXPECT_EQ(texts->Find(0x20005), "Hi");
  EXPECT_EQ(texts->Find(0x20006), "");
  EXPECT_EQ(texts->Find(0x10005), "");
  file.resize(30);
  EXPECT_FALSE(pes::MenuTexts::Parse(file)) << "cut off";
}

// Against the user's install: whatever pack it has, the lists hold together.
TEST(MatchLists, TheInstallsListsAreWhole) {
  const char* root = std::getenv("PES21_ROOT");
  if (!root) GTEST_SKIP() << "PES21_ROOT is not set";
  std::string error;
  pes::PesVfs vfs;
  ASSERT_TRUE(vfs.Mount(root, &error)) << error;
  const auto lists = pes::ReadMatchLists(vfs, &error);
  ASSERT_TRUE(lists) << error;
  EXPECT_FALSE(lists->balls.empty());
  EXPECT_FALSE(lists->stadiums.empty());
  EXPECT_FALSE(lists->leagues.empty());
  std::set<int> balls;
  for (const auto& ball : lists->balls) {
    EXPECT_FALSE(ball.name.empty());
    EXPECT_TRUE(balls.insert(ball.id).second) << "twice: " << ball.id;
  }
  for (const auto& league : lists->leagues) {
    EXPECT_FALSE(league.name.empty());
    EXPECT_FALSE(league.teams.empty());
  }
}

}  // namespace
