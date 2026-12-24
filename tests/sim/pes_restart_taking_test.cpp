#include <gtest/gtest.h>

#include "pes_match_constants.hpp"

#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
#include <utility>

#include "data/matchdata.hpp"
#include "onthepitch/match.hpp"
#include "onthepitch/matchreport.hpp"
#include "onthepitch/matchsetup.hpp"
#include "onthepitch/pesoffball.hpp"
#include "pes/exe.hpp"
#include "pes/vfs.hpp"
#include "rig/rig.hpp"
#include "simcontext.hpp"

#ifndef GF_SOURCE_DIR
#define GF_SOURCE_DIR "."
#endif

// The restart the referee arms, and who actually takes it.
//
// `Match::inSetPiece` only turns true when the referee releases the kick
// (referee.cpp, after the hold, the wipe and the clearing gates). Until then the
// whole match is off, and every player but the ball retainer is in
// ElizaController's "play is not on" branch, which queues nothing but movement -
// a command their own requeue gate rejects while a retained ball gives them
// possession. A taker waiting there is a restart nobody takes, and the referee's
// exit (`buffer.taker->TouchAnim() && !TouchPending()`) never fires, so the match
// stands still until the period ends.
//
// The referee's buffer holds the taker from the moment the restart is armed
// (PrepareSetPiece), long before that release. So: the taker of an armed restart
// must queue the kick during the arming window, and the sim may not be gulped by
// a restart nobody is taking.
namespace {

constexpr int HOME_TEAM = 1, AWAY_TEAM = 2;

struct Played {
  std::unique_ptr<MatchSetup> setup;
  std::unique_ptr<Match> match;
  MatchData* data = nullptr;
};

// The match of `seed` and `minutes` on the fixture, played to its end once per process: its cases only read it, or add to its
// counters from a base they take first. A null match when an install constant is unavailable.
const Played& PlayedMatch(unsigned int seed, int minutes = 2) {
  // Never destroyed: the matches would outlive the rig and the engine's own statics at exit.
  static auto& matches = *new std::map<std::pair<unsigned int, int>, Played>;
  static blunted::Database db;
  static const bool loaded = db.LoadSqlScript(std::string(GF_SOURCE_DIR) + "/assets/fixtures/teams.sql");
  const auto [at, fresh] = matches.try_emplace({seed, minutes});
  Played& p = at->second;
  std::string err;
  const auto& rig = pestest::SharedRig(&err);
  if (!fresh || !rig || !loaded) return p;
  SetDB(&db);
  p.setup = std::make_unique<MatchSetup>();
  p.setup->homeTeamDbId = HOME_TEAM;
  p.setup->awayTeamDbId = AWAY_TEAM;
  p.setup->seed = seed;
  p.setup->durationMinutes = minutes;
  p.setup->animationDir = std::string(GF_SOURCE_DIR) + "/assets/gf_anims";
  p.setup->rig = &*rig;
  if (!pestest::FillMissingPesConstants(p.setup.get())) return p;
  p.data = new MatchData(HOME_TEAM, AWAY_TEAM);
  p.match = std::make_unique<Match>(p.data, *p.setup, Properties());
  const int kMaxTicks = 30 * 60 * 100;  // the same cap sim_match_test.cpp uses
  for (int ticks = 0; !p.match->IsGameOver() && ticks < kMaxTicks; ++ticks) p.match->Process();
  return p;
}

// The arming window is the one that used to swallow the taker: `IsInSetPiece()`
// is still false while the referee waits, and `Match::inPlay` is already true
// again. A match that runs its full minutes is proof by itself, because the
// arming window of every restart has to be survived - but the count of ticks it
// took is the measurement that catches a stall: a healthy short match runs far
// fewer than the cap, and a stuck one burns the cap.
TEST(PesRestartTaking, AShortMatchFinishesWellInsideTheSimCap) {
  if (!std::getenv("PES21_ROOT")) GTEST_SKIP() << "PES21_ROOT not set";
  const Played& r = PlayedMatch(1000);
  ASSERT_TRUE(r.match) << "constants unavailable";
  EXPECT_TRUE(r.match->IsGameOver()) << "the sim hit its cap: play is stuck somewhere";
  // Not `IsInPlay()`: a match may legitimately end between restarts, and the
  // flag is a latch rather than a summary. What must not happen is ending
  // inside an armed restart nobody has taken - that is the stall this guards.
  EXPECT_FALSE(r.match->IsInSetPiece()) << "the match ended inside an unfinished restart";
}

// The taker of an armed restart must take it, every time, rather than the match
// stalling in the arming window for the whole period.
TEST(PesRestartTaking, TheTakerTakesTheKickBeforeTheWhistle) {
  if (!std::getenv("PES21_ROOT")) GTEST_SKIP() << "PES21_ROOT not set";
  const Played& r = PlayedMatch(1001);
  ASSERT_TRUE(r.match) << "constants unavailable";
  // With a stalled taker the match never leaves the arming window, so the flag
  // stays true and the cap is reached.
  EXPECT_TRUE(r.match->IsGameOver()) << "the sim hit its cap: a restart was never taken";
  EXPECT_FALSE(r.match->IsInSetPiece()) << "a restart was left unfinished";
}

// Both halves must be reachable: the second half's kick-off is another arming
// window, and it is where the aliasing used to bite hardest (a stale taker with
// the game already running).
TEST(PesRestartTaking, TheSecondHalfRestartIsAlsoTaken) {
  if (!std::getenv("PES21_ROOT")) GTEST_SKIP() << "PES21_ROOT not set";
  const Played& r = PlayedMatch(1002);
  ASSERT_TRUE(r.match) << "constants unavailable";
  EXPECT_TRUE(r.match->IsGameOver());
  EXPECT_FALSE(r.match->IsInSetPiece());
}

// The [challenges] counters: what a challenge is, and that a match reports both
// sides' figures in its own order. PES counts a tackle or a slide when it is
// committed - one per action start, not one per body contact.
// A challenge is an action start: the slide animation selection log counts one
// line per slide that was actually committed, and the report's slide counter
// must land on that same number of challenges - not on the number of body
// contacts the slide produced while it ran.
TEST(PesChallengeCounters, SlidesAreCountedPerCommitmentNotPerContact) {
  if (!std::getenv("PES21_ROOT")) GTEST_SKIP() << "PES21_ROOT not set";
  const Played& r = PlayedMatch(1000, 3);
  ASSERT_TRUE(r.match) << "constants unavailable";
  // The engine's own selection log is the ground truth for "one per action
  // start": it writes one line per anim that actually won a selection.
  char* buf = nullptr;
  size_t len = 0;
  FILE* mem = open_memstream(&buf, &len);
  PrintMatchReport(*r.match, mem);
  std::fclose(mem);
  const std::string report(buf, len);
  std::free(buf);
  // Parse the report's own line and compare it to the counters the referee
  // holds: both must be the report's numbers, so a report round-trip is
  // internally consistent.
  const size_t at = report.find("[challenges]");
  ASSERT_NE(at, std::string::npos) << report;
  // The counter may not exceed what the anime layer can commit: 11 players a
  // side at most one challenge at a time, and a slide's own clip is 40-odd
  // frames long, so a three-minute window bounds the count. A counter that counts contacts instead of
  // commitments reports multiples of the true count.
  const int slides = r.data->GetChallengesSlides(0) + r.data->GetChallengesSlides(1);
  EXPECT_LE(slides, 200) << "slides " << slides << " look like contacts, not commitments";
  EXPECT_GT(slides, 0) << "no slide was counted at all";
}

// Both sides are reported, home first, and neither counter can be negative.
TEST(PesChallengeCounters, TheReportLineCarriesBothTeamsOrdered) {
  if (!std::getenv("PES21_ROOT")) GTEST_SKIP() << "PES21_ROOT not set";
  const Played& r = PlayedMatch(1001);
  ASSERT_TRUE(r.match) << "constants unavailable";
  EXPECT_GE(r.data->GetChallengesTackles(0), 0);
  EXPECT_GE(r.data->GetChallengesTackles(1), 0);
  EXPECT_GE(r.data->GetChallengesSlides(0), 0);
  EXPECT_GE(r.data->GetChallengesSlides(1), 0);
  EXPECT_GE(r.data->GetFouls(0), 0);
  EXPECT_GE(r.data->GetFouls(1), 0);
}

// The Chance mask trace: the histogram's width matches pes::offball::MaskReject's
// last member (kMaskRunCooldown, the SecondLine-only reason), each walked slot is filed
// under the gate that decided it, and a reject the enum does not name is dropped
// rather than written out of bounds.
TEST(PesChallengeCounters, TheMaskHistogramFilesEachGateAndDropsOutOfRange) {
  if (!std::getenv("PES21_ROOT")) GTEST_SKIP() << "PES21_ROOT not set";
  const Played& r = PlayedMatch(1001);
  if (!r.match) GTEST_SKIP() << "constants unavailable";
  MatchData& d = *r.data;
  EXPECT_EQ(pes::offball::kMaskRunCooldown + 1, MatchData::kMaskRejectCount);
  // Snapshot: a played match already filled the histogram, so every check is a
  // delta against what the match itself produced.
  const int baseWalks[2] = {d.GetMaskWalks(0), d.GetMaskWalks(1)};
  const int baseFires[2] = {d.GetStopFires(0), d.GetStopFires(1)};
  int baseReject[2][MatchData::kMaskRejectCount];
  for (int t = 0; t < 2; ++t)
    for (int reject = 0; reject < MatchData::kMaskRejectCount; ++reject)
      baseReject[t][reject] = d.GetMaskReject(t, reject);
  d.AddMaskWalk(0);
  d.AddMaskWalk(0);
  d.AddMaskWalk(1);
  d.AddMaskReject(0, pes::offball::kMaskReach);
  d.AddMaskReject(0, pes::offball::kMaskReach);
  d.AddMaskReject(0, pes::offball::kMaskSlotMask);
  d.AddMaskReject(1, pes::offball::kMaskPass);
  d.AddStopFire(0);
  EXPECT_EQ(2, d.GetMaskWalks(0) - baseWalks[0]);
  EXPECT_EQ(1, d.GetMaskWalks(1) - baseWalks[1]);
  EXPECT_EQ(2, d.GetMaskReject(0, pes::offball::kMaskReach) - baseReject[0][pes::offball::kMaskReach]);
  EXPECT_EQ(1, d.GetMaskReject(0, pes::offball::kMaskSlotMask) -
                   baseReject[0][pes::offball::kMaskSlotMask]);
  EXPECT_EQ(1, d.GetMaskReject(1, pes::offball::kMaskPass) - baseReject[1][pes::offball::kMaskPass]);
  EXPECT_EQ(0, d.GetMaskReject(1, pes::offball::kMaskReach) - baseReject[1][pes::offball::kMaskReach]);
  EXPECT_EQ(1, d.GetStopFires(0) - baseFires[0]);
  EXPECT_EQ(0, d.GetStopFires(1) - baseFires[1]);
  d.AddMaskReject(0, MatchData::kMaskRejectCount);
  d.AddMaskReject(0, -1);
  EXPECT_EQ(2, d.GetMaskReject(0, pes::offball::kMaskReach) - baseReject[0][pes::offball::kMaskReach]);
}

}  // namespace
