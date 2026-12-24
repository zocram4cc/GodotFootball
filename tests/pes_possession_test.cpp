// PES 2021's team-possession latch (onthepitch/pespossession.hpp): synthetic
// inputs check each branch of the decoded rule, one install test reads the
// game speed the latch's windows are measured in.
#include <gtest/gtest.h>

#include <cstdlib>

#include "onthepitch/pesclock.hpp"
#include "onthepitch/pespossession.hpp"
#include "pes/exe.hpp"
#include "pes_install.hpp"

namespace {

// An input in which no branch decides: open play, both heads valid, no carrier,
// no event, and a frame whose age from the (absent) event is off the cadence.
pes::PossessionLatchInput Base() {
  return pes::PossessionLatchInput{.team = 0, .old = false, .restartState = 1, .ownHeadValid = true, .otherHeadValid = true,
      .newestKind = 0, .newestFrame = 0, .frame = 100,  // age 100: (100 - 2) % 5 != 0, so step 3 does not decide
      .gs = 54};
}

// Holder-side inputs for step 3b: age 12 is past the step-2 window (9) and on the
// cadence ((12 - 2) % 5 == 0), with 3a switched off.
pes::PossessionLatchInput ThreeB(int team) {
  pes::PossessionLatchInput in = Base();
  in.team = team;
  in.newestKind = 7;  // touch: not a step-2 kind, not the shot
  in.newestFrame = 88;  // age 12
  in.holderValid = true;
  in.holderSide = 0;
  in.holderTeamLatch = true;
  return in;
}

void Carrier(pes::PossessionLatchInput& in, int side) {
  in.carrierValid = true;
  in.carrierSide = side;
}
void Age(pes::PossessionLatchInput& in, int age) { in.newestFrame = in.frame - age; }
// The newest event: its kind, its age in frames and its actor's side (-1: no valid actor).
void Event(pes::PossessionLatchInput& in, int kind, int age, int actorSide) {
  in.newestKind = kind;
  Age(in, age);
  in.actorValid = actorSide >= 0;
  in.actorSide = actorSide >= 0 ? actorSide : 0;
}
void ThreeA(pes::PossessionLatchInput& in) {
  in.newestFlag2d = true;
  in.newestField1c = 4;
  in.actorValid = true;
  in.actorSide = 1;
}

}  // namespace

TEST(PesPossessionLatch, EachStepDecidesOrKeepsTheOldValue) {
  using In = pes::PossessionLatchInput;
  const struct {
    const char* name;
    bool threeB;  // starts from ThreeB, else from Base
    int team;
    bool old;
    void (*set)(In&);
    bool want;
  } kCases[] = {
      // Restart state 3 (R) gives the restart team, before the heads gate and any other term.
      {"R, the restart team", false, 0, false, [](In& in) { in.restartState = 3; in.restartTeam = 0; in.ownHeadValid = false; }, true},
      {"R, the other team", false, 1, true, [](In& in) { in.restartState = 3; in.restartTeam = 0; in.ownHeadValid = false; }, false},
      // Restart state 2 is R only when the gate (FUN_140a3c950) is not 1; with R off the heads gate keeps the old value.
      {"state 2, gate 1: R is off", false, 0, true,
       [](In& in) { in.restartState = 2; in.restartTeam = 1; in.ownHeadValid = false; in.restartGate = 1; }, true},
      {"state 2, gate 0: R is on", false, 0, true,
       [](In& in) { in.restartState = 2; in.restartTeam = 1; in.ownHeadValid = false; in.restartGate = 0; }, false},
      // Open play never reads the restart team: with R on, team 1 would lose the latch.
      {"open play keeps the latch", false, 1, true, [](In& in) { in.restartState = 1; in.restartTeam = 0; }, true},
      // An invalid ranked head keeps the old value, although step 1 (the carrier) would say team 0.
      {"own head invalid, old false", false, 0, false, [](In& in) { Carrier(in, 0); in.ownHeadValid = false; }, false},
      {"own head invalid, old true", false, 0, true, [](In& in) { Carrier(in, 0); in.ownHeadValid = false; }, true},
      {"other head invalid, old false", false, 0, false, [](In& in) { Carrier(in, 0); in.otherHeadValid = false; }, false},
      // Step 1: the carrier decides whatever the event; step 2 would say team 0 here.
      {"the carrier is on side 1, team 0", false, 0, true, [](In& in) { Carrier(in, 1); Event(in, 1, 5, 0); }, false},
      {"the carrier is on side 1, team 1", false, 1, false, [](In& in) { Carrier(in, 1); Event(in, 1, 5, 0); }, true},
      // Step 2: the newest actor inside the window (age 8 < 9), whatever the old value.
      {"the actor's side, old false", false, 0, false, [](In& in) { Event(in, 1, 8, 0); }, true},
      {"the other side, old false", false, 1, false, [](In& in) { Event(in, 1, 8, 0); }, false},
      {"the actor's side, old true", false, 0, true, [](In& in) { Event(in, 1, 8, 0); }, true},
      {"the other side, old true", false, 1, true, [](In& in) { Event(in, 1, 8, 0); }, false},
      // Step 2 lists the kicks 1..3 and the restart 0x10; a touch (7), a shot (5) and kind 4 keep the old value.
      {"a touch, old true", false, 0, true, [](In& in) { Event(in, 7, 5, 0); }, true},
      {"a touch, old false", false, 0, false, [](In& in) { Event(in, 7, 5, 0); }, false},
      {"a shot", false, 0, true, [](In& in) { Event(in, 5, 5, 0); }, true},
      {"a restart", false, 0, false, [](In& in) { Event(in, 0x10, 5, 0); }, true},
      {"kind 2", false, 0, false, [](In& in) { Event(in, 2, 5, 0); }, true},
      {"kind 3", false, 0, false, [](In& in) { Event(in, 3, 5, 0); }, true},
      {"kind 4", false, 0, false, [](In& in) { Event(in, 4, 5, 0); }, false},
      // An invalid actor in step 2 keeps the old value.
      {"no actor, old true", false, 0, true, [](In& in) { Event(in, 1, 5, -1); }, true},
      {"no actor, old false", false, 0, false, [](In& in) { Event(in, 1, 5, -1); }, false},
      // The window ends at gs / 6: 9 frames at 54, 10 at 60. Neither age 9 nor age 10 is on the step-3 cadence.
      {"gs 54, age 8", false, 0, false, [](In& in) { Event(in, 1, 8, 0); }, true},
      {"gs 54, age 9", false, 0, false, [](In& in) { Event(in, 1, 9, 0); }, false},
      {"gs 60, age 9", false, 0, false, [](In& in) { in.gs = 60; Event(in, 1, 9, 0); }, true},
      {"gs 60, age 10", false, 0, false, [](In& in) { in.gs = 60; Event(in, 1, 10, 0); }, false},
      // Step 3 decides only when (age - 2) % 5 == 0.
      {"age 12", true, 0, false, [](In& in) { Age(in, 12); }, true},
      {"age 13", true, 0, false, [](In& in) { Age(in, 13); }, false},
      {"age 14", true, 0, false, [](In& in) { Age(in, 14); }, false},
      {"age 17", true, 0, false, [](In& in) { Age(in, 17); }, true},
      // The shot is not a step-3 kind; kind 3 with sub-kind 3 or 4 is excluded unless the flag lifts it.
      {"a shot in step 3", true, 0, false, [](In& in) { in.newestKind = 5; }, false},
      {"kind 3, sub-kind 3", true, 0, false, [](In& in) { in.newestKind = 3; in.newestSubKind = 3; in.stateFlag40_80 = false; }, false},
      {"kind 3, sub-kind 4", true, 0, false, [](In& in) { in.newestKind = 3; in.newestSubKind = 4; in.stateFlag40_80 = false; }, false},
      {"kind 3, sub-kind 4, flag set", true, 0, false,
       [](In& in) { in.newestKind = 3; in.newestSubKind = 4; in.stateFlag40_80 = true; }, true},
      {"kind 3, sub-kind 2", true, 0, false, [](In& in) { in.newestKind = 3; in.newestSubKind = 2; in.stateFlag40_80 = false; }, true},
      // Step 3a: the newest actor's side (1); 3b would say side 0. Each gate switches 3a off, and 3b then decides.
      {"3a, team 1", true, 1, false, [](In& in) { ThreeA(in); }, true},
      {"3a, team 0", true, 0, true, [](In& in) { ThreeA(in); }, false},
      {"3a on", true, 1, false, [](In& in) { ThreeA(in); }, true},
      {"field 0x1c past 3..5", true, 1, false, [](In& in) { ThreeA(in); in.newestField1c = 6; }, false},
      {"field 0x1c at the bottom of 3..5", true, 1, false, [](In& in) { ThreeA(in); in.newestField1c = 3; }, true},
      {"flag 0x2d clear", true, 1, false, [](In& in) { ThreeA(in); in.newestFlag2d = false; }, false},
      {"the ball sum at 3 * gs", true, 1, false, [](In& in) { ThreeA(in); in.ballSumRaw = 162; }, false},
      {"the ball sum below 3 * gs", true, 1, false, [](In& in) { ThreeA(in); in.ballSumRaw = 161; }, true},
      // PES parses an invalid 3a actor as side 0; his stale side (1) must not be used.
      {"invalid 3a actor, team 0", true, 0, false, [](In& in) { ThreeA(in); in.actorValid = false; }, true},
      {"invalid 3a actor, team 1", true, 1, false, [](In& in) { ThreeA(in); in.actorValid = false; }, false},
      // Step 3b needs the chase off, a valid holder, and the holder team's latch or a clear other-head flag.
      {"3b", true, 0, false, [](In&) {}, true},
      {"3b, chase on", true, 0, false, [](In& in) { in.chaseBlocked = true; }, false},
      {"3b, no holder", true, 0, false, [](In& in) { in.holderValid = false; }, false},
      {"3b, no latch, flag set", true, 0, false, [](In& in) { in.holderTeamLatch = false; in.otherHeadFlagClear = false; }, false},
      {"3b, no latch, flag clear", true, 0, false, [](In& in) { in.holderTeamLatch = false; in.otherHeadFlagClear = true; }, true},
      {"3b, latch, flag set", true, 0, false, [](In& in) { in.holderTeamLatch = true; in.otherHeadFlagClear = false; }, true},
      // With no decision (age 100 is off the cadence) the value is kept.
      {"no decision, old true", false, 0, true, [](In&) {}, true},
      {"no decision, old false", false, 0, false, [](In&) {}, false},
  };
  for (const auto& c : kCases) {
    In in = c.threeB ? ThreeB(c.team) : Base();
    in.team = c.team;
    in.old = c.old;
    c.set(in);
    EXPECT_EQ(pes::TeamPossessionLatch(in), c.want) << c.name;
  }
}

// The install's game speed is the frame rate every window above is measured in.
TEST(PesPossessionInstall, TheGameSpeedIsTheLatchsFrameRate) {
  REQUIRE_INSTALL_EXE(exe, "PES21_ROOT not set");
  auto clock = pes::LoadPesClockConstants(*exe, &err);
  ASSERT_TRUE(clock.has_value()) << err;
  const int gs = static_cast<int>(clock->gameSpeed);
  EXPECT_FLOAT_EQ(clock->gameSpeed, 54.0f);
  EXPECT_EQ(gs / 6, 9);  // the step-2 window
}

// FUN_1404F4BE0 (first-touch §3.2), the gates GF can express: a holder id out of range, a side that
// already has the ball, a missing other head, and the arrival test (budget + our arrival > theirs).
// Frames are synthetic here; the latch feeds the install's game speed and the time-to-ball stand-in.
namespace {
pes::ContestInput Contesting() {
  return pes::ContestInput{.holderValid = true, .teamHasBall = false, .otherHeadValid = true, .holderArrival_frames = 40.0f,
      .otherArrival_frames = 10.0f, .budget_frames = 5.0f};
}
}  // namespace

TEST(PesContestPredicate, ASideWhoseArrivalPlusTheBudgetIsLaterThanTheOtherHeadsIsContesting) {
  EXPECT_TRUE(pes::ContestBallPredicate(Contesting()));
}

TEST(PesContestPredicate, ASideThatArrivesFirstIsNotContesting) {
  auto c = Contesting();
  c.holderArrival_frames = 2.0f;  // 2 + 5 frames is not past their 10
  EXPECT_FALSE(pes::ContestBallPredicate(c));
}

TEST(PesContestPredicate, ASideThatAlreadyHasTheBallIsNotContesting) {
  auto c = Contesting();
  c.teamHasBall = true;
  EXPECT_FALSE(pes::ContestBallPredicate(c));
}

TEST(PesContestPredicate, NoHolderOrNoOtherHeadIsNotContesting) {
  auto noHolder = Contesting();
  noHolder.holderValid = false;
  EXPECT_FALSE(pes::ContestBallPredicate(noHolder));
  auto noOther = Contesting();
  noOther.otherHeadValid = false;
  EXPECT_FALSE(pes::ContestBallPredicate(noOther));
}
