#pragma once

#include <gtest/gtest.h>

#include <memory>

#include "data/matchdata.hpp"
#include "onthepitch/match.hpp"
#include "onthepitch/matchsetup.hpp"
#include "pes_match_constants.hpp"

// One match of the fixture database's two teams on the install's rig and constants.
namespace pestest {

constexpr int kFixtureHome = 1, kFixtureAway = 2;  // assets/fixtures/teams.sql
constexpr unsigned int kFixtureSeed = 1000;

// The PES tick order, which the event stage, the team stage and MOVESTEP need.
inline Properties PesLoop() {
  Properties config;
  config.SetBool("pes_loop", true);
  return config;
}

inline std::unique_ptr<Match> MakeMatch(const Properties& config, unsigned int seed = kFixtureSeed, int minutes = 5) {
  MatchSetup setup{.homeTeamDbId = kFixtureHome, .awayTeamDbId = kFixtureAway, .seed = seed, .durationMinutes = minutes,
      .animationDir = GF_SOURCE_DIR "/assets/gf_anims", .rig = SharedRig()};
  if (!FillMissingPesConstants(&setup)) return nullptr;
  return std::make_unique<Match>(new MatchData(kFixtureHome, kFixtureAway), setup, config);
}

}  // namespace pestest

// Declares `match`; skips the test without an install.
#define REQUIRE_PES_MATCH_AT(config, seed, minutes)                                                    \
  if (!pestest::SharedRig()) GTEST_SKIP() << "PES21_ROOT not set: the player skeleton comes from PES"; \
  ASSERT_TRUE(pestest::SharedDb()) << "assets/fixtures/teams.sql";                                     \
  SetDB(pestest::SharedDb());                                                                          \
  std::unique_ptr<Match> match = pestest::MakeMatch(config, seed, minutes);                            \
  if (!match) GTEST_SKIP() << "PES2021.exe: the match constants are unavailable"

#define REQUIRE_PES_MATCH(config) REQUIRE_PES_MATCH_AT(config, pestest::kFixtureSeed, 5)
