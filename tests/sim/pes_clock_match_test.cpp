// The PES clock inside a live match: half length by phase, the once-per-half
// stoppage formula, the freeze during a stoppage and the state-completion
// transition - the divergences docs/re/pes-re-tactics-clock.md 8 lists.

#include <gtest/gtest.h>

#include "pes_match_constants.hpp"

#include <cmath>

#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <optional>
#include <string>

#include "onthepitch/match.hpp"
#include "onthepitch/matchsetup.hpp"
#include "onthepitch/pesball.hpp"
#include "onthepitch/pesjudge.hpp"
#include "onthepitch/peskeeper.hpp"
#include "onthepitch/pesstamina.hpp"
#include "onthepitch/pesstoppage.hpp"
#include "onthepitch/pesrandom.hpp"
#include "onthepitch/pesclock.hpp"
#include "rig/rig.hpp"
#include "pes/exe.hpp"
#include "pes/vfs.hpp"
#include "simcontext.hpp"
#include "../pes_install.hpp"

namespace {

constexpr int HOME_TEAM = 1, AWAY_TEAM = 2;
constexpr unsigned int SEED = 1000;
constexpr int SHORT_MATCH_MINUTES = 2;

// The player skeleton comes from the user's PES install, without which a Match
// cannot be built at all.
using pestest::SharedRig;

// PES 2021's ball physics constants, from the user's install (docs/re/
// pes-re-ball-contact.md 6). Required by every Match, like the clock's.
const pes::PesBallConstants* SharedBallConstants() { return pestest::Pointer(pestest::SharedPesMatchConstants().ball); }

// PES 2021's restart timings (docs/re/pes-re-foul-choreography.md 9).
const pes::CarrierConstants* SharedCarrierConstants() { return pestest::Pointer(pestest::SharedPesMatchConstants().carrier); }

const pes::StoppageConstants* SharedStoppageConstants() { return pestest::Pointer(pestest::SharedPesMatchConstants().stoppage); }

// PES 2021's set-piece taker wait (docs/re/pes-re-setpiece-choreography.md 9
// item 2): the corner/free-kick/penalty gates read from the exe.
const pes::SetPieceTakerConstants* SharedSetPieceTakerConstants() { return pestest::Pointer(pestest::SharedPesMatchConstants().setPieceTaker); }

#define REQUIRE_RIG()                                                                    \
  if (!SharedRig()) GTEST_SKIP() << "PES21_ROOT not set: the player skeleton comes from PES"; \
  if (!SharedBallConstants())                                                            \
    GTEST_SKIP() << "constant_match.bin/exe: ball physics constants unavailable"; \
  if (!SharedStoppageConstants())                                               \
    GTEST_SKIP() << "PES2021.exe: stoppage constants unavailable"; \
  if (!SharedCarrierConstants())                                                 \
    GTEST_SKIP() << "PES2021.exe: carrier constants unavailable"; \
  if (!SharedSetPieceTakerConstants())                                         \
    GTEST_SKIP() << "PES2021.exe: set-piece taker constants unavailable"


// PES 2021's clock constants, read from the user's install (the time-up gate and
// the stoppage rule are PES's own: docs/re/pes-re-clock-live.md 8).
const pes::PesClockConstants* SharedClockConstants() { return pestest::Pointer(pestest::SharedPesMatchConstants().clock); }

}  // namespace

// The clock's exe-derived constants come from the install, not from code.
TEST(PesClockInMatch, ClockConstantsAreExeDerived) {
  REQUIRE_RIG();
  blunted::Database db;
  ASSERT_TRUE(db.LoadSqlScript(GF_SOURCE_DIR "/assets/fixtures/teams.sql"));
  SetDB(&db);
  MatchSetup setup{.homeTeamDbId = HOME_TEAM, .awayTeamDbId = AWAY_TEAM, .seed = SEED, .durationMinutes = SHORT_MATCH_MINUTES,
      .animationDir = GF_SOURCE_DIR "/assets/gf_anims", .rig = SharedRig()};
  // The clock constants are required, like the rig: a match built without them
  // is a caller error, and there is no fallback rig either.
  setup.pesClockConstants = nullptr;
  EXPECT_THROW(Match(new MatchData(HOME_TEAM, AWAY_TEAM), setup, Properties()),
               std::runtime_error);

  REQUIRE_INSTALL(exe, "PES21_ROOT not set");
  auto c = pes::LoadPesClockConstants(*exe, &err);
  ASSERT_TRUE(c) << err;
  setup.pesClockConstants = &*c;
  auto b = pes::LoadPesBallConstants(*exe, vfs, &err);
  ASSERT_TRUE(b) << err;
  setup.pesBallConstants = &*b;
  pestest::FillMissingPesConstants(&setup);
  Match withExe(new MatchData(HOME_TEAM, AWAY_TEAM), setup, Properties());
  EXPECT_FLOAT_EQ(withExe.GetPesClockConstants().gameSpeed, 54.0f);
  EXPECT_FLOAT_EQ(withExe.GetPesBallConstants().image.tickHz, 54.0f);
  SetDB(nullptr);
}

// The ball's constants are required the same way, and they come from the
// install's constant_match.bin `ball.o` rather than from code.
TEST(PesBallInMatch, BallConstantsAreRequiredAndInstallDerived) {
  REQUIRE_RIG();
  blunted::Database db;
  ASSERT_TRUE(db.LoadSqlScript(GF_SOURCE_DIR "/assets/fixtures/teams.sql"));
  SetDB(&db);
  MatchSetup setup{.homeTeamDbId = HOME_TEAM, .awayTeamDbId = AWAY_TEAM, .seed = SEED, .durationMinutes = SHORT_MATCH_MINUTES,
      .animationDir = GF_SOURCE_DIR "/assets/gf_anims", .rig = SharedRig()};
  const pes::PesClockConstants* clockConstants = SharedClockConstants();
  ASSERT_NE(clockConstants, nullptr) << "PES2021.exe: the match clock constants are unavailable";
  setup.pesClockConstants = clockConstants;
  // Without them, the Match refuses to build, like the clock's and the rig.
  setup.pesBallConstants = nullptr;
  EXPECT_THROW(Match(new MatchData(HOME_TEAM, AWAY_TEAM), setup, Properties()),
               std::runtime_error);

  REQUIRE_INSTALL(exe, "PES21_ROOT not set");
  auto b = pes::LoadPesBallConstants(*exe, vfs, &err);
  ASSERT_TRUE(b) << err;
  setup.pesBallConstants = &*b;
  pestest::FillMissingPesConstants(&setup);
  Match withBall(new MatchData(HOME_TEAM, AWAY_TEAM), setup, Properties());
  // docs/re/pes-re-ball-constants.md 3.1/6.1: the mode-1 column.
  EXPECT_FLOAT_EQ(withBall.GetPesBallConstants()
                      .record.At(pes::BallRecordConstants::kFrictionRollSpeedMin, 1),
                  8.0f);
  EXPECT_FLOAT_EQ(withBall.GetPesBallConstants().record.boundRollMax, 7.5f);
  SetDB(nullptr);
}
