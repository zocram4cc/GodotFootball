// PES 2021's goalkeeper: deflect point, post-catch walk target, open-play base
// position and rush (docs/re/pes-re-keeper-port.md and
// docs/re/pes-re-goalkeeper.md section 10). Synthetic constants exercise the
// formulas; the install test checks the loader reads the real exe.
#include <gtest/gtest.h>

#include <cstdlib>
#include <cmath>

#include "gametypes.hpp"
#include "onthepitch/peskeeper.hpp"

namespace {

// PES's own values, so the ported arithmetic is exercised with the numbers it
// will actually see (they are read from the exe at run time; these are what
// those loads return - docs/re/pes-re-keeper-port.md 5).
pes::KeeperConstants Real() {
  pes::KeeperConstants k{.deflectSidewaysRadius_m = 1.0f, .deflectRequestedRadius_m = 2.0f, .quarterTurn_deg = 90.0f,
      .deflectSidewaysGate_deg = 120.0f, .deflectFarSideAngle_deg = 60.0f, .deflectRaisedHeight_m = 2.4f,
      .distributionCarryUpfield_m = 4.0f, .distributionOwnLineMargin_m = 1.0f, .distributionTargetStep_m = 4.0f,
      .distributionLateralCorrection_m = 2.0f, .distributionBoxSideMargin_m = 1.0f, .angleWrap_deg = 360.0f,
      .degreesPerRadian = 57.2957764f};
  // Positioning.
  k.positioningFloor_m = 2.0f;
  k.positioningFloorGoalBias_m = 0.5f;
  k.positioningBearingSpan_deg = 50.0f;
  k.positioningLineBack_m = 25.0f;
  k.positioningLineClamp_m = 10.0f;
  k.positioningDefensiveCap_m = 4.0f;
  k.positioningNoStyleCap_m = 15.0f;
  k.positioningOffensiveCap_m = 20.0f;
  k.positioningRampNear_m = 40.0f;
  k.positioningRampFar_m = 70.0f;
  k.positioningRampSpan_m = 30.0f;
  k.positioningRampSpanDepth_m = 9.0f;
  k.positioningMaxRadius_m = 15.0f;
  k.positioningGoalLineMargin_m = 0.8f;
  k.positioningJitterStep_m = 0.1f;
  k.positioningAwarenessLow = 40.0f;
  k.positioningAwarenessSpan = 59.0f;
  k.positioningAwarenessHigh = 99.0f;
  k.positioningPossessionDeep_m = 6.0f;
  k.positioningPossessionRamp1_m = 3.0f;
  k.positioningPossessionMid_m = 9.0f;
  k.positioningPossessionRamp2_m = 4.0f;
  k.positioningPossessionFar_m = 13.0f;
  k.positioningPossessionRamp3_m = 7.0f;
  k.positioningPossessionLineMargin_m = 25.0f;
  k.positioningPossessionUpfield_m = 3.0f;
  k.positioningPossessionDefensiveCap_m = 13.0f;
  k.positioningPossessionNoStyleCap_m = 15.0f;
  k.positioningPossessionOffensiveCap_m = 17.0f;
  // Rush.
  k.rushOffensiveFactor = 1.1f;
  k.rushNoStyleFactor = 1.2f;
  k.rushDefensiveFactor = 1.3f;
  k.rushHysteresis_s = 0.71f;
  k.rushMaxBallTime_s = 3.3f;
  return k;
}
const auto k = Real();

// Law-1 marks for a 105 x 68 m pitch, the same surfaces PES's FieldInfo holds
// (F0 52.56, F2 3.66, F4 47.06, F5 9.16, F6 36.14, F7 20.12).
pes::KeeperFieldMarks Pitch() {
  const float halfW = 52.5f, goalHalf = 3.7f, goalAreaHalf = 9.16f;
  return pes::KeeperFieldMarks{halfW,   goalHalf,       halfW - 5.5f,
                               goalAreaHalf, halfW - 16.5f, 20.15f};
}
const auto marks = Pitch();

constexpr float kTol = 1e-4f;

// A defender of the -x goal: he defends -1 (the -x side), so he attacks +x.
constexpr int kDefendMinus = -1;
constexpr int kDefendPlus = +1;

// His team line and the offside line, in his own frame: positive is up HIS
// pitch (toward the opponents' goal). A line deep in his own half is negative.
// The centre is a realistic default for a settled defence; the individual tests
// that care set their own.
constexpr float kDeepLine = -20.0f;
constexpr float kMidLine = 0.0f;

pes::KeeperPositionInput OutOfPossession(float ballX, float ballZ, int defend) {
  pes::KeeperPositionInput in{.ballX = ballX, .ballZ = ballZ};
  // He is somewhere sane; the ramp uses |ball.x - keeper.x|.
  in.keeperX = (defend < 0 ? -1.0f : 1.0f) * 51.0f;
  in.keeperZ = 0.0f;
  in.defenseSide = defend;
  in.inPossession = false;
  in.teamLineX = kMidLine;
  in.offsideLineX = kMidLine;
  in.offensiveStyle = false;
  in.defensiveStyle = false;
  in.gkAwareness = 70.0f;
  in.jitterDraw = 0;
  return in;
}

}  // namespace

// A wanted value: to float precision, or within `tol` where one is given; kAny is not checked.
struct Want {
  float value;
  float tol = 0.0f;
};
const Want kAny{NAN};
void ExpectWant(float got, Want want, const char* name) {
  if (std::isnan(want.value)) return;
  if (want.tol > 0.0f) EXPECT_NEAR(got, want.value, want.tol) << name;
  else EXPECT_FLOAT_EQ(got, want.value) << name;
}

// Inside the 120-degree gate the contact point is 2 m out at the requested angle. Outside it he takes a far side, 1 m
// out: FUN_140470d60's heading + 60, or 0x140470d00's heading - 60 when the wrapped difference is negative.
TEST(PesKeeper, DeflectsOnTheRequestedAngleOrTheFarSide) {
  const struct { const char* name; float request_deg, heading_deg; Want radius_m, angle_deg; } kCases[] = {
      {"90 degrees to his left, across his body", 90.0f, 0.0f, {2.0f}, {90.0f}},
      {"135 degrees off his heading", 135.0f, 0.0f, {1.0f}, {60.0f}},
      {"135 degrees off on the other side", -135.0f, 0.0f, {1.0f}, {300.0f, kTol}},
      {"300 degrees is -60 after the wrap", 300.0f, 0.0f, {2.0f}, {300.0f, kTol}},
      {"exactly on the gate takes the far side", 120.0f, 0.0f, {1.0f}, kAny},
      {"just inside the gate does not", 119.0f, 0.0f, {2.0f}, kAny},
      // The wrapped difference is exactly +180 for both signs of the request, so PES's `d < 0` is false.
      {"180 degrees off a heading of 90", 270.0f, 90.0f, {1.0f}, {150.0f}},
      {"-180 degrees off a heading of 90", -90.0f, 90.0f, kAny, {150.0f}},
      {"just past the gate", 90.0f - 130.0f, 90.0f, kAny, {30.0f}},
  };
  for (const auto& c : kCases) {
    const pes::DeflectPoint p = pes::PesDeflectPoint(c.request_deg, c.heading_deg, k);
    ExpectWant(p.radius_m, c.radius_m, c.name);
    ExpectWant(p.angle_deg, c.angle_deg, c.name);
  }
  EXPECT_TRUE(pes::PesDeflectPoint(90.0f, 0.0f, k).raised);
}

// In his own frame the carry is dir*x + 4: while it is not below the penalty-area line (-A = -37.0) he is held on that
// line, deeper than that the carry wins. Wider than the goal area's half width the lateral is pulled 2 m toward the
// middle, PES's `z - sign(z)*2.0` (not one goal-area width).
TEST(PesKeeper, CarriesTheCaughtBallUpFieldAndTowardTheMiddle) {
  const struct { const char* name; float x, z; int dir; Want carryX, carryZ; } kCases[] = {
      {"on his own line: -52.5 + 4", -52.5f, 0.0f, 1, {-48.5f}, {0.0f}},
      {"the +x goal's keeper", 52.5f, -2.0f, -1, {48.5f}, {-2.0f}},
      {"on his own line at the +x goal", 52.5f, 0.0f, -1, {48.5f}, kAny},
      {"held on the line: -26 is not below -37", -30.0f, 0.0f, 1, {-37.0f}, kAny},
      {"-37 <= -37 is true (jbe), so it still holds", -41.0f, 0.0f, 1, {-37.0f}, kAny},
      {"one metre deeper the carry fires", -42.0f, 0.0f, 1, {-38.0f}, kAny},
      {"held on the line at the +x goal", 30.0f, 0.0f, -1, {37.0f}, kAny},
      {"wider than the goal area", -52.5f, 12.0f, 1, kAny, {10.0f}},
      {"wider on the other side", -52.5f, -12.0f, 1, kAny, {-10.0f}},
      {"inside the goal area", -52.5f, 3.0f, 1, kAny, {3.0f}},
      {"exactly on the mark is not wider", -52.5f, 9.16f, 1, kAny, {9.16f}},
  };
  for (const auto& c : kCases) {
    const pes::DistributionPoint carry = pes::PesAfterCatchCarry(c.x, c.z, c.dir, marks, k);
    ExpectWant(carry.x, c.carryX, c.name);
    ExpectWant(carry.z, c.carryZ, c.name);
  }
}

// The bearing is measured from +z and FUN_140a92d40 takes delta x first, so the 4 m step goes toward the mate (10.6.2's
// sign correction). A step nearer the far side than 1 m short of his own penalty-area line is pulled back to it, and
// every branch ends with |z| <= F7 - 1 (20.15 - 1 = 19.15).
TEST(PesKeeper, StepsTowardTheChosenTeammateInsideHisBox) {
  const struct { const char* name; float x, z, mateX, mateZ; int dir; Want stepX, stepZ; } kCases[] = {
      {"a mate straight up the pitch", -48.0f, 0.0f, -30.0f, 0.0f, 1, {-44.0f}, {0.0f, kTol}},
      {"a mate 10 m to the side", -48.0f, 0.0f, -48.0f, 10.0f, 1, {-48.0f, kTol}, {4.0f}},
      {"a mate on the diagonal: 4*sin(45) each way", -48.0f, 0.0f, -38.0f, 10.0f, 1, {-48.0f + 2.8284271f, kTol}, {2.8284271f, kTol}},
      {"a mate behind him walks him back", -40.0f, 0.0f, -50.0f, 0.0f, 1, {-44.0f}, {0.0f, kTol}},
      {"held at the penalty-area line", -33.0f, 0.0f, -20.0f, 0.0f, 1, {-37.0f}, kAny},
      {"held at the line of the +x goal", 33.0f, 0.0f, 20.0f, 0.0f, -1, {37.0f}, kAny},
      {"a step into his own half is left alone", -45.0f, 0.0f, -60.0f, 0.0f, 1, {-49.0f}, kAny},
      {"clamped inside the box's side", -48.0f, 18.0f, -20.0f, 30.0f, 1, kAny, {19.15f}},
      {"clamped on the other side", 48.0f, -18.0f, 20.0f, -30.0f, -1, kAny, {-19.15f}},
      {"a step that stays inside", -48.0f, 0.0f, -48.0f, 8.0f, 1, kAny, {4.0f}},
      {"exactly on the clamp is not clamped", -48.0f, 19.15f, -48.0f, 19.15f, 1, kAny, {19.15f}},
  };
  for (const auto& c : kCases) {
    const pes::DistributionPoint step = pes::PesAfterCatchWalk(c.x, c.z, c.x, c.z, c.mateX, c.mateZ, c.dir, marks, k);
    ExpectWant(step.x, c.stepX, c.name);
    ExpectWant(step.z, c.stepZ, c.name);
  }
}

// --- Open-play positioning (docs/re/pes-re-goalkeeper.md 10.2) ---

TEST(PesKeeper, StandsOnTheLineFromBehindHisGoalToTheBall) {
  // A ball dead centre in front of him: he is on that line, at the capped
  // distance. The ball is 51 m from him lengthwise, so the ramp gives
  // 4 + 9 * (51 - 40) / 30 = 7.3 m - less than the 15 m style cap.
  const pes::KeeperSpot spot =
      pes::PesKeeperBasePosition(OutOfPossession(0.0f, 0.0f, kDefendMinus), marks, k);
  EXPECT_FLOAT_EQ(spot.radius_m, 7.3f);
  // theta is 90 degrees off +z, so the spot is 7.3 m up the pitch from R.
  EXPECT_NEAR(spot.x, -53.5f + 7.3f, kTol);
  EXPECT_NEAR(spot.z, 0.0f, kTol);
  auto defensive = OutOfPossession(0.0f, 0.0f, kDefendMinus);
  defensive.defensiveStyle = true;
  EXPECT_NEAR(pes::PesKeeperBasePosition(defensive, marks, k).x, -53.5f + 4.2f, kTol);
}

// Out of possession his depth is the smallest of the style's cap (4 / 15 / 20 m), the line term max(-F4, line - 25) + F0
// and the ball-distance ramp (4 m within 40 m of him lengthwise, 13 m from 70 m; he stands at -51), over a floor of
// (F2 + 0.5) * w + 2 * (1 - w), w = |theta| / 50 clamped: 4.2 m for a ball ahead of the goal line, and the ramp is the
// last min, after the floor. In possession he sweeps: 6, 9 and 13 m from his box line to the centre, then up to the style's
// cap (13 / 15 / 17 m) and the 15 m max radius.
TEST(PesKeeper, TheDepthIsTheBindingTermOfCapLineRampAndFloor) {
  using In = pes::KeeperPositionInput;
  const struct { const char* name; float ballX, ballZ; void (*set)(In&); float radius_m; } kCases[] = {
      {"Defensive: the floor lifts the 4 m cap", 0.0f, 0.0f, [](In& in) { in.defensiveStyle = true; }, 4.2f},
      {"Defensive, a ball down the goal axis: the floor is 2 m, the cap wins", -53.0f, 0.6f, [](In& in) { in.defensiveStyle = true; }, 4.0f},
      {"30 m away", -51.0f + 30.0f, 0.0f, [](In&) {}, 4.0f},
      {"40 m away, the ramp's start", -51.0f + 40.0f, 0.0f, [](In&) {}, 4.0f},
      {"55 m away, halfway", -51.0f + 55.0f, 0.0f, [](In&) {}, 8.5f},
      {"70 m away, the ramp's end", -51.0f + 70.0f, 0.0f, [](In&) {}, 13.0f},
      {"100 m away: the 15 m max radius does not lift the ramp", -51.0f + 100.0f, 0.0f, [](In&) {}, 13.0f},
      {"a line 40 m behind the centre binds: -47.0 + 52.5", -51.0f + 70.0f, 0.0f,
       [](In& in) { in.teamLineX = in.offsideLineX = -40.0f; }, 5.5f},
      {"Defensive, a ball 1.5 m away: the ramp caps the floor", -49.5f, 0.0f, [](In& in) { in.defensiveStyle = true; }, 4.0f},
      {"Defensive, a ball far up the pitch", 46.0f, 0.0f, [](In& in) { in.defensiveStyle = true; }, 4.2f},
      {"Defensive, 70 m away: the ramp stops capping", 19.0f, 0.0f, [](In& in) { in.defensiveStyle = true; }, 4.2f},
      {"Offensive, 11 m away: the ramp is below his 20 m cap", -40.0f, 0.0f, [](In& in) { in.offensiveStyle = true; }, 4.0f},
      {"with the ball: 13 + 7 * ramp(20; 0, 26.25) = 18.33, capped", 20.0f, 0.0f,
       [](In& in) { in.inPossession = true; in.teamLineX = kDeepLine; }, 15.0f},
      {"with the ball, Offensive: the max radius caps him", 20.0f, 0.0f,
       [](In& in) { in.inPossession = in.offensiveStyle = true; }, 15.0f},
      {"with the ball, Defensive", 20.0f, 0.0f, [](In& in) { in.inPossession = in.defensiveStyle = true; }, 13.0f},
      {"with the ball deep in his own third", -50.0f, 0.0f, [](In& in) { in.inPossession = true; }, 6.0f},
      {"with the ball halfway up his half", -26.25f, 0.0f, [](In& in) { in.inPossession = true; }, 9.0f},
      {"with the ball at the centre line", 0.0f, 0.0f, [](In& in) { in.inPossession = true; }, 13.0f},
  };
  for (const auto& c : kCases) {
    In in = OutOfPossession(c.ballX, c.ballZ, kDefendMinus);
    c.set(in);
    EXPECT_FLOAT_EQ(pes::PesKeeperBasePosition(in, marks, k).radius_m, c.radius_m) << c.name;
  }
}

TEST(PesKeeper, KeepsTheSweeperThreeMetresUpFieldOfHisLine) {
  // In possession the committed point is at least 3 m up-field of R, whatever
  // the bearing.
  auto in = OutOfPossession(0.0f, 5.0f, kDefendMinus);
  in.inPossession = true;
  const pes::KeeperSpot spot = pes::PesKeeperBasePosition(in, marks, k);
  EXPECT_GE(spot.radius_m, 3.0f);
  // A ball dead ahead of him: the bearing is up-field, so the x offset is the
  // radius itself and never less than 3 m.
  auto ahead = OutOfPossession(-30.0f, 0.0f, kDefendMinus);
  ahead.inPossession = true;
  const pes::KeeperSpot aheadSpot = pes::PesKeeperBasePosition(ahead, marks, k);
  EXPECT_GE(aheadSpot.radius_m, 3.0f);
}

TEST(PesKeeper, ScalesTheLateralShuffleByAwareness) {
  // The shuffle is Range0(6) * 0.1 * (1 - ramp(GK Awareness; 40 -> 0, 99 -> 1)):
  // a draw of 6 at the awareness floor gives 0.6 m, and at the top it is nil.
  // A ball dead centre is at exactly 90 degrees, which is the flip's boundary
  // (`90 <= angle`), so it lands negative there.
  auto unaware = OutOfPossession(0.0f, 0.0f, kDefendMinus);
  unaware.gkAwareness = 40.0f;
  unaware.jitterDraw = 6;
  const pes::KeeperSpot worst = pes::PesKeeperBasePosition(unaware, marks, k);
  EXPECT_FLOAT_EQ(worst.jitter_m, -0.6f);
  auto aware = OutOfPossession(0.0f, 0.0f, kDefendMinus);
  aware.gkAwareness = 99.0f;
  aware.jitterDraw = 6;
  const pes::KeeperSpot best = pes::PesKeeperBasePosition(aware, marks, k);
  EXPECT_FLOAT_EQ(best.jitter_m, 0.0f);
  // The shuffle is perpendicular to R -> B, and its sign is flipped when the
  // ball's bearing is 90 degrees or more off the goal axis - which puts it on
  // the ball's side either way (a +z ball shuffles him +z, a -z ball -z).
  auto wide = OutOfPossession(0.0f, 20.0f, kDefendMinus);
  wide.gkAwareness = 40.0f;
  wide.jitterDraw = 6;
  const pes::KeeperSpot positive = pes::PesKeeperBasePosition(wide, marks, k);
  EXPECT_FLOAT_EQ(positive.jitter_m, 0.6f);
  EXPECT_GT(positive.z, 0.0f);
  // The other side, where the 90-degree flip reverses the sign so the shuffle
  // still opens the near post he is standing off.
  auto other = OutOfPossession(0.0f, -20.0f, kDefendMinus);
  other.gkAwareness = 40.0f;
  other.jitterDraw = 6;
  const pes::KeeperSpot negative = pes::PesKeeperBasePosition(other, marks, k);
  EXPECT_FLOAT_EQ(negative.jitter_m, -0.6f);
  EXPECT_LT(negative.z, 0.0f);
  // And there is no shuffle at all with the ball: the sweeper spot is committed.
  auto held = OutOfPossession(0.0f, 0.0f, kDefendMinus);
  held.inPossession = true;
  held.gkAwareness = 40.0f;
  held.jitterDraw = 6;
  const pes::KeeperSpot heldSpot = pes::PesKeeperBasePosition(held, marks, k);
  EXPECT_FLOAT_EQ(heldSpot.jitter_m, 0.0f);
}

TEST(PesKeeper, MirrorsThePositioningForTheOtherGoal) {
  const pes::KeeperSpot plus =
      pes::PesKeeperBasePosition(OutOfPossession(0.0f, 0.0f, kDefendPlus), marks, k);
  const pes::KeeperSpot minus =
      pes::PesKeeperBasePosition(OutOfPossession(0.0f, 0.0f, kDefendMinus), marks, k);
  EXPECT_FLOAT_EQ(plus.radius_m, minus.radius_m);
  EXPECT_NEAR(plus.x, -minus.x, kTol);
  EXPECT_NEAR(plus.z, minus.z, kTol);
}

// --- The rush (docs/re/pes-re-goalkeeper.md 10.3) ---

TEST(PesKeeper, ChoosesTheRushFactorByStyle) {
  EXPECT_FLOAT_EQ(pes::PesKeeperRushFactor(false, false, k), 1.2f);
  EXPECT_FLOAT_EQ(pes::PesKeeperRushFactor(true, false, k), 1.1f);
  EXPECT_FLOAT_EQ(pes::PesKeeperRushFactor(false, true, k), 1.3f);
}

TEST(PesKeeper, ChoosesTheRushLateralLimitByStyle) {
  const pes::KeeperFieldMarks marks = Pitch();
  // F5 = 9.16, F7 = 20.15, midpoint 14.655.
  EXPECT_FLOAT_EQ(pes::PesKeeperRushLateralLimit_m(false, false, marks), 14.655f);
  EXPECT_FLOAT_EQ(pes::PesKeeperRushLateralLimit_m(true, false, marks), 20.15f);
  EXPECT_FLOAT_EQ(pes::PesKeeperRushLateralLimit_m(false, true, marks), 9.16f);
}

TEST(PesKeeper, RushesWhenTheOpponentIsNotThere) {
  // He needs 1 s. With no style (k = 1.2) he rushes only when the opponent
  // needs more than 1.2 s, i.e. `of > k * kf`.
  EXPECT_TRUE(pes::PesKeeperRushRaceWins(1.0f, 2.0f, false, 1.2f, k));
  EXPECT_FALSE(pes::PesKeeperRushRaceWins(1.0f, 1.0f, false, 1.2f, k));
  EXPECT_FALSE(pes::PesKeeperRushRaceWins(1.0f, 1.15f, false, 1.2f, k));
  // Already rushing: the 0.71 s hysteresis makes the bar lower, so a tighter
  // race still goes.
  EXPECT_TRUE(pes::PesKeeperRushRaceWins(1.0f, 0.6f, true, 1.2f, k));
  EXPECT_FALSE(pes::PesKeeperRushRaceWins(1.0f, 0.6f, false, 1.2f, k));
  // The factor by style: Offensive (1.1) needs the least of a margin, so a
  // 1.15 s opponent beats a 1.1 s threshold where a Defensive (1.3) keeper
  // would not go.
  EXPECT_TRUE(pes::PesKeeperRushRaceWins(1.0f, 1.15f, false, 1.1f, k));
  EXPECT_FALSE(pes::PesKeeperRushRaceWins(1.0f, 1.15f, false, 1.3f, k));
  EXPECT_TRUE(pes::PesKeeperRushRaceWins(1.0f, 1.35f, false, 1.3f, k));
  // A ball more than 3.3 s away is never chased.
  EXPECT_FALSE(pes::PesKeeperRushRaceWins(3.4f, 10.0f, true, 1.1f, k));
  EXPECT_TRUE(pes::PesKeeperRushRaceWins(3.3f, 10.0f, true, 1.1f, k));
}

// The loader: every value the port uses lives in the image, and the two
// constants that only differ by value share VAs read twice. Skipped without the
// user's install.
TEST(PesKeeper, LoadsTheRealValuesFromTheInstall) {
  if (std::getenv("PES21_ROOT") == nullptr) GTEST_SKIP() << "no PES21_ROOT";
  const std::string root = std::getenv("PES21_ROOT");
  std::string error;
  auto exe = pes::PeImage::Open(root + "/PES2021.exe", &error);
  ASSERT_TRUE(exe.has_value()) << error;
  auto k = pes::LoadKeeperConstants(*exe, &error);
  ASSERT_TRUE(k.has_value()) << error;
  // Checked through relations, not pinned numbers: the deflect radii are the
  // two literals PES's exec uses, and the raised height is its own constant.
  EXPECT_GT(k->deflectSidewaysGate_deg, 100.0f);
  EXPECT_LT(k->deflectSidewaysGate_deg, 140.0f);
  EXPECT_EQ(k->deflectSidewaysRadius_m, 1.0f);
  EXPECT_EQ(k->deflectRequestedRadius_m, 2.0f);
  EXPECT_EQ(k->deflectFarSideAngle_deg, 60.0f);
  EXPECT_EQ(k->quarterTurn_deg, 90.0f);
  EXPECT_EQ(k->distributionCarryUpfield_m, 4.0f);
  EXPECT_EQ(k->distributionTargetStep_m, 4.0f);
  EXPECT_NEAR(k->deflectRaisedHeight_m, 2.4f, 1e-3f);
  EXPECT_NEAR(k->degreesPerRadian, 57.29578f, 1e-4f);
  // The corrections of 10.6: the sideways correction is 2 m, not a width, and
  // the box-side margin is its own 1.0 slot.
  EXPECT_EQ(k->distributionLateralCorrection_m, 2.0f);
  EXPECT_EQ(k->distributionBoxSideMargin_m, 1.0f);
  // Positioning: the style caps in PES's own order (defensive < none <
  // offensive), the ramp's far end past its near end, and the rush factors in
  // the same monotone order.
  EXPECT_EQ(k->positioningDefensiveCap_m, 4.0f);
  EXPECT_EQ(k->positioningNoStyleCap_m, 15.0f);
  EXPECT_EQ(k->positioningOffensiveCap_m, 20.0f);
  EXPECT_EQ(k->positioningPossessionDefensiveCap_m, 13.0f);
  EXPECT_EQ(k->positioningPossessionNoStyleCap_m, 15.0f);
  EXPECT_EQ(k->positioningPossessionOffensiveCap_m, 17.0f);
  EXPECT_EQ(k->positioningFloor_m, 2.0f);
  EXPECT_EQ(k->positioningMaxRadius_m, 15.0f);
  EXPECT_LT(k->positioningRampNear_m, k->positioningRampFar_m);
  // The rush factors are monotone the other way round: a Defensive GK (1.3)
  // needs the biggest win before he will go, an Offensive GK (1.1) the least.
  EXPECT_LT(k->rushOffensiveFactor, k->rushNoStyleFactor);
  EXPECT_LT(k->rushNoStyleFactor, k->rushDefensiveFactor);
}

// The keeper's marks are the FieldInfo table, not copies of GF's own geometry.
TEST(PesKeeper, FieldMarksAreTheFieldInfoTable) {
  const pes::KeeperFieldMarks marks = pes::KeeperFieldMarksFromFieldInfo();
  EXPECT_FLOAT_EQ(marks.halfLength_m, pesFieldHalfLength);
  EXPECT_FLOAT_EQ(marks.goalHalfWidth_m, pesGoalInnerHalfWidth);
  EXPECT_FLOAT_EQ(marks.goalAreaLineX_m, pesGoalAreaLineX);
  EXPECT_FLOAT_EQ(marks.goalAreaHalfWidth_m, pesGoalAreaHalfWidth);
  EXPECT_FLOAT_EQ(marks.boxLineX_m, pesPenaltyAreaLineX);
  EXPECT_FLOAT_EQ(marks.boxHalfWidth_m, pesPenaltyAreaHalfWidth);
}
