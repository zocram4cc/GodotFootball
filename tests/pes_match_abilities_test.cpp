#include <gtest/gtest.h>

#include "pes_match_abilities.hpp"

namespace {

using namespace pes::saves;

// A man of an older game: every ability `value` but the two the game does not have.
Player OldMan(uint8_t value) {
  Player man;
  man.abilities.fill(value);
  man.abilities[kTightPossession] = man.abilities[kAggression] = std::nullopt;
  return man;
}

TEST(MatchAbilities, AManWithOneNumberThroughoutGetsThatNumber) {
  Team team;
  team.pes = 17;
  team.players = {OldMan(77)};
  EXPECT_EQ(FillMissingAbilities(team), "");
  EXPECT_EQ(team.players[0].abilities[kTightPossession], 77);
  EXPECT_EQ(team.players[0].abilities[kAggression], 77);
}

TEST(MatchAbilities, OtherwiseDribblingAndBallWinningStandInAndItIsSaid) {
  Team team;
  team.pes = 17;
  team.players = {OldMan(77)};
  team.players[0].abilities[kDribbling] = 90;
  team.players[0].abilities[kBallWinning] = 55;
  const std::string note = FillMissingAbilities(team);
  EXPECT_EQ(team.players[0].abilities[kTightPossession], 90);
  EXPECT_EQ(team.players[0].abilities[kAggression], 55);
  EXPECT_EQ(note.rfind("PES 2017 has no Tight Possession", 0), 0u) << note;
}

TEST(MatchAbilities, AWrittenNumberStays) {
  Team team;
  team.players = {OldMan(77)};
  team.players[0].abilities[kTightPossession] = 60;
  team.players[0].abilities[kDribbling] = 90;
  FillMissingAbilities(team);
  EXPECT_EQ(team.players[0].abilities[kTightPossession], 60);
}

}  // namespace
