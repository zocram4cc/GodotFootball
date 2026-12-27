// The file that gives players skills of ours (src/pes/player_skills).
#include <gtest/gtest.h>

#include "pes/player_skills/skills.hpp"

using namespace pes::player_skills;

TEST(PlayerSkills, ALineGivesAPlayerHisSkills) {
  const SkillList list = ReadSkillList("# who runs all out\n115: All Out\n\n  7 :all out   # and he\r\n");
  EXPECT_TRUE(list.problems.empty());
  ASSERT_EQ(list.of_player.size(), 2u);
  EXPECT_TRUE(Has(list.of_player.at(115), Skill::kAllOut));
  EXPECT_TRUE(Has(list.of_player.at(7), Skill::kAllOut));
}

TEST(PlayerSkills, NeverTouchesACardOfPes) {
  for (const auto& [player, skills] : ReadSkillList("1: All Out").of_player) EXPECT_EQ(skills & kPesSkills, 0u);
}

TEST(PlayerSkills, NamesWhatItDoesNotUnderstandAndKeepsTheRest) {
  const SkillList list = ReadSkillList("12: All Out, Flying, sweeper keeper\nMessi: All Out\n13 All Out\n4294967296: All Out\n14: All Out");
  EXPECT_EQ(list.problems, (std::vector<std::string>{"line 1: no skill \"Flying\"", "line 2: \"Messi\" is no player's number", "line 3: no colon after the player's number",
                                                     "line 4: \"4294967296\" is no player's number"}));
  EXPECT_EQ(list.of_player.size(), 2u);
}

TEST(PlayerSkills, APlayerNamedTwiceHasBoth) { EXPECT_EQ(ReadSkillList("9: All Out\n9: All Out").of_player.size(), 1u); }

TEST(PlayerSkills, WhatHasNoBitStandsBesideTheSkills) {
  const SkillList list = ReadSkillList("7: star, All Out, celebration of 7511\n8: Celebration of 1631\n8: Celebration of 815");
  EXPECT_TRUE(list.problems.empty());
  EXPECT_EQ(list.stars, (std::unordered_set<uint32_t>{7}));
  EXPECT_EQ(list.celebration_of, (std::unordered_map<uint32_t, uint32_t>{{7, 7511}, {8, 815}}));  // the last line counts
  EXPECT_EQ(list.of_player.size(), 1u);
}

// PES has a scene for 35 players only; another number would be read, asked for and silently give nothing.
TEST(PlayerSkills, ACelebrationOfAManPesHasNoneOfIsNamed) {
  const SkillList list = ReadSkillList("7: Celebration of 7512, Celebration of Messi, Celebration 7511");
  EXPECT_EQ(list.problems, (std::vector<std::string>{"line 1: PES has no goal celebration of \"7512\"",
                                                     "line 1: PES has no goal celebration of \"Messi\"", "line 1: no skill \"Celebration 7511\""}));
  EXPECT_TRUE(list.celebration_of.empty());
}

// PES's skill word has 23 bits to spare: a card too many, or two on one bit, would silently give a man another card's rule.
TEST(PlayerSkills, EveryCardHasABitOfItsOwn) {
  const SkillList list = ReadSkillList(
      "1: All Out, Sweeper Keeper, Feint Artist, Lurker, Storming Full Back, Thunder Free Kick, Joga Bonito, Step Master, Cut-in Touch, Curl Master\n"
      "1: Show Fall, Sole Trap, Roulette Touch, Chapeau Touch, Sombrero Touch, Turning Lean, Raw Strike, Box Crosser, Eighth Move, Switch Turn\n"
      "1: Nedved Drive, Outside Touch, Robben Drive");
  EXPECT_TRUE(list.problems.empty());
  EXPECT_EQ(list.of_player.at(1), ~kPesSkills);
}
