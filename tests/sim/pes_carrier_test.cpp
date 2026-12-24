// PES 2021's ball-carrier decision layer (docs/re/pes-re-carrier-ai.md,
// docs/re/pes-re-attack-decisions.md 2). Synthetic constants exercise the
// shoot zone and its gates, the openness formula's class ladder, PassForward's
// three tiers and the plan-order roll; one install test checks the loader
// against the user's own PES2021.exe through relations, not pinned numbers.
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <initializer_list>
#include <type_traits>
#include <utility>
#include <vector>

#include "gametypes.hpp"
#include "onthepitch/pescarrier.hpp"
#include "onthepitch/pesdodge.hpp"

namespace {

using K = pes::CarrierConstants;

// Sets float fields of the constants from a list.
void Put(K& k, std::initializer_list<std::pair<float K::*, float>> fields) {
  for (const auto& [field, value] : fields) k.*field = value;
}

// A field of the constants with its name, for a failure's message.
struct Named {
  const char* name;
  float K::*field;
};
#define FIELD(name) Named{#name, &K::name}

// One case of a table: the old test's name, what it changes in the table's base input, and the answer.
template <class In, class Want>
struct Case {
  const char* what;
  void (*set)(In&);
  Want want;
};

template <class In, class Want, class Answer>
void Check(const In& base, Answer answer, std::initializer_list<Case<In, Want>> cases) {
  for (const Case<In, Want>& c : cases) {
    In in = base;
    c.set(in);
    if constexpr (std::is_floating_point_v<Want>) EXPECT_FLOAT_EQ(answer(in), c.want) << c.what;
    else EXPECT_EQ(answer(in), c.want) << c.what;
  }
}

// The values the user's install carries for these fields, used both as the
// synthetic set and as the shape the install test checks. PES's own: report 4.1
// for the zone ranges, 4.3 for the openness ladder, 4.4 for the plan roll.
pes::CarrierConstants Synthetic() {
  pes::CarrierConstants k{.shootR0_m = 11.0f, .shootR1_m = 12.0f, .nearCentral_m = 18.0f, .farCentral_m = 24.0f,
      .nearSide_m = 16.0f, .farSide_m = 22.0f, .centralHalfAngle_deg = 15.0f, .sideAngle_deg = 40.0f, .finishingBoost_m = 3.0f,
      .longShotBoost_m = 3.0f, .finishingFloor = 70.0f, .finishingTop = 99.0f, .finishingSpan = 29.0f, .justShootDist_m = 20.0f,
      .justShootAngle_deg = 40.0f, .firstTimeDistSq = 400.0f, .firstTimeNearDistSq = 225.0f, .firstTimeIncoming_deg = 120.0f,
      .firstTimeBody_deg = 70.0f, .firstTimePathGate_m = 7.0f, .aboveHeadFactor = 0.8f, .statDivisor = 100.0f,
      .movingBallFloor_kmh = 10.0f, .movingBallSpan_kmh = 50.0f, .kmhPerMs = 3.6f, .distFloor_m = 10.0f, .distSpan_m = 20.0f,
      .ballAngleHigh_deg = 150.0f, .ballAngleSpan_deg = 60.0f, .oneTouchGain = 0.5f, .runFloor_kmh = 16.0f, .runSpan_kmh = 12.0f,
      .turnSpan_deg = 70.0f, .turnTop_deg = 130.0f, .highFloor_m = 0.108685933f, .highSpan_m = 0.891314089f,
      .diffMovingBallWeight = 2.0f, .diffRunWeight = 1.5f, .diffTurnWeight = 1.5f, .lowPassFloor = 80.0f, .lowPassTop = 99.0f,
      .lowPassSpan = 19.0f, .lowPassBase = 0.7f, .lowPassGain = 0.3f, .forwardAngle_deg = 60.0f, .squareAngle_deg = 110.0f,
      .openNear_m = 1.0f, .openSpan_m = 29.0f, .openInFront_deg = 90.0f, .openBlockMargin_m = 1.5f, .openLaneMargin_m = 1.0f,
      .openAlongMin_m = 0.2f, .openAlongGain = 0.6f, .openAlongPenalty = 0.3f, .openMarginScale = 100.0f,
      .openKLowAngle_deg = 45.0f, .openKHighAngle_deg = 90.0f, .openClass1 = 10.0f, .openClass2 = 40.0f, .openClass3 = 60.0f,
      .openClass4 = 100.0f, .openClass5 = 130.0f, .fwdPlanAngleGate_deg = 60.0f, .fwdTeamFlagGate = 36.0f,
      .fwdCloseRange_deg = 120.0f, .fwdGoalCentreDist_m = 30.0f, .fwdLaneWidthGain = 0.25f, .fwdLaneWidthMin_m = 1.5f,
      .fwdLaneWidthMax_m = 6.0f, .fwdLaneBudget = 220.0f, .fwdLineValueSq = 1225.0f, .fwdLineValueFarSq = 1600.0f,
      .fwdNearestOppFar_m = 8.0f, .fwdNearestOppNear_m = 5.0f, .fwdNearestOppMin_m = 1.5f, .fwdTargetAdvance_m = 35.0f,
      .fwdOppNearDist_m = 7.0f, .fwdOppNearFreeDist_m = 3.0f, .fwdTurnFacing_deg = 80.0f, .fwdFacingBack_deg = 135.0f,
      .fwdMateSpeedCap_kmh = 20.0f, .loftMinDist_m = 15.0f, .loftMaxDist_m = 25.0f, .loftDistBase_m = 10.0f,
      .loftDistGain_m = 5.0f, .loftKeeperNearSq = 100.0f, .loftKeeperFarSq = 225.0f, .throughMinDist_m = 5.0f,
      .throughCap_m = 20.0f, .throughOpenCap_m = 15.0f, .throughOpennessOpen = 100.0f, .throughClassOpen = 4.0f,
      .throughMateSpeedCap_kmh = 60.0f, .throughFacing_deg = 135.0f, .breakthroughSeedK = 1100.0f, .middleShotSeedK = 1200.0f,
      .curveShotSeedK = 1300.0f, .crossSeedK = 1500.0f, .longSeedK = 1600.0f, .planRollModulus = 100, .planRollSlot = 2,
      .statFloor = 70.0f, .statSpan = 29.0f, .breakthroughBase = 70.0f, .breakthroughComBase = 20.0f,
      .breakthroughStatSpan = 20.0f, .breakthroughStatGain = 15.0f, .breakthroughCap = 70.0f, .middleShotBase = 70.0f,
      .middleShotStateGain = 40.0f, .middleShotStatGain = 15.0f, .middleShotFloor = 5.0f, .middleShotCap = 80.0f,
      .crossBase = 50.0f, .crossStatGain = 20.0f, .crossFloor = 40.0f, .crossCap = 80.0f, .longBasePressed = 30.0f,
      .longBaseMid = 60.0f, .longBaseFree = 80.0f, .longStatGain = 10.0f, .longComBonus = 50.0f, .longSkillBonus = 50.0f,
      .longLevelStep = 20.0f, .longPathBSkillBonus = 10.0f, .chooserGate_deg = 30.0f, .chooserTurn_deg = 60.0f,
      .chooserSideAngle_deg = 40.0f, .chooserPressureScale_deg = 20.0f, .chooserSpeedLow_kmh = 10.0f,
      .chooserSpeedMid_kmh = 15.0f, .chooserRoom_m = 12.0f};
  // The dribble search (report 1) and its threat term (report 1.1).
  Put(k, {{&K::dribbleEdgeCost, 100.0f}, {&K::dribbleEdgeMargin_m, 0.5f}, {&K::dribblePrefGain, 0.6f},
      {&K::dribbleRange_m, 10.0f}, {&K::dribbleStep_m, 2.0f / 3.0f}, {&K::dribbleDirections, 72.0f},
      {&K::threatReachFloor_m, 5.0f}, {&K::threatReachScale, 2.0f}, {&K::threatKeeperScale, 2.0f}, {&K::threatFullDist_m, 5.0f},
      {&K::threatFalloff, -0.25f}, {&K::threatPushSq_m2, 0.444444f}});
  k.intentionClose_deg = 100.0f;  // 0x14253ee30
  k.intentionLead_m = 10.0f;      // 0x142588210
  return k;
}

const pes::CarrierConstants k = Synthetic();

// The zone of a ball at (x, z) for a carrier attacking +x on a 105 m pitch with 3.7 m posts.
pes::ShootZone ZoneAt(float x, float z, float finishing = 90.0f) {
  return pes::ComputeShootZone(x, z, 1.0f, finishing, false, 52.5f, 3.7f, k);
}

// --- the shoot zone (report 4.1) ---

// The zone builder's bands: inside the posts, the central range Rn..Rf; outside
// them, the side range. A Finishing of 99 with the long-shot skills puts the
// two edges at 21 and 27 (OBS live: Rn 19.03 at 71, Rn 20.90 at 89, Rf 27.0).
TEST(PesCarrierZone, CentralBandFollowsTheRanges) {
  constexpr float HALF_LEN = 52.5f, GOAL_HALF = 3.7f;
  // d = 18 - 3*((70-70)/29) = 18 for a 70 Finishing: close.
  pes::ShootZone close = ZoneAt(35.0f, 0.0f, 70.0f);
  EXPECT_FLOAT_EQ(close.d_m, 17.5f);
  EXPECT_TRUE(pes::IsClose(close));
  // d = 17.5 is inside Rn..Rf: mid.
  pes::ShootZone mid = ZoneAt(34.0f, 0.0f, 70.0f);
  EXPECT_TRUE(pes::IsMid(mid));
  EXPECT_FALSE(pes::IsClose(mid));
  // d = 25 is past Rf = 24: far.
  pes::ShootZone far = ZoneAt(27.5f, 0.0f, 70.0f);
  EXPECT_EQ(far.band, pes::kBandFar);
  EXPECT_TRUE(pes::InShootRange(far));
  // The Finishing ramp: 99 Finishing moves Rn to 21 and Rf to 27 with the
  // long-shot skills, so d = 20.5 is close where it was mid.
  pes::ShootZone ramped = pes::ComputeShootZone(32.0f, 0.0f, 1.0f, 99.0f, true, HALF_LEN, GOAL_HALF, k);
  EXPECT_FLOAT_EQ(ramped.d_m, 20.5f);
  EXPECT_TRUE(pes::IsClose(ramped));
}

TEST(PesCarrierZone, CaseBIsTheGoalLineDistanceToTheAbsoluteBallX) {
  // R4 case B (pf[2] = 3.66 >= |K.z|), the fall-through of 0x140698D10: `movss pf[0]` (52.56) at
  // 0x140698ECA, `mulss sign` (bp+0x30) at 0x140698ED5, `subss` at 0x140698EDA, and `andps` (the
  // 0x142565D30 absolute-value mask) at 0x140698EE1 before the store at 0x140698EE9. So
  // +0x170 = |52.56 - sign*K.x|. The 8-byte zero at 0x140698EC3 clears +0x174 and +0x178, so the
  // sector is 0 in case B.
  constexpr float HALF_LEN = 52.56f, GOAL_HALF = 3.66f;
  // Attacking +x, the ball 12.56 m short of the line, inside the mouth band.
  const pes::ShootZone atk =
      pes::ComputeShootZone(40.0f, 0.0f, 1.0f, 70.0f, false, HALF_LEN, GOAL_HALF, k);
  EXPECT_FLOAT_EQ(atk.d_m, 12.56f);
  EXPECT_EQ(atk.sector, pes::kSectorCentral);
  EXPECT_TRUE(pes::IsClose(atk));  // 12.56 <= 0x188 (18.0)
  // The other half: attacking -x with the ball 10 m on the far side of the centre. sign*K.x = 10, so
  // the distance is 52.56 - 10 = 42.56.
  const pes::ShootZone def =
      pes::ComputeShootZone(-10.0f, 0.0f, -1.0f, 70.0f, false, HALF_LEN, GOAL_HALF, k);
  EXPECT_FLOAT_EQ(def.d_m, 42.56f);
  EXPECT_FALSE(pes::IsClose(def));
  // Past the goal line the signed form would go negative; the audited formula takes the absolute
  // value (the `andps` at 0x140698EE1), so the distance is 2.44 either way.
  EXPECT_NEAR(pes::ComputeShootZone(55.0f, 0.0f, 1.0f, 70.0f, false, HALF_LEN, GOAL_HALF, k).d_m,
              2.44f, 1e-4f);
  EXPECT_NEAR(pes::ComputeShootZone(-55.0f, 0.0f, -1.0f, 70.0f, false, HALF_LEN, GOAL_HALF, k).d_m,
              2.44f, 1e-4f);
}

TEST(PesCarrierZone, CaseAMeasuresToTheNearPost) {
  // R4 case A (pf[2] < |K.z|): `+0x170 = |K - P|` with P = (sign*pf[0], 0, sgn(K.z)*pf[2]) - the near
  // post, no radius (0x140698F09..F22: the point is built on the stack and FUN_140A8F820 is the 3D
  // distance). Ball (40, 10) attacking +x: P = (52.56, 0, 3.66).
  constexpr float HALF_LEN = 52.56f, GOAL_HALF = 3.66f;
  const pes::ShootZone z =
      pes::ComputeShootZone(40.0f, 10.0f, 1.0f, 70.0f, false, HALF_LEN, GOAL_HALF, k);
  EXPECT_FLOAT_EQ(z.d_m, std::sqrt(12.56f * 12.56f + 6.34f * 6.34f));
  // The bearing K -> P folded to [0, 360) is 333.2, so the signed angle is -26.8: inside the 40
  // degree side band, on the low side (R4's 15.0/40.0 pair at 0x140699688/0x140699692).
  EXPECT_EQ(z.sector, pes::kSectorSideLow);
  // 14.07 m at a side sector uses the 16.0 threshold (R4's +0x190), so this one is close.
  EXPECT_TRUE(pes::IsClose(z));
}

// Behind the goal line the band and sector both go wide: nothing is in range.
TEST(PesCarrierZone, BehindTheGoalLineIsOut) {
  pes::ShootZone behind = pes::ComputeShootZone(-40.0f, 0.0f, 1.0f, 90.0f, false, 52.5f, 3.7f, k);
  EXPECT_EQ(behind.band, pes::kBandOut);
  EXPECT_EQ(behind.sector, pes::kSectorWide);
  EXPECT_FALSE(pes::InShootRange(behind));
  EXPECT_FALSE(pes::IsCentral(behind));
}

// Outside the posts the distance is to the near post and the bearing decides
// the sector: central inside 15 degrees, side inside 40.
TEST(PesCarrierZone, OutsideThePostsMeasuresToThePost) {
  // Level with the goal line and 6 m wide of the post: the distance is to the
  // near post 6 m away, and the bearing is straight across, so the sector is
  // wide and nothing is in range.
  pes::ShootZone across = ZoneAt(52.5f, 9.7f);
  EXPECT_NEAR(across.d_m, 6.0f, 0.01f);
  EXPECT_EQ(across.sector, pes::kSectorWide);
  EXPECT_FALSE(pes::IsCentral(across));
  EXPECT_TRUE(pes::IsClose(across));  // the box bit makes it in range, band 0
  // The ball is exactly level with the goal line, on the box cone's boundary:
  // the box bit is set (PES's `setbe` includes the boundary), so it is in range
  // and the box rule fires.
  EXPECT_TRUE(pes::InBox(across));
  EXPECT_TRUE(pes::InShootRange(across));
  // Pushed wider past the cone's radius it leaves the box.
  pes::ShootZone wider = ZoneAt(52.5f, 12.0f);
  EXPECT_FALSE(pes::InBox(wider));
  EXPECT_FALSE(pes::InShootRange(wider));
  // Level with the near post and 8 m short of it: the bearing is nearly along
  // the attack direction, so the sector is central and the side range applies.
  pes::ShootZone side = ZoneAt(52.5f - 8.0f, 3.7f);
  EXPECT_NEAR(side.d_m, 8.0f, 0.01f);
  EXPECT_TRUE(pes::IsClose(side));
}

// The box predicate: inside the 11 m half-disc in front of the goal centre.
TEST(PesCarrierZone, BoxIsTheElevenMetreHalfDisc) {
  // The last one is behind the goal line: there is no front to be in front of.
  const struct { float x, z; bool in; } cases[] = {
      {45.0f, 0.0f, true}, {45.0f, 10.0f, false}, {45.0f, 6.0f, true}, {40.0f, 0.0f, false}, {45.0f, 12.0f, false}, {-45.0f, 0.0f, false}};
  for (const auto& c : cases) EXPECT_EQ(pes::InBox(ZoneAt(c.x, c.z)), c.in) << c.x << ", " << c.z;
}

// --- the shoot decision (report 5.1) ---

TEST(PesCarrierShoot, JustShootInsideTwentyAndFortyDegrees) {
  // d = 12, level with the goal: inside 20 m and inside 40 degrees.
  pes::ShootInput in{.zone = ZoneAt(40.5f, 0.0f), .owned = true,
      .keeperPresent = true, .keeperSettled = true};
  EXPECT_EQ(pes::ShootSubKind(in, k), 1);
  // Outside 20 m the rule does not fire: a wide ball with no other rule left
  // to answer it.
  pes::ShootInput farIn = in;
  farIn.zone = ZoneAt(31.0f, 12.0f);
  if (!pes::InBox(farIn.zone)) EXPECT_EQ(pes::ShootSubKind(farIn, k), 0);
}

TEST(PesCarrierShoot, NoShotFirstTimeBeyondTwentyMetres) {
  pes::ShootInput in{.zone = ZoneAt(31.0f, 0.0f),
      .owned = false,  // a first-time shot
      .incomingVsFacing_deg = 30.0f, .aimVsFacing_deg = 10.0f, .keeperPresent = true, .keeperSettled = true};
  // 21.5 m from the goal, squared = 462.25 > 400: no shot.
  in.ballToGoalDistSq = 21.5f * 21.5f;
  EXPECT_EQ(pes::ShootSubKind(in, k), 0);
  in.ballToGoalDistSq = 19.0f * 19.0f;
  EXPECT_EQ(pes::ShootSubKind(in, k), 1);
}

TEST(PesCarrierShoot, TheBoxAndTheHeader) {
  pes::ShootInput in{.height_m = 180.0f, .owned = true};
  // 11 m out and 4 m wide: inside the box, so a shot, but past the just-shoot
  // distance band's angle is 0 so this would fire anyway; use a wide ball.
  in.zone = ZoneAt(41.5f, 4.0f);
  EXPECT_EQ(pes::ShootSubKind(in, k), 1);
  // 13 m out and 1 m wide: outside the box, past the just-shoot distance, so
  // the plain-shot branch only fires when the goal is in front of him.
  in.zone = ZoneAt(39.5f, 1.0f);
  in.aimVsFacing_deg = 95.0f;
  EXPECT_EQ(pes::ShootSubKind(in, k), 0);
  in.aimVsFacing_deg = 20.0f;
  EXPECT_EQ(pes::ShootSubKind(in, k), 1);
  // Above the head (0.8 * 1.8 m = 1.44) and inside the header range (12 m).
  in.ballHeight_m = 2.0f;
  in.zone = ZoneAt(40.6f, 0.0f);
  EXPECT_EQ(pes::ShootSubKind(in, k), 1);
}

// --- the openness formula's class ladder (report 4.3) ---

TEST(PesCarrierOpenness, ClassBoundariesAtTenFortySixtyHundredThirty) {
  const std::pair<float, int> cases[] = {{0.0f, 0},   {9.99f, 0},  {10.0f, 1},   {40.0f, 2},   {60.0f, 3},
                                         {100.0f, 4}, {130.0f, 4}, {130.01f, 5}, {1000.0f, 5}};
  for (const auto& [margin, want] : cases) EXPECT_EQ(pes::OpennessClassFromMargin(margin, k), want) << margin;
}

// An opponent right in the lane has no perpendicular margin, so his
// contribution is a margin of 0 (class 0); the same opponent 4 m off it has
// 100 * 3 / T.
TEST(PesCarrierOpenness, MarginScalesWithThePerpendicularDistance) {
  // along = 10, perp = 1.0: T = min(0.6*10, 0.3*81) = 6, margin = 100*0/6 = 0.
  EXPECT_FLOAT_EQ(pes::LaneOpennessMargin(0, 0, 10.0f, 1.0f, 1.0f, 0.0f, k), 0.0f);
  // perp = 5: margin = 100 * 4 / 6.
  EXPECT_FLOAT_EQ(pes::LaneOpennessMargin(0, 0, 10.0f, 5.0f, 1.0f, 0.0f, k), 400.0f / 6.0f);
  // A harder pass closes the lane: difficulty 2 multiplies T by 3
  // (`T *= diff + 1`), so the margin falls by that factor.
  EXPECT_FLOAT_EQ(pes::LaneOpennessMargin(0, 0, 10.0f, 5.0f, 1.0f, 2.0f, k), 400.0f / 18.0f);
  // Behind the ball (along < 0.2) the opponent is not in the lane at all.
  EXPECT_FLOAT_EQ(pes::LaneOpennessMargin(0, 0, 0.1f, 5.0f, 1.0f, 0.0f, k), 0.0f);
}

// At along <= 1 PES still performs the margin division (0x142118c42 DIVSS
// XMM2,XMM7 with T = 0 from 0x142118c0b's MINSS): T = 0, so a positive
// perpendicular term overflows to +inf and the zero term stays 0.
TEST(PesCarrierOpenness, MarginAtAlongOneMatchesPesUnguardedDivide) {
  // along = 1: T = min(0.6, 0) = 0; 100 * 4 / 0 = +inf.
  EXPECT_EQ(pes::LaneOpennessMargin(0, 0, 1.0f, 5.0f, 1.0f, 0.0f, k),
            std::numeric_limits<float>::infinity());
  // along = 0.5: T = min(0.3, 0) = 0; the same overflow.
  EXPECT_EQ(pes::LaneOpennessMargin(0, 0, 0.5f, 5.0f, 1.0f, 0.0f, k),
            std::numeric_limits<float>::infinity());
  // along = 1 with no perpendicular margin: 100 * 0 / 0 is NaN, as PES's
  // DIVSS of two zeroes is.
  EXPECT_TRUE(std::isnan(pes::LaneOpennessMargin(0, 0, 1.0f, 1.0f, 1.0f, 0.0f, k)));
}
// --- the receiver difficulty term (report 4.3) ---

TEST(PesCarrierDifficulty, ComponentsAndTheLowPassMultiplier) {
  // A settled ball at ground level, no turn and a good passer: only the High
  // term of a ground ball (0) and the Low Pass multiplier (1.0 at 99).
  EXPECT_NEAR(pes::ReceiverDifficulty(0.0f, 5.0f, 0.0f, false, 0.0f, false, 0.0f, 0.0f, 99.0f, k),
              0.0f, 1e-4f);
  // The turn term: 190 degrees is past the 130 top, so it is the full 1.5,
  // times the Low Pass multiplier (0.7 + 0.3*g, g = 1 at or below 80).
  EXPECT_NEAR(pes::ReceiverDifficulty(0.0f, 5.0f, 0.0f, false, 0.0f, false, 190.0f, 0.0f, 80.0f, k),
              1.5f, 1e-3f);
  // A ball at head height adds the High term's full 1.0.
  EXPECT_NEAR(pes::ReceiverDifficulty(0.0f, 5.0f, 0.0f, false, 0.0f, false, 0.0f, 2.0f, 80.0f, k),
              1.0f, 1e-3f);
  // A poor passer pays the multiplier: at 99 Low Pass the multiplier is 0.7
  // alone (report 4.3's ramp bottoms out there; live it never did, which is
  // why the sampled multipliers stayed in [0.76, 1.0]).
  EXPECT_NEAR(pes::ReceiverDifficulty(0.0f, 5.0f, 0.0f, false, 0.0f, false, 190.0f, 0.0f, 99.0f, k),
              1.5f * 0.7f, 1e-3f);
  // The moving-ball term: a fast, far, square ball is expensive, and One-touch
  // Pass halves that term inside the sum.
  const float plain = pes::ReceiverDifficulty(30.0f, 30.0f, 90.0f, false, 0.0f, false, 0.0f, 0.0f,
                                              80.0f, k);
  const float oneTouch = pes::ReceiverDifficulty(30.0f, 30.0f, 90.0f, true, 0.0f, false, 0.0f, 0.0f,
                                                 80.0f, k);
  EXPECT_GT(plain, 1.0f);
  EXPECT_LT(oneTouch, plain);
}

// The turn term ramps from the install's floor (60) to its top (130). The loader fills the top but not a
// span, so the ramp used to divide by zero and saturate every turn past the floor to the full 1.5.
TEST(PesCarrierInstall, TheTurnTermRampsFromTheFloorToTheTop) {
  const char* root = std::getenv("PES21_ROOT");
  if (!root) GTEST_SKIP() << "PES21_ROOT not set";
  std::string err;
  auto exe = pes::PeImage::Open(std::string(root) + "/PES2021.exe", &err);
  ASSERT_TRUE(exe) << err;
  auto k = pes::LoadCarrierConstants(*exe, &err);
  ASSERT_TRUE(k) << err;
  ASSERT_FLOAT_EQ(k->turnTop_deg - k->turnSpan_deg, 60.0f);
  ASSERT_FLOAT_EQ(k->turnTop_deg, 130.0f);
  // A ground ball, no moving-ball term, a good passer: only the turn term. 95 degrees is halfway up: 1.5 * 0.5.
  EXPECT_NEAR(pes::ReceiverDifficulty(0.0f, 5.0f, 0.0f, false, 0.0f, false, 95.0f, 0.0f, 80.0f, *k), 0.75f, 1e-3f);
  // 103.7 degrees is 43.7 / 70 up the ramp: 1.5 * 0.6243 = 0.9364.
  EXPECT_NEAR(pes::ReceiverDifficulty(0.0f, 5.0f, 0.0f, false, 0.0f, false, 103.7f, 0.0f, 80.0f, *k), 0.9364f, 1e-3f);
}

// PES's g(LowPass) between 80 and 99 is (LP - 99) / -19 (raw asm 0x1421174F0: SUBSS XMM6,[0x142596E6C..99]
// then DIVSS XMM6,[0x1425C80E0] = -19.0), so a mid-range passer's multiplier lies between the two ends.
TEST(PesCarrierDifficulty, TheLowPassMultiplierSitsBetweenItsEndsWithTheInstallSign) {
  const char* root = std::getenv("PES21_ROOT");
  if (!root) GTEST_SKIP() << "PES21_ROOT unset: the Low Pass span is the install's own constant";
  std::string err;
  auto exe = pes::PeImage::Open(std::string(root) + "/PES2021.exe", &err);
  ASSERT_TRUE(exe.has_value()) << err;
  auto loaded = pes::LoadCarrierConstants(*exe, &err);
  ASSERT_TRUE(loaded.has_value()) << err;
  // A 190-degree turn saturates the turn term at its full weight; no speed, no ball height.
  const auto difficultyAt = [&](float lowPass) {
    return pes::ReceiverDifficulty(0.0f, 5.0f, 0.0f, false, 0.0f, false, 190.0f, 0.0f, lowPass, *loaded);
  };
  const float atFloor = difficultyAt(80.0f);  // g = 1: the full weight
  const float atTop = difficultyAt(99.0f);    // g = 0: 0.7 of it
  const float mid = difficultyAt(90.0f);      // g = (99 - 90) / 19 = 0.4737
  EXPECT_GT(mid, atTop);
  EXPECT_LT(mid, atFloor);
  // Hand value: 1.5 * (0.7 + 0.3 * 0.4737) = 1.2632.
  EXPECT_NEAR(mid, 1.2632f, 1e-3f);
}

// --- the direction and turn classes (report 4.3) ---

TEST(PesCarrierClasses, ForwardSquareBack) {
  using Row = std::pair<float, int>;
  for (const auto& [deg, want] : {Row{0.0f, 0}, Row{60.0f, 0}, Row{110.0f, 2}, Row{111.0f, 1}, Row{-170.0f, 1}})
    EXPECT_EQ(pes::DirectionClass(deg, k), want) << deg;
  for (const auto& [deg, want] : {Row{0.0f, 3}, Row{60.0f, 3}, Row{110.0f, 4}, Row{180.0f, 5}}) EXPECT_EQ(pes::TurnClass(deg, k), want) << deg;
}

// --- PassForward's three tiers (report 5.2) ---

namespace {

pes::ReceiverInput Mate(float targetX, float targetZ, float passAngle, float fwdAngle,
                        float turnAngle, int opennessClass, float dist, float difficulty) {
  pes::ReceiverInput r;
  r.target = {targetX, targetZ};
  r.passAngle_deg = passAngle;
  r.fwdAngle_deg = fwdAngle;
  r.turnAngle_deg = turnAngle;
  r.opennessClass = opennessClass;
  r.openness = opennessClass == 0 ? 5.0f : (opennessClass == 3 ? 80.0f : 150.0f);
  r.difficulty = difficulty;
  r.ballToTarget_m = dist;
  r.dirClass = pes::DirectionClass(fwdAngle, k);
  r.turnClass = pes::TurnClass(turnAngle, k);
  return r;
}

}  // namespace

TEST(PesCarrierPassForward, ShortForwardWantsTheMostAdvancedOpenMate) {
  pes::PassForwardInput in{.owned = true, .carrierPressureClass = 0, .close = false, .imageState = 0, .planAngle_deg = 0.0f,
      .attackSign = 1.0f};
  // Two open forward mates, both passes longer than 30 m so the short-pass
  // tightening (openness 4) does not bite: the more advanced one wins.
  std::vector<pes::PassCandidate> mates(2);
  mates[0].index = 3;
  mates[0].record = Mate(30.0f, 10.0f, 0.0f, 90.0f, 10.0f, 4, 32.0f, 0.5f);
  mates[1].index = 7;
  mates[1].record = Mate(40.0f, -10.0f, 0.0f, 90.0f, 10.0f, 4, 32.0f, 0.5f);
  mates[0].nearestOppToMate_m = 12.0f;
  mates[1].nearestOppToMate_m = 12.0f;
  const pes::PassAnswer answer = pes::PassForward(mates, {}, in, k);
  EXPECT_EQ(answer.index, 7);
  EXPECT_EQ(answer.kind, pes::kPassShort);
}

TEST(PesCarrierPassForward, ClosedLaneForcesTheThroughBall) {
  pes::PassForwardInput in{.owned = true, .carrierPressureClass = 0, .close = false, .freeSpace = 40.0f,  // over the 36 threshold
      .imageState = 1, .planAngle_deg = 0.0f, .attackSign = 1.0f};
  // One mate, far upfield, only 8 m away: the ground lane is closed
  // (openness class 0), so tier 1 rejects and tier 2's through ball answers.
  std::vector<pes::PassCandidate> mates(1);
  mates[0].index = 5;
  mates[0].record = Mate(42.0f, 5.0f, 0.0f, 0.0f, 10.0f, 0, 8.0f, 1.5f);
  mates[0].nearestOppToMate_m = 12.0f;
  const pes::PassAnswer answer = pes::PassForward(mates, {}, in, k);
  EXPECT_EQ(answer.index, 5);
  EXPECT_EQ(answer.kind, pes::kPassThrough);
}

TEST(PesCarrierPassForward, NoFreeSpaceNoThroughBall) {
  pes::PassForwardInput in{.owned = true, .carrierPressureClass = 0, .close = false,
      .freeSpace = 30.0f,  // below the 36 threshold
      .imageState = 1, .attackSign = 1.0f};
  std::vector<pes::PassCandidate> mates(1);
  mates[0].index = 5;
  mates[0].record = Mate(42.0f, 5.0f, 0.0f, 0.0f, 10.0f, 0, 8.0f, 1.5f);
  mates[0].nearestOppToMate_m = 12.0f;
  const pes::PassAnswer answer = pes::PassForward(mates, {}, in, k);
  EXPECT_EQ(answer.index, -1);
}

TEST(PesCarrierPassForward, LoftedForwardInStateTwoOnly) {
  pes::PassForwardInput in{.owned = true, .carrierPressureClass = 0, .close = false, .freeSpace = 0.0f, .imageState = 2,
      .attackSign = 1.0f};
  // A mate 20 m away, facing forward, with a closed ground lane and the
  // keeper far off: the lofted forward answers a long ball.
  std::vector<pes::PassCandidate> mates(1);
  mates[0].index = 9;
  mates[0].record = Mate(38.0f, 20.0f, 0.0f, 0.0f, 30.0f, 0, 20.0f, 2.0f);
  mates[0].pressureClass = 3;
  mates[0].pressureDistOpp0_m = 400.0f;  // 20 m, over the 15 m squared cap
  mates[0].nearestOppToMate_m = 12.0f;
  const pes::PassAnswer answer = pes::PassForward(mates, {}, in, k);
  EXPECT_EQ(answer.index, 9);
  EXPECT_EQ(answer.kind, pes::kPassLong);
  // In image state 0 the lofted branch is not tried.
  in.imageState = 0;
  EXPECT_EQ(pes::PassForward(mates, {}, in, k).index, -1);
}

// The unit's head gate: pressed and not owned the unit stays silent.
// A mate that satisfies both tier 1 and tier 3 must be answered by tier 1:
// the tiers are attempted in order, and the short forward wins.
TEST(PesCarrierPassForward, TheShortForwardBeatsTheLoftedOne) {
  pes::PassForwardInput in{.owned = true, .carrierPressureClass = 0, .close = false, .imageState = 2, .attackSign = 1.0f};
  // Two mates: one only qualifies for the lofted forward (closed ground lane,
  // so tier 1 rejects it), and one only for the short forward. Tier 1 is asked
  // first, so the short ball wins over the lofted one however far upfield the
  // lofted target stands.
  std::vector<pes::PassCandidate> mates(2);
  mates[0].index = 8;
  mates[0].record = Mate(48.0f, 0.0f, 0.0f, 90.0f, 30.0f, 0, 20.0f, 0.5f);
  mates[0].pressureClass = 3;
  mates[0].pressureDistOpp0_m = 400.0f;
  mates[0].nearestOppToMate_m = 12.0f;
  mates[1].index = 2;
  mates[1].record = Mate(20.0f, 0.0f, 0.0f, 90.0f, 30.0f, 4, 32.0f, 0.5f);
  mates[1].nearestOppToMate_m = 12.0f;
  const pes::PassAnswer answer = pes::PassForward(mates, {}, in, k);
  EXPECT_EQ(answer.index, 2);
  EXPECT_EQ(answer.kind, pes::kPassShort);
}

TEST(PesCarrierPassForward, GateOnPressureAndTheCloseBand) {
  pes::PassForwardInput in{.owned = false, .carrierPressureClass = 2,  // pressed
      .close = false, .attackSign = 1.0f};
  std::vector<pes::PassCandidate> mates(1);
  mates[0].index = 4;
  mates[0].record = Mate(40.0f, 0.0f, 0.0f, 90.0f, 10.0f, 4, 32.0f, 0.5f);
  mates[0].nearestOppToMate_m = 12.0f;
  EXPECT_EQ(pes::PassForward(mates, {}, in, k).index, -1);
  in.carrierPressureClass = 1;
  EXPECT_EQ(pes::PassForward(mates, {}, in, k).index, 4);
  // In the close band the unit is off entirely.
  in.close = true;
  EXPECT_EQ(pes::PassForward(mates, {}, in, k).index, -1);
}

// --- the plan order and its roll (report 4.4) ---

TEST(PesCarrierPlan, PriorityOrderIsNineEightTwoThreeOneFourFiveSixSeven) {
  constexpr int EXPECTED[] = {9, 8, 2, 3, 1, 4, 5, 6, 7};
  static_assert(sizeof(pes::kPlanPriorityOrder) / sizeof(int) == 9);
  for (int i = 0; i < 9; ++i) EXPECT_EQ(pes::kPlanPriorityOrder[i], EXPECTED[i]);
}

TEST(PesCarrierPlan, StartProbabilitiesFollowThePTable) {
  const struct { const char* what; int plan; float stat; bool skill, com, stateTwo; float want; } cases[] = {
      {"Breakthrough: 70 with the skill, capped at 70 with the stat term", pes::kPlanBreakthrough, 99.0f, true, false, false, k.breakthroughCap},
      {"Breakthrough: a COM run style without the skill gives the 20 base", pes::kPlanBreakthrough, 70.0f, false, true, false, k.breakthroughComBase},
      {"MiddleShot: floored at 5 with nothing", pes::kPlanMiddleShot, 70.0f, false, false, false, k.middleShotFloor},
      {"MiddleShot: +40 in image state 2, capped at 80", pes::kPlanMiddleShot, 70.0f, true, false, true, k.middleShotCap},
      {"MiddleShot: 70 with the skill", pes::kPlanMiddleShot, 70.0f, true, false, false, k.middleShotBase},
      {"MiddleShotStartsOnCom5Alone", pes::kPlanMiddleShot, 70.0f, false, true, false, k.middleShotBase},
      {"Cross: 50 with the style or the skill", pes::kPlanCross, 70.0f, true, false, false, k.crossBase},
      {"Cross: floored at 40", pes::kPlanCross, 70.0f, false, false, false, k.crossFloor}};
  for (const auto& c : cases) EXPECT_FLOAT_EQ(pes::PlanStartProbability(c.plan, k, c.stat, c.skill, c.com, c.stateTwo), c.want) << c.what;
  // The COM base takes the stat term on top.
  EXPECT_GT(pes::PlanStartProbability(pes::kPlanBreakthrough, k, 99.0f, false, true, false), k.breakthroughComBase);
  // Plans that are not rolled have no probability at all.
  EXPECT_LT(pes::PlanStartProbability(pes::kPlanPassThrough, k, 90.0f, false, false, false), 0.0f);
}

// --- the Long plan (report 6.6: veto 0x14211a570, body 0x14211b1d0) ---

pes::LongInput LongCarrier() {
  pes::LongInput in{.intention = 1, .engagement = 1,  // base 30
      .lofted = 70.0f};  // no ramp yet
  return in;
}

TEST(PesCarrierLong, TheVetoRejectsIntentionThreeAndFourAndAPressedCarrier) {
  Check<pes::LongInput, bool>(LongCarrier(), pes::LongVetoed, {
      {"base", [](auto&) {}, false},
      {"intention 3", [](auto& in) { in.intention = 3; }, true},
      {"intention 4", [](auto& in) { in.intention = 4; }, true},
      {"engagement (+16) below 1", [](auto& in) { in.engagement = 0; }, true}});
}

TEST(PesCarrierLong, TheRollAdmitsAtOrBelowTheScoreAndABypassSkipsItButNotTheVeto) {
  // The base scores 30, so a draw of 99 rejects.
  Check<pes::LongInput, bool>(LongCarrier(), [](const auto& in) { return pes::LongAdmitted(in, 99, k); }, {
      {"no bypass", [](auto&) {}, false},
      {"team mode 3", [](auto& in) { in.teamModeThree = true; }, true},
      {"designated self", [](auto& in) { in.designatedSelf = true; }, true},
      {"full attack", [](auto& in) { in.fullAttack = true; }, true},
      {"the veto is checked first", [](auto& in) { in.fullAttack = true, in.intention = 3; }, false}});
  EXPECT_TRUE(pes::LongAdmitted(LongCarrier(), 30, k));
  EXPECT_FALSE(pes::LongAdmitted(LongCarrier(), 31, k));
}

TEST(PesCarrierLong, TheScoreIsTheBaseTheBonusesTheLevelAndTheRamp) {
  Check<pes::LongInput, float>(LongCarrier(), [](const auto& in) { return pes::LongScore(in, k); }, {
      // TheBaseFollowsTheCarrierPressureClass
      {"pressed", [](auto& in) { in.engagement = 0; }, k.longBasePressed},
      {"mid", [](auto& in) { in.engagement = 2; }, k.longBaseMid},
      {"free", [](auto& in) { in.engagement = 3; }, k.longBaseFree},
      // COMAndEachSkillAddTheirOwnBonus
      {"COM", [](auto& in) { in.engagement = 3, in.comLongBallExpert = true; }, k.longBaseFree + k.longComBonus},
      {"Weighted Pass", [](auto& in) { in.engagement = 3, in.skillWeightedPass = true; }, k.longBaseFree + k.longSkillBonus},
      {"both skills", [](auto& in) { in.engagement = 3, in.skillWeightedPass = in.skillLowLoftedPass = true; },
       k.longBaseFree + 2.0f * k.longSkillBonus},
      // ATeamLevelAddsTwentyPerStepAndCapsAtForty: the binary's compares stop at two steps
      {"level 1", [](auto& in) { in.level = 1; }, k.longBasePressed + k.longLevelStep},
      {"level 2", [](auto& in) { in.level = 2; }, k.longBasePressed + 2.0f * k.longLevelStep},
      {"level 3", [](auto& in) { in.level = 3; }, k.longBasePressed + 2.0f * k.longLevelStep},
      // TheLoftedRampAddsItsGainAboveSeventyAndSaturates
      {"ramp at its floor", [](auto& in) { in.lofted = k.statFloor; }, k.longBasePressed},
      {"half the ramp", [](auto& in) { in.lofted = k.statFloor + 0.5f * k.statSpan; }, k.longBasePressed + 0.5f * k.longStatGain},
      {"past the ramp", [](auto& in) { in.lofted = k.statFloor + 2.0f * k.statSpan; }, k.longBasePressed + k.longStatGain}});
}

TEST(PesCarrierLong, PathBTakesOnlyTheTwoSkillsAndTheRamp) {
  pes::LongInput in = LongCarrier();
  in.teamSetting = in.comLongBallExpert = true;
  in.engagement = 3;
  in.level = 2;
  in.lofted = k.statFloor + k.statSpan;  // full ramp
  Check<pes::LongInput, float>(in, [](const auto& in) { return pes::LongScore(in, k); }, {
      {"the ramp", [](auto&) {}, k.longStatGain},
      {"both skills", [](auto& in) { in.skillWeightedPass = in.skillLowLoftedPass = true; }, 2.0f * k.longPathBSkillBonus + k.longStatGain}});
}

pes::CarrierSeed SeedAt(float snapshot) {
  pes::CarrierSeed seed;
  seed.snapshot = snapshot;
  return seed;
}

pes::RngConstants PlanRollRng() {
  pes::RngConstants rng{.lcgMul = 0x2d22b2e3u, .lcgSub = 0x4513u, .modulus = {100, 5000, 32768, 32768},
      .scale = 4.656612873077393e-10f, .defaultSeeds = {0, 1, 2, 3}};
  return rng;
}

TEST(PesCarrierPlan, TheRollIsSlotTwoModulusOneHundred) {
  const pes::RngConstants rng = PlanRollRng();
  // The report's roll: a throw-away generator seeded with int(snapshot * K) on
  // slot 2, drawn once through RangeRaw(2, 100).
  const int roll = pes::PlanRoll(SeedAt(0.5f), k.breakthroughSeedK, rng, k);
  pes::Random manual(rng);
  manual.SetSeed(k.planRollSlot,
                 static_cast<uint32_t>(static_cast<int>(0.5f * k.breakthroughSeedK)));
  EXPECT_EQ(roll, manual.RangeRaw(k.planRollSlot, k.planRollModulus));
  EXPECT_GE(roll, 0);
  EXPECT_LT(roll, 100);
  // The modulus spans the whole 0..99 range: over many snapshots both a low and a
  // high draw turn up, so the start test `P >= roll` really is a percentage gate.
  int low = 100, high = -1;
  for (int i = 0; i < 200; ++i) {
    const int r =
        pes::PlanRoll(SeedAt(static_cast<float>(i) / 200.0f), k.breakthroughSeedK, rng, k);
    ASSERT_GE(r, 0);
    ASSERT_LT(r, 100);
    low = std::min(low, r);
    high = std::max(high, r);
  }
  EXPECT_LE(low, 10);
  EXPECT_GE(high, 90);
  // The same snapshot and K agree, and a different snapshot moves the seed.
  EXPECT_EQ(roll, pes::PlanRoll(SeedAt(0.5f), k.breakthroughSeedK, rng, k));
  EXPECT_NE(pes::PlanRoll(SeedAt(0.6f), k.breakthroughSeedK, rng, k), roll);
}

TEST(PesCarrierSeed, ARunCopiesRandomInfoOnItsFirstFrameAndKeepsTheCopy) {
  // report 3.9-3.13: the member starts at -1.0. The first frame of a run copies
  // RandomInfo+8; the later frames of the same run keep that copy.
  pes::CarrierSeed seed;
  EXPECT_FLOAT_EQ(seed.snapshot, -1.0f);
  pes::CarrierSeedTick(seed, true, 0.25f);
  EXPECT_FLOAT_EQ(seed.snapshot, 0.25f);
  pes::CarrierSeedTick(seed, true, 0.75f);
  EXPECT_FLOAT_EQ(seed.snapshot, 0.25f);
  EXPECT_EQ(seed.updates, 2);
}

TEST(PesCarrierSeed, AFrameWithoutTheCarrierPredicateResetsTheMember) {
  // Driver 0x142110c90: a frame the predicate 0x14210e200 fails runs the reset
  // 0x14210e5f0 -> 0x14063a3b0. The next run then takes a fresh copy of that frame's
  // RandomInfo, not the copy of the run before.
  pes::CarrierSeed seed;
  pes::CarrierSeedTick(seed, true, 0.25f);
  pes::CarrierSeedTick(seed, false, 0.5f);
  EXPECT_FLOAT_EQ(seed.snapshot, -1.0f);
  EXPECT_EQ(seed.updates, 0);
  pes::CarrierSeedTick(seed, true, 0.75f);
  EXPECT_FLOAT_EQ(seed.snapshot, 0.75f);
}

TEST(PesCarrierSeed, ARollRepeatsWhileTheRunHoldsAndFollowsTheNextRun) {
  // The roll reads the snapshot and K alone: the frames after the copy do not reach it,
  // however many frames the run lasts.
  const pes::RngConstants rng = PlanRollRng();
  pes::CarrierSeed seed;
  pes::CarrierSeedTick(seed, true, 0.4f);
  const int first = pes::PlanRoll(seed, k.breakthroughSeedK, rng, k);
  for (int frame = 0; frame < 50; ++frame) {
    pes::CarrierSeedTick(seed, true, 0.9f - 0.01f * static_cast<float>(frame));
    EXPECT_EQ(pes::PlanRoll(seed, k.breakthroughSeedK, rng, k), first) << "frame " << frame;
  }
  pes::CarrierSeedTick(seed, false, 0.9f);
  pes::CarrierSeedTick(seed, true, 0.9f);
  EXPECT_NE(pes::PlanRoll(seed, k.breakthroughSeedK, rng, k), first)
      << "a new run copies the new frame's RandomInfo, and the roll follows it";
}

// --- the think cadence (report 2) ---

TEST(PesCarrierCadence, TheRethinkGateIsFivePesFrames) {
  // Milestone A1: this engine's tick IS PES's logic frame, so the 5-frame gate
  // (92.6 ms) is 5 ticks, not 9.26 of GF's old 10 ms ones.
  // `frame - busyStamp > 5`: on the 6th frame after leaving a committed action.
  EXPECT_FALSE(pes::RethinkDue(5, 0));
  EXPECT_TRUE(pes::RethinkDue(6, 0));
  EXPECT_FALSE(pes::RethinkDue(15, 10));
  EXPECT_TRUE(pes::RethinkDue(16, 10));
}

// --- the dribble direction search (report 1 and 1.1) ---

constexpr float kRadPerDeg = 3.14159265f / 180.0f;

// A carrier at the centre of a 105 x 68 pitch, wanting heading `desired`.
pes::DribbleInput OpenPitch(float desired) {
  pes::DribbleInput in{.ball = {0.0f, 0.0f}, .desired_deg = desired, .weight = 1.0f, .halfLen_m = 52.5f, .halfWid_m = 34.0f};
  return in;
}

// Unsigned angle between two headings, folded to [0, 180].
float OffAxis(float deg, float desired) {
  return std::fabs(std::remainder(deg - desired, 360.0f));
}

TEST(PesCarrierDribble, WithNoOpponentsItFollowsTheDesiredHeading) {
  EXPECT_NEAR(pes::DribbleDirection(OpenPitch(90.0f), k), 90.0f, 1e-3f);
}

TEST(PesCarrierDribble, ATouchlineBandKeepsHimOffTheLine) {
  // 0.8 m inside the +z touchline and wanting to run into it. Any heading that
  // runs at the line pays the edge cost; running along the line does not.
  pes::DribbleInput in = OpenPitch(90.0f);
  in.ball = {0.0f, 33.2f};
  const float ans = pes::DribbleDirection(in, k);
  EXPECT_LT(std::sin(ans * kRadPerDeg), 0.45f);
}

TEST(PesCarrierDribble, AManAheadTurnsHimAway) {
  // A man 2 m dead ahead: the cheapest heading leaves the desired line by more
  // than 90 degrees (the reference model picks 160).
  pes::DribbleInput in = OpenPitch(0.0f);
  in.opponents.push_back({{2.0f, 0.0f}, {2.0f, 0.0f}, k.dribbleRange_m, false});
  EXPECT_GT(OffAxis(pes::DribbleDirection(in, k), 0.0f), 90.0f);
}

TEST(PesCarrierThreat, ReachGateAndKeeperDoubling) {
  const pes::CarrierPoint ball{0.0f, 0.0f};
  // Reach is max(5, 2 R_o) = 20 m for R_o 10. At 4 m the term is (10 - 4)/10
  // raised to 1 + w, with w = clamp01((5 - 4)/4) = 0.25.
  const float near = pes::DribbleThreat(ball, ball, {{{4.0f, 0.0f}, {4.0f, 0.0f}, 10.0f, false}}, k);
  EXPECT_NEAR(near, std::pow(0.6f, 1.25f), 1e-4f);
  const float keeper = pes::DribbleThreat(ball, ball, {{{4.0f, 0.0f}, {4.0f, 0.0f}, 10.0f, true}}, k);
  EXPECT_NEAR(keeper, 2.0f * near, 1e-4f);
  const float far = pes::DribbleThreat(ball, ball, {{{25.0f, 0.0f}, {25.0f, 0.0f}, 10.0f, false}}, k);
  EXPECT_EQ(far, 0.0f);
}

// --- the install: read the constants out of the user's own exe ---

TEST(PesCarrierInstall, TheZonesAndLaddersAreTheGamesOwn) {
  const char* root = std::getenv("PES21_ROOT");
  if (!root) GTEST_SKIP() << "PES21_ROOT not set";
  std::string err;
  auto exe = pes::PeImage::Open(std::string(root) + "/PES2021.exe", &err);
  ASSERT_TRUE(exe) << err;
  auto k = pes::LoadCarrierConstants(*exe, &err);
  ASSERT_TRUE(k) << err;
  // Relations, not the game's numbers (no PES tables in tests). Read, not left at zero:
  for (const auto& [name, field] : {FIELD(chooserSideAngle_deg), FIELD(chooserRoom_m), FIELD(nearCentral_m),
      FIELD(finishingBoost_m), FIELD(openClass1), FIELD(dribbleEdgeCost), FIELD(dribbleEdgeMargin_m), FIELD(threatReachFloor_m),
      FIELD(breakthroughStatGain), FIELD(crossStatGain), FIELD(longComBonus), FIELD(longSkillBonus), FIELD(longLevelStep),
      FIELD(longPathBSkillBonus), FIELD(unitLaneLen_m), FIELD(unitLaneCone_deg), FIELD(unitLaneRad_m), FIELD(gfDifficultyMax),
      FIELD(gfAngle_deg), FIELD(gfStatFloor), FIELD(gfStatBonus), FIELD(gfFlagDistSq_m2), FIELD(gfPredictGain),
      FIELD(bsOppDistSq_m2), FIELD(bsBallHeight_m), FIELD(bsPredictGain), FIELD(bsBoxSkipCount), FIELD(bsAngleLimitGap_m),
      FIELD(bsAlignAngle_deg), FIELD(bsAngleClass), FIELD(bsLane1Len_m), FIELD(bsLane1Cone_deg), FIELD(bsLane1Rad_m),
      FIELD(bsLane2Gain), FIELD(bsLane2ZGain), FIELD(bsLane2Pad_m), FIELD(bsTailDistSq_m2), FIELD(bsTailHalf),
      FIELD(bsTailHeading_deg), FIELD(cbDist_m), FIELD(cbSpeedBranch_kmh), FIELD(cbAlign_deg),
      FIELD(cbSpeedGate_kmh)})
    EXPECT_GT((*k).*field, 0.0f) << name;
  // In the decoded order: the chooser's bands, the shoot zone, the Finishing ramp, the openness ladder, the plan seeds, the dribble's
  // step, Breakthrough's own ramp divisor (0x14259be1c; the shared span is 0x1425a9460) and the units' gates.
  const std::pair<Named, Named> ordered[] = {{FIELD(chooserGate_deg), FIELD(chooserTurn_deg)},
      {FIELD(chooserSpeedLow_kmh), FIELD(chooserSpeedMid_kmh)}, {FIELD(nearCentral_m), FIELD(farCentral_m)},
      {FIELD(finishingFloor), FIELD(finishingTop)}, {FIELD(openClass1), FIELD(openClass5)},
      {FIELD(breakthroughSeedK), FIELD(middleShotSeedK)}, {FIELD(middleShotSeedK), FIELD(crossSeedK)},
      {FIELD(crossSeedK), FIELD(longSeedK)}, {FIELD(dribbleStep_m), FIELD(dribbleRange_m)},
      {FIELD(breakthroughStatSpan), FIELD(statSpan)}, {FIELD(gfAngle_deg), FIELD(gfStatAngle_deg)},
      {FIELD(gfStatAngle_deg), FIELD(gfFlagAngle_deg)}, {FIELD(gfDistMinBand_m), FIELD(gfDistMin_m)},
      {FIELD(gfDistMin_m), FIELD(gfClass2Dist_m)}, {FIELD(gfClass2Dist_m), FIELD(gfDistMax_m)},
      {FIELD(bsOppDistSq_m2), FIELD(bsCornerDistSq_m2)}, {FIELD(bsAlignDist_m), FIELD(bsAlignNeed_m)},
      {FIELD(bsAlignAngle_deg), FIELD(bsFacingLimit_deg)}, {FIELD(bsFacingLimit_deg), FIELD(bsHumanFacingLimit_deg)},
      {FIELD(bsNearBox_m), FIELD(bsNearSum_m)}, {FIELD(bsFacingLimit_deg), FIELD(bsLane2Cone_deg)},
      {FIELD(bsLane2XNear_m), FIELD(bsLane2XFar_m)},
      {FIELD(cbSpeedBranch_kmh), FIELD(cbFastAlign_kmh)}};
  for (const auto& [low, high] : ordered) EXPECT_LT((*k).*low.field, (*k).*high.field) << low.name << " and " << high.name;
  EXPECT_FLOAT_EQ(k->finishingFloor + k->finishingSpan, k->finishingTop);
  // A top-rated finisher's near range stays inside the far range.
  EXPECT_LT(k->nearCentral_m + k->finishingBoost_m, k->farCentral_m);
  EXPECT_GE(k->planRollSlot, 0);
  // The dribble search: a 72-heading circle, a positive edge band and range.
  EXPECT_FLOAT_EQ(std::fmod(360.0f, k->dribbleDirections), 0.0f);
  EXPECT_LT(k->threatFalloff, 0.0f);
  // The plan P table's stat gains are read from the image, not left at zero:
  // the synthetic set assigns them, so only this loader test can catch a
  // missing load. At stat = floor + span the ramp is saturated, so each plan's
  // score is its base plus exactly its own gain.
  EXPECT_FLOAT_EQ(pes::PlanStartProbability(pes::kPlanBreakthrough, *k, k->statFloor + k->statSpan,
                                            false, true, false),
                  k->breakthroughComBase + k->breakthroughStatGain);
  EXPECT_FLOAT_EQ(pes::PlanStartProbability(pes::kPlanCross, *k, k->statFloor + k->statSpan, true,
                                            false, false),
                  k->crossBase + k->crossStatGain);
  // Breakthrough's ramp divisor is its own (0x14259be1c, where the shared
  // span is 0x1425a9460): its term saturates at stat 90, the shared span's at
  // 99, so only Breakthrough is at full gain by stat 90.
  EXPECT_FLOAT_EQ(pes::PlanStartProbability(pes::kPlanBreakthrough, *k,
                                            k->statFloor + k->breakthroughStatSpan, false, true,
                                            false),
                  k->breakthroughComBase + k->breakthroughStatGain);
  // The lane-gated units (0x14212ABA0's lane request, 0x1421265C0's gates) and the lane core's own
  // table the bundle carries: relations only, no pinned numbers.
  EXPECT_FLOAT_EQ(k->gfZoneDist_m, k->gfClass2Dist_m);  // one load site (0x14259BE0C)
  // BackSpace (0x142129110's lane branch and block 2, 0x1421226C0's gates, 0x142125140's picker):
  // relations only, no pinned numbers.
  EXPECT_FLOAT_EQ(k->bsAlignDist_m, k->bsAngleLimitGap_m);  // one load site (0x14259BDEC)
  EXPECT_FLOAT_EQ(k->bsFarDist_m, k->bsNearBox_m);  // one load site (0x14259BE1C)
  EXPECT_LT(k->bsLane2Floor_deg, 0.0f);
  EXPECT_FLOAT_EQ(k->bsLane2Floor_deg, -k->bsLane2Cap_deg);  // -20.0 vs 20.0
  EXPECT_FLOAT_EQ(k->bsLane2XFar_m - k->bsLane2XNear_m, k->bsLane2XSpan_m);  // 15 - 3 = 12
  EXPECT_FLOAT_EQ(k->bsLane2Base_m, k->bsAlignDist_m);  // one load site (0x14259BDEC)
  EXPECT_FLOAT_EQ(k->bsLane2LenMin_m, k->bsLane2XNear_m);  // one load site (0x14258C264)
  EXPECT_FLOAT_EQ(k->bsTailFacing_deg, k->bsFacingLimit_deg);  // one load site (0x14259BE5C)
  EXPECT_FLOAT_EQ(k->bsTailPad_m, k->bsBallHeight_m);  // one load site (0x14256AE1C)
  EXPECT_FLOAT_EQ(k->cbCrowd_m, k->bsLane2LenMin_m);  // one load site (0x14258C264)
  EXPECT_FLOAT_EQ(k->cbBoxAngle_deg, k->bsTailDistSq_m2);  // one load site (0x14253EE30)
  EXPECT_FLOAT_EQ(k->cbAdvance_m, k->bsFarDist_m);  // one load site (0x14259BE1C)
  EXPECT_GT(k->lane.radToDeg, 0.0f);
  EXPECT_GT(k->lane.coneFloor_deg, 0.0f);
  EXPECT_GT(k->lane.trig.tabScale, 0.0f);
}

}  // namespace

TEST(PassForward, MarksDefaultToTheFieldInfoTable) {
  const pes::PassForwardInput in;
  EXPECT_FLOAT_EQ(in.halfLen_m, pesFieldHalfLength);
  EXPECT_FLOAT_EQ(in.goalHalfWidth_m, pesGoalInnerHalfWidth);
  EXPECT_FLOAT_EQ(in.goalAreaHalfWidth_m, pesGoalAreaHalfWidth);
}

// --- the MiddleShot start skill (report 4.4) and the pass command (report 9.1) ---

TEST(PesCarrierPlan, MiddleShotSkillCountsRisingShotsOnItsOwn) {
  EXPECT_TRUE(pes::MiddleShotSkill(false, false, false, true));
  EXPECT_FALSE(pes::MiddleShotSkill(false, false, false, false));
}

TEST(PesCarrierPass, ThroughIsGFsLongPassOnThePesPath) {
  EXPECT_EQ(pes::PesPassFunctionType(pes::kPassThrough), e_FunctionType_LongPass);
  EXPECT_EQ(pes::PesPassFunctionType(pes::kPassLong), e_FunctionType_HighPass);
  EXPECT_EQ(pes::PesPassFunctionType(pes::kPassShort), e_FunctionType_ShortPass);
}

// --- the unit table: the list builder (0x1421112c0) ---

TEST(PesCarrierList, EveryListIsTheEightCommonKindsAndThePlansOwn) {
  using In = pes::UnitListInput;
  const struct { const char* what; void (*set)(In&); std::vector<int> own; } cases[] = {
      {"BasicListsTheDecodedKindsInTheDecodedOrder", [](In& in) { in.plan = pes::kPlanBasic; }, {2, 3, 10, 4}},
      {"ACloseCarrierBasicListLosesTheDefaultPassKinds", [](In& in) { in.plan = pes::kPlanBasic, in.close = true; }, {}},
      {"PlanOneListsBackSpaceAndTheDefaultPassKinds", [](In& in) { in.plan = pes::kPlanBreakthrough; }, {2, 3, 4, 10}},
      {"PlanOneInTheCentralCloseBandListsNoPassKinds", [](In& in) { in.plan = pes::kPlanBreakthrough, in.central = in.close = true; }, {}},
      // TheWideSideTailAddsSevenAndSixOnlyWhenThePlanAsksForIt
      {"no wide-side tail", [](In& in) { in.plan = pes::kPlanLong; }, {9}},
      {"wide-side tail by the plan's mode", [](In& in) { in.plan = pes::kPlanLong, in.planMode = 3; }, {9, 7, 6}},
      {"wide-side tail by the latch", [](In& in) { in.plan = pes::kPlanLong, in.planMode = 0, in.wideSideLatch = true; }, {9, 7, 6}},
      // plan+0xD9: plans 1-3 stop after kind 2
      {"TheStopLatchCutsPlansOneToThreeAfterGoalFront", [](In& in) { in.plan = pes::kPlanBreakthrough, in.stopAfterFirst = true; }, {2}},
      // plan+0xD9 with FUN_14211CB00(plan, 10) valid: plan 4 lists only 3, 2
      {"PassThroughLosesFourAndTenOnTheOneTwoTarget",
       [](In& in) { in.plan = pes::kPlanPassThrough, in.stopAfterFirst = in.oneTwoTarget = true; }, {3, 2}},
      // imageA+0xB44 == 3: plan 1 lists 7 between 3 and 4
      {"TheWideSectorListsTheCrossForPlansOneToThree", [](In& in) { in.plan = pes::kPlanBreakthrough, in.wideSector = true; }, {2, 3, 7, 4, 10}}};
  for (const auto& c : cases) {
    In in;
    c.set(in);
    std::vector<int> want{23, 22, 0, 1, 17, 14, 11, 12};
    want.insert(want.end(), c.own.begin(), c.own.end());
    EXPECT_EQ(pes::BuildUnitList(in), want) << c.what;
  }
}

TEST(PesCarrierTable, PlanSixWithALongAnswerAdoptsTheLongPass) {
  // Plan 6 lists kind 9 and no PassForward: a Long answer in slot 9 is
  // adopted.
  pes::UnitListInput list;
  list.plan = pes::kPlanLong;
  const std::vector<int> kinds = pes::BuildUnitList(list);
  ASSERT_TRUE(std::find(kinds.begin(), kinds.end(), 4) == kinds.end());
  pes::PassAnswer fwd, lng, cross;
  lng.index = 5;
  lng.kind = pes::kPassLong;
  const std::vector<pes::UnitSlot> table = pes::FillUnitTable(kinds, false, fwd, lng, cross, {}, {});
  const auto slot = std::find_if(table.begin(), table.end(), [](const pes::UnitSlot& s) { return s.kind == 9; });
  ASSERT_TRUE(slot != table.end());
  EXPECT_EQ(slot->answer.type, pes::kAnswerPass);
  EXPECT_EQ(slot->answer.sub, pes::kPassLong);
  EXPECT_EQ(slot->answer.target, 5);
}

TEST(PesCarrierTable, PlanFiveWithACrossAnswerAdoptsTheCross) {
  // Plan 5 lists kind 7 and no PassForward: a Cross answer in slot 7 is
  // adopted.
  pes::UnitListInput list;
  list.plan = pes::kPlanCross;
  const std::vector<int> kinds = pes::BuildUnitList(list);
  ASSERT_TRUE(std::find(kinds.begin(), kinds.end(), 4) == kinds.end());
  pes::PassAnswer fwd, lng, cross;
  cross.index = 3;
  cross.kind = pes::kPassCentering;
  const std::vector<pes::UnitSlot> table = pes::FillUnitTable(kinds, false, fwd, lng, cross, {}, {});
  const auto slot = std::find_if(table.begin(), table.end(), [](const pes::UnitSlot& s) { return s.kind == 7; });
  ASSERT_TRUE(slot != table.end());
  EXPECT_EQ(slot->answer.type, pes::kAnswerPass);
  EXPECT_EQ(slot->answer.target, 3);
}

TEST(PesCarrierTable, KindThreeCarriesOnlyTheBackSpaceAnswer) {
  // The table fill: kind 3 takes the BackSpace answer now, not the cross answer behind a plan flag.
  const std::vector<int> kinds{3, 4};
  pes::PassAnswer fwd, lng, cross, goalFront, backSpace;
  backSpace.index = 3;
  backSpace.kind = pes::kPassThrough;
  const std::vector<pes::UnitSlot> table =
      pes::FillUnitTable(kinds, false, fwd, lng, cross, goalFront, backSpace);
  EXPECT_EQ(table[0].answer.type, pes::kAnswerPass);
  EXPECT_EQ(table[0].answer.sub, pes::kPassThrough);
  const std::vector<pes::UnitSlot> silent =
      pes::FillUnitTable({3}, false, fwd, lng, cross, goalFront, {});
  EXPECT_EQ(silent[0].answer.type, pes::kAnswerNone);
}

// Kind 1 is the Clear unit's slot: it takes the unit's answer (type 5 and the corridor angle) and nothing else's.
TEST(PesCarrierTable, KindOneCarriesTheClearUnitsAnswerAndItsAngle) {
  pes::PassAnswer none;
  pes::CarrierAnswer clear{pes::kAnswerClear, 0, 123.5f};
  const std::vector<pes::UnitSlot> table =
      pes::FillUnitTable({0, 1, 4}, false, none, none, none, none, none, none, none, none, clear);
  EXPECT_EQ(table[0].answer.type, pes::kAnswerNone) << "kind 0 has no shot answer";
  EXPECT_EQ(table[1].answer.type, pes::kAnswerClear);
  EXPECT_FLOAT_EQ(table[1].answer.angle_deg, 123.5f);
  EXPECT_EQ(table[2].answer.type, pes::kAnswerNone) << "the clear answer reaches kind 1 only";
  const std::vector<pes::UnitSlot> silent = pes::FillUnitTable({1}, false, none, none, none, none, none);
  EXPECT_EQ(silent[0].answer.type, pes::kAnswerNone) << "no unit answer, no clear";
}


// The answer record the walk reads (0x1C bytes, the units' writers 0x142119D20, 0x142109EB0, 0x14212A700): type at +0, 0x19 at +4,
// a pass's receiver lane slot at +8 and its PassKind at +0xC with the one-touch flag byte at +0x10, the Clear unit's angle at +8.
TEST(PesCarrierTable, TheAnswerRecordCarriesTheFieldsTheWalkReads) {
  const auto word = [](const std::array<uint8_t, 0x1C>& r, size_t at) {
    uint32_t v;
    std::memcpy(&v, r.data() + at, sizeof v);
    return v;
  };
  const auto pass = pes::EncodeAnswerRecord({pes::kAnswerPass, pes::kPassThrough, 0.0f, 7, true});
  EXPECT_EQ(word(pass, 0), static_cast<uint32_t>(pes::kAnswerPass));
  EXPECT_EQ(word(pass, 4), 0x19u);
  EXPECT_EQ(word(pass, 8), 7u);
  EXPECT_EQ(word(pass, 0xC), static_cast<uint32_t>(pes::kPassThrough));
  EXPECT_EQ(pass[0x10], 1);
  const auto clear = pes::EncodeAnswerRecord({pes::kAnswerClear, 0, 123.5f});
  EXPECT_EQ(word(clear, 0), static_cast<uint32_t>(pes::kAnswerClear));
  float angle;
  std::memcpy(&angle, clear.data() + 8, sizeof angle);
  EXPECT_FLOAT_EQ(angle, 123.5f);
  const auto none = pes::EncodeAnswerRecord({});
  EXPECT_EQ(word(none, 0), 0u) << "no answer: type 0, the walk skips the kind";
}
// --- the Dribble sub-kind chooser (report 2.1, 0x14212f1c0) and its dispatch (0x14212fe70) ---

namespace {
pes::DribbleChooserInput OpenChooser() {
  // Straight ahead: facing, plan heading and team attack all zero, nothing near, speed zero.
  pes::DribbleChooserInput in{.plan = pes::kPlanBasic, .teamMode = 2, .pressureClass = 3, .room_m = 50.0f, .laneFree = true};
  return in;
}
}  // namespace

TEST(PesCarrierChooser, EachGateOfTheSubKindChooser) {
  Check<pes::DribbleChooserInput, int>(OpenChooser(), [](const auto& in) { return pes::DribbleChooser(in, k); }, {
      {"AFreeLaneOnTheHeadingIsModeFour", [](auto&) {}, pes::kDribbleMode4},
      {"ABlockedLaneIsModeThree", [](auto& in) { in.laneFree = false; }, pes::kDribbleMode3},
      {"ARoomTestBelowTwelveMetresKeepsModeThree", [](auto& in) { in.room_m = 10.0f; }, pes::kDribbleMode3},
      // TheSideBandWidensByTwentyPerUnitOfPressure: 50 degrees is past the Basic carrier's 40, and inside 40 + 20
      {"50 degrees, no pressure", [](auto& in) { in.facing_deg = 50.0f; }, pes::kDribbleMode3},
      {"50 degrees, pressure 1", [](auto& in) { in.facing_deg = 50.0f, in.pressure = 1.0f; }, pes::kDribbleMode4},
      // PlansOneToThreeCompareWithTheirPlanHeadingNotTheAttack
      {"Basic: the attack", [](auto& in) { in.facing_deg = in.planHeading_deg = 50.0f, in.plan = pes::kPlanBasic; }, pes::kDribbleMode3},
      {"Breakthrough: his plan", [](auto& in) { in.facing_deg = in.planHeading_deg = 50.0f, in.plan = pes::kPlanBreakthrough; }, pes::kDribbleMode4},
      // ATurningCarrierIsHeldToSixtyDegreesOfHisPlanHeading
      {"turning, 70 apart", [](auto& in) { in.turning = true, in.facing_deg = 70.0f; }, pes::kDribbleMode3},
      {"turning, 20 apart", [](auto& in) { in.turning = true, in.facing_deg = 70.0f, in.planHeading_deg = 50.0f; }, pes::kDribbleMode4},
      // TheFeintNeedsItsGateAndTheCarrierPastHalfway
      {"feint past halfway", [](auto& in) { in.feintGate = in.forwardOfHalf = true; }, pes::kDribbleFeint},
      {"feint short of halfway", [](auto& in) { in.feintGate = true, in.forwardOfHalf = false; }, pes::kDribbleMode4},
      {"AVerticalDropInTeamModeOneKeepsModeThree", [](auto& in) { in.teamMode = 1, in.verticalVel = -2.0f, in.verticalLimit = -1.0f; },
       pes::kDribbleMode3},
      // AFastCarrierWithAPressureUnknownTurningFromHisVelocityIsHeld: facing 0
      {"50 degrees off his motion",
       [](auto& in) { in.pressureClass = -1, in.speed_kmh = 12.0f, in.velZero = false, in.velHeading_deg = -50.0f; }, pes::kDribbleMode3},
      {"20 degrees off his motion",
       [](auto& in) { in.pressureClass = -1, in.speed_kmh = 12.0f, in.velZero = false, in.velHeading_deg = -20.0f; }, pes::kDribbleMode4}});
}

TEST(PesCarrierDispatch, AnOverrideTurnsABlockedModeThreeIntoAHeadingButForTheLongImage) {
  Check<pes::DribbleChooserInput, int>(OpenChooser(), [](const auto& in) { return pes::DribbleSubKind(in, true, k); }, {
      {"TheLongImageRunsNoChooserAndKeepsModeThree", [](auto& in) { in.plan = pes::kPlanLong, in.laneFree = false; }, pes::kDribbleMode3},
      {"blocked", [](auto& in) { in.laneFree = false; }, pes::kDribbleHeading},
      {"free", [](auto&) {}, pes::kDribbleMode4}});
}

TEST(PesCarrierArming, AUnitNeedsItsTeamCapabilityAndAPassKindTheBall) {
  const struct { const char* what; int kind; bool cap1E, cap1C, cap1D; float ballDistSq; bool armed; } cases[] = {
      // Rule 11 (0x142111610): kind 17 answers only with the 0x1E team cap
      {"feint without 0x1E", 17, false, true, true, 0.0f, false}, {"feint", 17, true, true, true, 0.0f, true},
      {"BackSpace without 0x1C", 3, true, false, true, 0.0f, false}, {"BackSpace", 3, true, true, true, 0.0f, true},
      {"kind 6 without 0x1D", 6, true, true, false, 0.0f, false}, {"kind 6", 6, true, true, true, 0.0f, true},
      // the 5 m ball-distance gate (dist^2 <= 25) disarms a pass kind however the caps read
      {"a pass kind beyond 5 m", 4, true, true, true, 30.0f, false}, {"a pass kind at 5 m", 4, true, true, true, 25.0f, true}};
  for (const auto& c : cases) EXPECT_EQ(pes::UnitArmed(c.kind, c.cap1E, c.cap1C, c.cap1D, c.ballDistSq, k), c.armed) << c.what;
}

// A carrier at GF (20, 0) attacks -x (attack 270) and passes to a mate at GF (5, 10). PES's z is -GF y, so the
// pass runs toward -x and -z: atan2(-15, -10) = 236.31 degrees. The old +y conversion gave 303.69.
TEST(PesCarrierBearing, APassFromAManAttackingMinusXRunsAtThePesBearing) {
  EXPECT_NEAR(pes::PesBearingDeg(20.0f, 0.0f, 5.0f, 10.0f), 236.31f, 0.01f);
  // The attack axis is the same on either convention: facing -x is 270.
  EXPECT_NEAR(pes::PesBearingDeg(0.0f, 0.0f, -1.0f, 0.0f), 270.0f, 1e-3f);
}

// The lane units answer lane slots (own team 0..10, opponents 11..21, each side in its active-list order), so their
// answer indices become global player ids before a pass command resolves them. An away carrier's own slot 9 is his
// tenth man (global id 20), never the home player with id 9.
TEST(PesCarrierLaneSlots, AnAwayCarriersSlotNamesHisOwnTeamNotTheOtherSide) {
  const std::vector<int> away = {11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21};
  const std::vector<int> home = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
  EXPECT_EQ(pes::LaneSlotToGlobalId(9, away, home), 20);
  EXPECT_EQ(pes::LaneSlotToGlobalId(11, away, home), 0);
  EXPECT_EQ(pes::LaneSlotToGlobalId(22, away, home), -1);
}

// The walk reads an answer record's +8 as a man-record slot (side * 11 + squad place): an away carrier's receiver is slot 11 or
// more whichever way the answer named him (lane slot or global id), and the active-list order is not the squad order.
TEST(PesCarrierLaneSlots, AReceiverIsNamedByHisPesSlotWhateverNamedHim) {
  const std::vector<int> ownIds = {111, 112, 113}, ownSlots = {14, 11, 15};  // an away side: active order differs from squad place
  const std::vector<int> oppIds = {5, 6}, oppSlots = {2, 0};
  EXPECT_EQ(pes::ReceiverPesSlot(0, true, ownIds, oppIds, ownSlots, oppSlots), 14);    // lane 0: his first active man
  EXPECT_EQ(pes::ReceiverPesSlot(11, true, ownIds, oppIds, ownSlots, oppSlots), 2);    // lane 11: the opponents' first
  EXPECT_EQ(pes::ReceiverPesSlot(113, false, ownIds, oppIds, ownSlots, oppSlots), 15); // a pass answer's global id
  EXPECT_EQ(pes::ReceiverPesSlot(6, false, ownIds, oppIds, ownSlots, oppSlots), 0);
  EXPECT_EQ(pes::ReceiverPesSlot(99, false, ownIds, oppIds, ownSlots, oppSlots), -1);
  EXPECT_EQ(pes::ReceiverPesSlot(5, true, ownIds, oppIds, ownSlots, oppSlots), -1);  // lane 5 names nobody (3 own men)
}

TEST(PesCarrierLongUnit, ANonOwnedCarrierWithNoDangerStaysSilent) {
  // Kind 9 (0x14212AD40): without the ball and no danger flag, no answer.
  pes::LongUnitInput in;
  in.mates = {{0, 0.0f, 180.0f, 5.0f}, {1, 10.0f, 180.0f, 5.0f}};
  EXPECT_EQ(pes::PassLongUnit(in, k).index, -1);
}

TEST(PesCarrierLongUnit, TheMostAdvancedValidMateTakesIt) {
  // The picker (0x142128A20): past 10 m ahead the new mate takes it.
  pes::LongUnitInput in{.owned = true, .mates = {{0, 0.0f, 180.0f, 5.0f}, {1, 15.0f, 180.0f, 5.0f}}};
  EXPECT_EQ(pes::PassLongUnit(in, k).index, 1);
}

TEST(PesCarrierLongUnit, WithinTenMetresTheTallerMateTakesIt) {
  // Inside (-10, 10) the mate taller by more than 5 cm takes it.
  pes::LongUnitInput in{.owned = true, .mates = {{0, 0.0f, 180.0f, 5.0f}, {1, 5.0f, 190.0f, 5.0f}}};
  EXPECT_EQ(pes::PassLongUnit(in, k).index, 1);
}

TEST(PesCarrierLongUnit, AnOpenMateGetsAShortBall) {
  // 0x14212AD40's tail: openness class 4 or more goes short (b=0).
  pes::LongUnitInput in{.owned = true, .mates = {{0, 0.0f, 180.0f, 2.0f}, {1, 15.0f, 180.0f, 4.0f}}};
  EXPECT_EQ(pes::PassLongUnit(in, k).kind, pes::kPassShort);
}

TEST(PesCarrierCross, AWideCarrierAnswersACenteringBall) {
  // Kind 7 (0x142129590): the carry bearing held, the lane open, the
  // tallest mate takes the centering ball (b=2).
  pes::CrossInput in;
  in.mates = {{0, 0.0f, 180.0f, 0.0f}, {1, 5.0f, 190.0f, 0.0f}};
  EXPECT_EQ(pes::CrossUnit(in, k).kind, pes::kPassCentering);
  EXPECT_EQ(pes::CrossUnit(in, k).index, 1);
}

TEST(PesCarrierCross, ACenteringBallNeedsTheCarryBearing) {
  // Facing more than 130 degrees from the carry bearing, no answer.
  pes::CrossInput in{.carryVsFacing_deg = 140.0f, .mates = {{0, 0.0f, 180.0f, 0.0f}}};
  EXPECT_EQ(pes::CrossUnit(in, k).index, -1);
}

// The user's own constants, for the units that run the lane core: its table is in the install.
class InstalledTest : public ::testing::Test {
 protected:
  void SetUp() override {
    const char* root = std::getenv("PES21_ROOT");
    if (!root) GTEST_SKIP() << "PES21_ROOT unset: the unit runs the lane core, whose table is in the install";
    std::string err;
    auto exe = pes::PeImage::Open(std::string(root) + "/PES2021.exe", &err);
    ASSERT_TRUE(exe.has_value()) << err;
    auto loaded = pes::LoadCarrierConstants(*exe, &err);
    ASSERT_TRUE(loaded.has_value()) << err;
    k_ = *loaded;
  }

  pes::CarrierConstants k_{};
};

void Place(pes::lane::LanePlayer& man, float x, float z) {
  man.pos = {x, z};
  man.active = true;
}

// --- the GoalFront unit (kind 2; gate 0x14212ABA0, picker 0x1421265C0) ---
//
// The unit runs the lane core itself, so its constants come from the install (PES21_ROOT, as
// pes_lane_test does) and this fixture overrides the picker's gates with crisp values: these tests
// pin the structure, the loader test pins the installed numbers.

namespace {

namespace lane = pes::lane;

using GoalFrontPlayers = std::array<lane::LanePlayer, lane::kSlots>;

constexpr int kGoalFrontCarrierSlot = 3;  // a home player, so side 0

pes::GoalFrontMate GoalFrontMate(int index) {
  pes::GoalFrontMate m{.index = index, .statusValid = true, .difficulty = 0.5f, .distance_m = 12.0f, .angleToFacing_deg = 30.0f,
      .openness = 50.0f, .opennessClass = 3, .pressure = 1.0f, .zone = {10.0f, 0.0f, pes::kBandClose, pes::kSectorCentral, true}};
  return m;
}

class GoalFrontUnitTest : public InstalledTest {
 protected:
  void SetUp() override {
    InstalledTest::SetUp();
    if (IsSkipped() || HasFatalFailure()) return;
    // Crisp gates. The lane request stays the install's (20 m, 80 deg, 1 m): the situation below
    // (an opponent 10 m dead ahead) is inside it for any sane length.
    Put(k_, {{&K::gfDifficultyMax, 1.0f}, {&K::gfAngle_deg, 70.0f}, {&K::gfStatAngle_deg, 100.0f}, {&K::gfFlagAngle_deg, 120.0f},
        {&K::gfDistMin_m, 8.0f}, {&K::gfDistMax_m, 25.0f}, {&K::gfDistMinBand_m, 4.0f}, {&K::gfClass2Dist_m, 12.0f},
        {&K::gfZoneDist_m, 14.0f}, {&K::gfStatFloor, 70.0f}, {&K::gfStatBonus, 20.0f}});
    in_.players = GoalFrontPlayers{};
    Place(in_.players[kGoalFrontCarrierSlot], 0.0f, 0.0f);
    in_.carrierSlot = kGoalFrontCarrierSlot;
    in_.carrierPos = {0.0f, 0.0f};
    in_.laneHeading_deg = 180.0f;  // the lane runs toward GF +y (PES bearing 180: GF y is -PES z)
    in_.carrierStat = 50.0f;
    in_.mates = {GoalFrontMate(5)};
  }

  void BlockTheLane() {
    // The lane's theta is measured over (x, z) with dir(theta) = (sin, cos), so heading 0 runs
    // along +z and the blocker sits 10 m up that axis.
    Place(in_.players[14], 0.0f, 10.0f);
  }

  pes::GoalFrontInput in_{};
};

TEST_F(GoalFrontUnitTest, EachGateOfTheUnit) {
  const auto index = [this](const pes::GoalFrontInput& in) { return pes::GoalFrontUnit(in, k_).index; };
  // 0x14212ABA0: the lane test silences the unit when the lane is free, the central zone whatever the lane says.
  EXPECT_EQ(index(in_), -1);
  BlockTheLane();
  Check<pes::GoalFrontInput, int>(in_, index, {
      {"the lane is blocked", [](auto&) {}, 5},
      {"central", [](auto& in) { in.central = true; }, -1},
      // TheAngleGateHoldsFromTenMetresOut (0x1421265C0): the angle is not read inside the distance gate's floor
      {"over the distance band", [](auto& in) { in.mates[0].distance_m = 30.0f; }, -1},
      {"over the 70 limit", [](auto& in) { in.mates[0].distance_m = 20.0f, in.mates[0].angleToFacing_deg = 75.0f; }, -1},
      {"under the limit", [](auto& in) { in.mates[0].distance_m = 20.0f, in.mates[0].angleToFacing_deg = 65.0f; }, 5},
      {"inside the floor", [](auto& in) { in.mates[0].distance_m = 6.0f, in.mates[0].angleToFacing_deg = 179.0f; }, 5},
      // TheStatRaisesTheLimitForAnAICarrier (0x1421267FF): 70 < his stat + 20 (0x14063E960's bonus, added before the comparison)
      // moves the limit to 117; a human carrier never reads the stat, the flag path is his
      {"95 degrees", [](auto& in) { in.mates[0].angleToFacing_deg = 95.0f; }, -1},
      {"stat 80", [](auto& in) { in.mates[0].angleToFacing_deg = 95.0f, in.carrierStat = 80.0f; }, 5},
      {"stat 51 + 20", [](auto& in) { in.mates[0].angleToFacing_deg = 95.0f, in.carrierStat = 51.0f, in.statBonus = true; }, 5},
      {"a human", [](auto& in) { in.mates[0].angleToFacing_deg = 95.0f, in.carrierStat = 51.0f, in.statBonus = in.humanCarrier = true; }, -1},
      {"a human with the flag",
       [](auto& in) {
         in.mates[0].angleToFacing_deg = 95.0f, in.carrierStat = 51.0f;
         in.statBonus = in.humanCarrier = in.flagSet = in.flagDistFar = true;
       }, 5},
      // TheZoneAndPressureGates: central inside 15 m with a non-zero pressure class
      {"wide", [](auto& in) { in.mates[0].zone.sector = pes::kSectorWide; }, -1},
      {"not inside 15 m", [](auto& in) { in.mates[0].zone = {15.0f, 0.0f, pes::kBandClose, pes::kSectorCentral, true}; }, -1},
      {"no pressure", [](auto& in) { in.mates[0].pressure = 0.0f; }, -1},
      {"pressure 3", [](auto& in) { in.mates[0].pressure = 3.0f; }, 5},
      // TheOpennessClassLadderAndTheDifficultyGate: class 2 needs less than 15 m
      {"class 1", [](auto& in) { in.mates[0].opennessClass = 1; }, -1},
      {"class 2 at 20 m", [](auto& in) { in.mates[0].opennessClass = 2, in.mates[0].distance_m = 20.0f; }, -1},
      {"class 2 at 10 m", [](auto& in) { in.mates[0].opennessClass = 2, in.mates[0].distance_m = 10.0f; }, 5},
      {"class 0", [](auto& in) { in.mates[0].opennessClass = 0, in.mates[0].distance_m = 10.0f; }, -1},
      {"difficulty 1.5", [](auto& in) { in.mates[0].difficulty = 1.5f, in.mates[0].distance_m = 10.0f; }, -1},
      {"difficulty 1", [](auto& in) { in.mates[0].difficulty = 1.0f, in.mates[0].distance_m = 10.0f; }, 5}});
  // OnlyAStrictlyMoreOpenMateReplacesTheBest (0x1421265C0's tail): an equal openness keeps the earlier player.
  in_.mates = {GoalFrontMate(5), GoalFrontMate(7)};
  Check<pes::GoalFrontInput, int>(in_, index, {
      {"equal", [](auto& in) { in.mates[1].openness = 50.0f; }, 5},
      {"less open", [](auto& in) { in.mates[1].openness = 40.0f; }, 5},
      {"more open", [](auto& in) { in.mates[1].openness = 90.0f; }, 7},
      {"a bad status byte", [](auto& in) { in.mates[1].openness = 90.0f, in.mates[1].statusValid = false; }, 5}});
}

TEST_F(GoalFrontUnitTest, TheAnswerIsAShortPass) {
  // The answer slot writes b = 0 (the short pass).
  BlockTheLane();
  const pes::PassAnswer a = pes::GoalFrontUnit(in_, k_);
  EXPECT_EQ(a.index, 5);
  EXPECT_EQ(a.kind, pes::kPassShort);
}

TEST(PesCarrierTable, KindTwoCarriesOnlyTheGoalFrontAnswer) {
  // The table fill: kind 2 takes the GoalFront answer, in the slot the list gave it.
  const std::vector<int> kinds{4, 2};
  pes::PassAnswer fwd, lng, cross, goalFront;
  goalFront.index = 7;
  goalFront.kind = pes::kPassShort;
  const std::vector<pes::UnitSlot> table =
      pes::FillUnitTable(kinds, false, fwd, lng, cross, goalFront, {});
  EXPECT_EQ(table[0].answer.type, pes::kAnswerNone);
  EXPECT_EQ(table[1].answer.type, pes::kAnswerPass);
  EXPECT_EQ(table[1].answer.sub, pes::kPassShort);
  const std::vector<pes::UnitSlot> silent = pes::FillUnitTable({2}, false, fwd, lng, cross, {}, {});
  EXPECT_EQ(silent[0].answer.type, pes::kAnswerNone);
}

// --- the BackSpace unit (kind 3; gate 0x142129110, validator 0x1421226C0, cut-back picker
// 0x142125140) ---
//
// Like GoalFront, the unit runs the lane core, so the constants come from the install and the
// fixture overrides the gates with crisp values: these tests pin the structure, the loader test
// pins the installed numbers.

constexpr int kBackSpaceCarrierSlot = 3;  // a home player, so side 0

pes::BackSpaceMate BackSpaceMate(int index) {
  pes::BackSpaceMate m{.index = index, .statusValid = true, .teamNeed_m = 10.0f,  // over the 8 m gate-8 arm
      .recBDist_m = 12.0f,  // inside the (5, 30) band, over the 10 m angle floor
      .recBDifficulty = 0.5f, .recBClass = 4, .recAClass = 2.0f, .pressureClass = 1.0f,  // at most 1: no b-drop
      .slotStat = 1.0f, .speed_kmh = 5.0f};
  return m;
}

pes::Curve FlatCurve(float x_m) {
  pes::Curve c;
  c.x.fill(x_m);
  return c;
}

void Opponent(pes::BackSpaceInput& in, float x, float z) {
  Place(in.players[14], x, z);
}

class BackSpaceUnitTest : public InstalledTest {
 protected:
  void SetUp() override {
    InstalledTest::SetUp();
    if (IsSkipped() || HasFatalFailure()) return;
    // Crisp gates. The gate lane request stays the install's (20 m, 80 deg, 1 m).
    Put(k_, {{&K::bsOppDistSq_m2, 36.0f}, {&K::bsBallHeight_m, 1.0f}, {&K::bsCornerDistSq_m2, 225.0f}, {&K::bsPredictGain, 0.3f},
        {&K::bsBoxSkipCount, 2.0f}, {&K::bsBoxSkipMargin_m, 5.0f}, {&K::bsAngleLimitGap_m, 6.0f}, {&K::bsAlignDist_m, 6.0f},
        {&K::bsAlignNeed_m, 8.0f}, {&K::bsAlignAngle_deg, 45.0f}, {&K::bsNearBox_m, 20.0f}, {&K::bsNearSum_m, 40.0f},
        {&K::bsFarDist_m, 20.0f}, {&K::bsAngleClass, 4.0f}, {&K::bsFacingLimit_deg, 90.0f}, {&K::bsHumanFacingLimit_deg, 120.0f},
        {&K::bsLane1Len_m, 5.0f}, {&K::bsLane1Cone_deg, 30.0f}, {&K::bsLane1Rad_m, 2.0f}, {&K::bsLane2Cone_deg, 140.0f},
        {&K::bsLane2Cap_deg, 20.0f}, {&K::bsLane2Floor_deg, -20.0f}, {&K::bsLane2Gain, 2.0f}, {&K::bsLane2XNear_m, 3.0f},
        {&K::bsLane2XFar_m, 15.0f}, {&K::bsLane2XSpan_m, 12.0f}, {&K::bsLane2ZGain, 4.0f}, {&K::bsLane2Base_m, 6.0f},
        {&K::bsLane2Pad_m, 2.0f}, {&K::bsLane2LenMin_m, 3.0f}, {&K::bsTailDistSq_m2, 100.0f}, {&K::bsTailHalf, 0.5f},
        {&K::bsTailFacing_deg, 90.0f}, {&K::bsTailHeading_deg, 30.0f}, {&K::bsTailPad_m, 1.0f}, {&K::cbDist_m, 15.0f},
        {&K::cbSpeedBranch_kmh, 10.0f}, {&K::cbAlign_deg, 70.0f}, {&K::cbFastAlign_kmh, 14.0f}, {&K::cbCrowd_m, 3.0f},
        {&K::cbBoxAngle_deg, 100.0f}, {&K::cbSpeedGate_kmh, 5.0f}, {&K::cbAdvance_m, 20.0f}});
    // The passing situation: carrier at the origin facing +z, mate 5 at (0, 12) with his target
    // a metre further on, all static. The validator's lanes are empty, so it accepts; the gate
    // lane is empty, so the lane branch is skipped (mid = false).
    Place(in_.players[kBackSpaceCarrierSlot], 0.0f, 0.0f);
    Place(in_.players[5], 0.0f, 12.0f);
    in_.carrierSlot = kBackSpaceCarrierSlot;
    in_.carrierPos = {0.0f, 0.0f};
    in_.carrierFacing_deg = 180.0f;
    in_.carrierHeading_deg = 0.0f;  // against the mate's: the align gate passes
    in_.carrierSlotStat = 1.0f;
    in_.carrierNeed_m = 3.0f;  // under the mate's: the advance gate passes
    in_.attackSign = 1.0f;
    in_.teamLineOpp = 60.0f;  // the side test passes for any mate on the pitch
    in_.pitchBound8 = 60.0f;
    in_.pitchHalfLen_m = 52.5f;
    in_.pitchF6 = 52.5f;
    in_.ball = {0.0f, 0.0f};
    in_.owned = true;
    in_.plan = pes::kPlanPassThrough;
    in_.planRecordTarget = 5;
    in_.planRecordBytesOk = true;
    in_.curve = FlatCurve(-100.0f);  // far behind every mate: the curve arm passes
    pes::BackSpaceMate m = BackSpaceMate(5);
    m.pos = {0.0f, 12.0f};
    m.heading_deg = 180.0f;
    m.recBTarget = {0.0f, 13.0f};
    in_.mates = {m};
  }

  pes::BackSpaceInput in_{};
};

TEST_F(BackSpaceUnitTest, PlanFourAnswersThePlanRecordTargetThrough) {
  // 0x142129110's plan-4 arm: the validated plan-record target takes a through ball (b = 3).
  const pes::PassAnswer a = pes::BackSpaceUnit(in_, k_);
  EXPECT_EQ(a.index, 5);
  EXPECT_EQ(a.kind, pes::kPassThrough);
}

TEST_F(BackSpaceUnitTest, EachGateOfTheUnit) {
  const auto index = [this](const pes::BackSpaceInput& in) { return pes::BackSpaceUnit(in, k_).index; };
  Check<pes::BackSpaceInput, int>(in_, index, {
      // the two plan-record bytes ([1] == 0, [0] != 0) gate the plan-4 answer before the validator
      {"ThePlanRecordBytesKillTheAnswer", [](auto& in) { in.planRecordBytesOk = false; }, -1},
      // the validator 0x1421226C0: gate 1 is the target's b6c status 0xB
      {"TheValidatorRejectsABadStatus", [](auto& in) { in.mates[0].statusValid = false; }, -1},
      // TheValidatorRejectsADifficultTarget: gates 3 and 9, record B's difficulty over 1; danger skips gate 3 only
      {"difficult", [](auto& in) { in.mates[0].recBDifficulty = 1.5f; }, -1},
      {"difficult, in danger", [](auto& in) { in.mates[0].recBDifficulty = 1.5f, in.danger = true; }, -1},
      // TheValidatorRejectsAlignedHeadings: gate 8, headings within 45 degrees of his 180 (need under 8 m, distance over 6);
      // both comparisons are strict
      {"aligned", [](auto& in) { in.mates[0].teamNeed_m = 5.0f, in.carrierHeading_deg = 170.0f; }, -1},
      {"against him", [](auto& in) { in.mates[0].teamNeed_m = 5.0f, in.carrierHeading_deg = 0.0f; }, 5},
      {"a need of exactly 8 m", [](auto& in) { in.mates[0].teamNeed_m = 8.0f, in.carrierHeading_deg = 170.0f; }, 5},
      {"exactly 45 degrees apart", [](auto& in) { in.mates[0].teamNeed_m = 5.0f, in.carrierHeading_deg = 135.0f; }, 5},
      // gate 11: an opponent in the 5 m / 30 degree lane from the ball along the record angle. It is 180 (GF +y, since PES z =
      // -GF y), so the blocker sits 3 m up that axis
      {"TheValidatorLaneOneRejectsABlocker", [](auto& in) { in.mates[0].recBAngle_deg = 180.0f, Place(in.players[14], 0.0f, 3.0f); }, -1},
      // TheLaneBranchSkipsWhenAnOpponentIsFar (0x142129110): Mid zone, free gate lane, and the nearest opponent's 9-frame
      // prediction past 6 m from the ball means no answer
      {"the opponent is far", [](auto& in) { in.mid = true, Place(in.players[14], 0.0f, 30.0f); }, -1},
      {"the opponent is inside 6 m", [](auto& in) { in.mid = true, Place(in.players[14], 5.0f, 0.0f); }, 5},
      // TheCornerTestPassesNearTheCorner (the plan-4 arm): a record-B target within 15 m of the attack corner (+52.5, 0) passes
      // without the curve gate
      {"mid-pitch target, no curve arm", [](auto& in) { in.curve.reset(); }, -1},
      {"near the corner",
       [](auto& in) {
         in.curve.reset();
         in.carrierPos = in.ball = {42.0f, 5.0f};
         in.players[kBackSpaceCarrierSlot].pos = {42.0f, 5.0f};
         in.mates[0].recBTarget = {50.0f, 5.0f};  // d2 = 31.25 < 225
         in.mates[0].pos = {48.0f, 5.0f};
         in.players[5].pos = {48.0f, 5.0f};
       }, 5},
      // TheCurveGateAdmitsAMateOnTheCurveAndRefusesOneBehind (0x1421225E0): k*mate.x >= k*curve(mate.z), frames 0. The mate stands
      // at (0, 12) and the corner arm is shut, so only the curve can admit him; the boundary is inclusive
      {"on the curve", [](auto& in) { in.curve = FlatCurve(0.0f); }, 5},
      {"behind the curve", [](auto& in) { in.curve = FlatCurve(0.5f); }, -1}});
}

TEST_F(BackSpaceUnitTest, OtherPlansAnswerTheCutBackPicker) {
  // 0x142125140: outside plan 4 the picker takes the validated mate (lane B free, distance
  // short): a through ball too.
  in_.plan = pes::kPlanBasic;
  in_.mates[0].pos = {0.0f, 8.0f};
  in_.mates[0].recBTarget = {0.0f, 9.0f};
  in_.players[5].pos = {0.0f, 8.0f};
  const pes::PassAnswer a = pes::BackSpaceUnit(in_, k_);
  EXPECT_EQ(a.index, 5);
  EXPECT_EQ(a.kind, pes::kPassThrough);
}

TEST_F(BackSpaceUnitTest, TheBDropNeedsCloseAndPressureAndClass) {
  // 0x142129110's tail: the through ball drops to short only when all three exceed 1.
  in_.plan = pes::kPlanBasic;
  in_.mates[0].pos = {0.0f, 8.0f};
  in_.mates[0].recBTarget = {0.0f, 9.0f};
  in_.players[5].pos = {0.0f, 8.0f};
  in_.mates[0].closeTest = true;
  in_.mates[0].pressureClass = 2.0f;
  in_.mates[0].recAClass = 2.0f;
  EXPECT_EQ(pes::BackSpaceUnit(in_, k_).kind, pes::kPassShort);
  in_.mates[0].pressureClass = 1.0f;
  EXPECT_EQ(pes::BackSpaceUnit(in_, k_).kind, pes::kPassThrough);
}

// --- the curve table (R2): the reader is exact on any table; the builder is checked on known defenders.
TEST(PesCarrierCurve, CurveEvalInterpolatesTheSamplesAndClampsTheEnds) {
  // 0x142139650: u = clamp(z*scale + 35, 0, 70); u == 70 returns x[70]; else the lerp of x[floor u] and the next.
  pes::Curve c;
  for (int i = 0; i < pes::kCurveSamples; ++i) c.x[i] = 0.1f * static_cast<float>(i);
  EXPECT_NEAR(pes::CurveEval(c, 0.0f), 3.5f, 1e-5f);     // u = 35: x[35]
  EXPECT_NEAR(pes::CurveEval(c, 0.5f), 3.55f, 1e-5f);    // u = 35.5: halfway from x[35] to x[36]
  EXPECT_NEAR(pes::CurveEval(c, 35.0f), 7.0f, 1e-5f);    // u = 70: the end value x[70]
  EXPECT_NEAR(pes::CurveEval(c, 100.0f), 7.0f, 1e-5f);   // clamped at 70
  EXPECT_NEAR(pes::CurveEval(c, -100.0f), 0.0f, 1e-5f);  // clamped at 0
  c.scale = -1.0f;
  EXPECT_NEAR(pes::CurveEval(c, -0.5f), 3.55f, 1e-5f);   // u = 35.5 with the sign reversed
}

class CurveTableTest : public InstalledTest {
 protected:
  void SetUp() override {
    InstalledTest::SetUp();
    if (IsSkipped() || HasFatalFailure()) return;
    // The home side attacks +x (psi 90, sign +1); its opponents are slots 11..21. One of them, slot 11,
    // is a field player at (20, 0).
    Place(players_[11], 20.0f, 0.0f);
    players_[11].positionCategory = 1;
  }

  std::array<pes::lane::LanePlayer, pes::lane::kSlots> players_{};
};

TEST_F(CurveTableTest, ADefenderBendsTheCurveBackAtFortyDegreesFromHisPoint) {
  // His segment point is 1 m on along the attack, (21, 0). Its two arms leave at psi - 180 +- 50 degrees,
  // so the lateral sample z meets the arm on its own side at x = 21 - |z| * tan(40 degrees).
  constexpr float kTan40 = 0.8391f;  // tan(40 degrees)
  const auto c = pes::BuildCurve(players_, /*carrierSide*/ 0, /*attackSign*/ 1.0f, /*psi*/ 90.0f, 52.5f, k_);
  ASSERT_TRUE(c.has_value());
  EXPECT_NEAR(c->x[35], 21.0f, 1e-3f);
  EXPECT_NEAR(c->x[45], 21.0f - 10.0f * kTan40, 1e-3f);
  EXPECT_NEAR(c->x[25], 21.0f - 10.0f * kTan40, 1e-3f);
  EXPECT_NEAR(c->x[0], 21.0f - 35.0f * kTan40, 1e-3f);
  EXPECT_FLOAT_EQ(c->scale, 1.0f);
}

TEST_F(CurveTableTest, AKeeperIsNotListed) {
  // The side's keeper (category 0) at (40, 0) would pull the curve forward; the builder skips him.
  Place(players_[12], 40.0f, 0.0f);
  players_[12].positionCategory = 0;
  const auto c = pes::BuildCurve(players_, 0, 1.0f, 90.0f, 52.5f, k_);
  ASSERT_TRUE(c.has_value());
  EXPECT_NEAR(c->x[35], 21.0f, 1e-3f);
}

TEST_F(CurveTableTest, AttackingTheOtherWayMirrorsTheCurve) {
  // The away side attacks -x (psi 270, sign -1). Its opponents are slots 0..10; the defender is at (-20, 0).
  constexpr float kTan40 = 0.8391f;  // tan(40 degrees)
  players_[11].active = false;
  Place(players_[0], -20.0f, 0.0f);
  players_[0].positionCategory = 1;
  const auto c = pes::BuildCurve(players_, /*carrierSide*/ 1, /*attackSign*/ -1.0f, /*psi*/ 270.0f, 52.5f, k_);
  ASSERT_TRUE(c.has_value());
  EXPECT_NEAR(c->x[35], -21.0f, 1e-3f);
  EXPECT_NEAR(c->x[45], -21.0f + 10.0f * kTan40, 1e-3f);
  EXPECT_FLOAT_EQ(c->scale, -1.0f);
}

TEST_F(CurveTableTest, NobodyListedGivesNoTable) {
  players_[11].active = false;
  EXPECT_FALSE(pes::BuildCurve(players_, 0, 1.0f, 90.0f, 52.5f, k_).has_value());
}

// --- the Safety unit (kind 6; gate 0x14212B520, short picker 0x142126B70, through picker
// 0x142128490) ---
//
// Like the other lane units, the constants come from the install and the fixture overrides the
// gates with crisp values.

constexpr int kSafetyCarrierSlot = 3;  // a home player, so side 0

pes::SafetyMate SafetyMate(int index) {
  pes::SafetyMate m{.index = index, .speed_kmh = 5.0f, .statusValid = true, .roleClass = 4,
      .nearestOppD2 = 900.0f,  // 30 m: over the 225 floor, under the 35 m gate
      .score = 900.0f,  // the S1 row d^2, over the 225 floor (gate 4 reads it, not nearestOppD2)
      .pressureClass = 3.0f,  // over the carrier's: the pressure gate passes
      .zoneMid = true, .recATurnAngle_deg = 90.0f,  // over 80, under 110
      .recAVsFacing_deg = 30.0f, .recADist_m = 12.0f, .recADifficulty = 0.5f, .recAClass = 3, .recBVsFacing_deg = 30.0f,
      .recBDist_m = 12.0f, .recBDifficulty = 0.5f, .recBClass = 3};
  return m;
}

class SafetyUnitTest : public InstalledTest {
 protected:
  void SetUp() override {
    InstalledTest::SetUp();
    if (IsSkipped() || HasFatalFailure()) return;
    // Crisp gates. The gate lane's cone stays the install's (80 deg); its radius is overridden.
    Put(k_, {{&K::sfFacingTurn_deg, 135.0f}, {&K::sfLaneRad_m, 3.0f}, {&K::sfKeeperDist_m, 15.0f}, {&K::sfKeeperFar_m, 40.0f},
        {&K::sfKeeperScalar, 1.5f}, {&K::sfKeeperSpeedCap, 60.0f}, {&K::sfOppD2Min, 225.0f}, {&K::sfScoreDist_m, 10.0f},
        {&K::sfTurnOver_deg, 110.0f}, {&K::sfTurnUnder_deg, 80.0f}, {&K::sfClass4Bonus, 20.0f}, {&K::sfNeedDanger, 120.0f},
        {&K::sfNeedCap, 135.0f}, {&K::sfNeedFloor, 45.0f}, {&K::sfSpeedFloor_kmh, 5.0f}, {&K::sfSpeedCeil_kmh, 25.0f},
        {&K::sfSpeedSpan_kmh, -20.0f}, {&K::sfDistCeil_m, 30.0f}, {&K::sfNeedBase, 60.0f}, {&K::sfNeedGain, 30.0f},
        {&K::sfClass5Bonus, 30.0f}, {&K::sfTurnAttack_deg, 90.0f}, {&K::sfTurnFace_deg, 45.0f}, {&K::sfCeilDefault_m, 40.0f},
        {&K::sfCeilNear_m, 15.0f}, {&K::sfCeilFar_m, 60.0f}, {&K::sfCeilOpp_m, 100.0f}, {&K::sfMateNear_m, 5.0f},
        {&K::sfMateSpeed_kmh, 20.0f}, {&K::sfFrameSpeed, 80.0f}, {&K::sfOppGate_m, 35.0f}, {&K::sfLimGain, 0.4f},
        {&K::sfLimNear_m, 10.0f}, {&K::sfLimFar_m, 20.0f}, {&K::sfLimMin_m, 3.0f}, {&K::sfOppPad_m, 2.0f},
        {&K::sfKeepPad_m, 5.0f}, {&K::sfOuterTurn_deg, 50.0f}, {&K::sfPressDist_m, 15.0f}, {&K::sfLaneDivisor, 5.0f},
        {&K::sfLaneLenMin_m, 4.0f}, {&K::sfLaneLenMax_m, 12.0f}, {&K::sfLaneCone_deg, 220.0f}, {&K::sfTieDiff_deg, 130.0f},
        {&K::sfTiePress, 9.0f}, {&K::sfTieCornerSq, 1600.0f}, {&K::sfTieGap_m, 5.0f}, {&K::sfThruIdle, 3.0f},
        {&K::sfThruPress, 9.0f}, {&K::sfThruCarrierSq, 1600.0f}, {&K::sfThruRowSq, 900.0f}, {&K::sfThruAlign_deg, 70.0f},
        {&K::sfThruAim_deg, 135.0f}, {&K::sfThruClass, 3.0f}, {&K::sfThruFacing_deg, 60.0f}, {&K::sfThruNearSq, 100.0f},
        {&K::sfThruFarSq, 900.0f}, {&K::sfThruLaneLen_m, 10.0f}, {&K::sfThruLaneCone_deg, 60.0f}, {&K::sfThruLaneRad_m, 5.0f}});
    // The passing situation: k = 0 (no pressure), so the short branch answers. The gate lane
    // must be BLOCKED: the opponent at (0, 5) sits in the 80-deg cone about heading 0 (along
    // +z) with len = 52.5 (his distance to his own goal, the S1 row). Mate 5 at (0, -8) survives the short picker: turn 90
    // (under-80 false, over-110 false), dist 12 (window [5, 40], scored limit max(need, 45):
    // carrier speed 0 -> wS 1, dist 12 -> wD (12-30)/(-20) = 0.9, need = 30+60+27 = 117,
    // lim = 117 >= vsFacing 30), class 3 (floor 3, b28: pressClass 0), the one-touch lane free
    // (no opponents near (0,-8)), and the first-candidate tiebreak.
    Place(in_.players[kSafetyCarrierSlot], 0.0f, 0.0f);
    Place(in_.players[5], 0.0f, -8.0f);
    Place(in_.players[14], 0.0f, 5.0f);
    in_.carrierSlot = kSafetyCarrierSlot;
    in_.carrierPos = {0.0f, 0.0f};
    in_.carrierFacing_deg = 180.0f;
    in_.carrierSpeed_kmh = 0.0f;
    in_.laneHeading_deg = 180.0f;
    // The gate lane's length: the carrier's d^2 in the row for sign !k (0x140A714A0): the goal at +xg.
    in_.carrierGateD2_m2 = 52.5f * 52.5f;
    in_.attackSign = 1.0f;
    in_.sideAngle_deg = 180.0f;
    in_.ball = {0.0f, 0.0f};
    in_.carrierPressClass = 0;
    in_.teamLineB = 60.0f;
    in_.teamLineOpp = 60.0f;
    in_.pitchHalfLen_m = 52.5f;
    in_.pitchBound8 = 60.0f;  // F[8]: the validator's gate 3 bound on the target's x
    in_.planHeading_deg = 0.0f;
    pes::SafetyMate m = SafetyMate(5);
    m.pos = {0.0f, -8.0f};
    in_.mates = {m};
  }

  pes::SafetyInput in_{};
};

TEST_F(SafetyUnitTest, NoPressureAnswersTheShortMate) {
  // 0x14212B520 with k = 0: the short picker's mate takes a short ball (b = 0).
  const pes::PassAnswer a = pes::SafetyUnit(in_, k_);
  EXPECT_EQ(a.index, 5);
  EXPECT_EQ(a.kind, pes::kPassShort);
}

TEST_F(SafetyUnitTest, EachGateOfTheUnit) {
  Check<pes::SafetyInput, int>(in_, [this](const auto& in) { return pes::SafetyUnit(in, k_).index; }, {
      {"AFreeGateLaneMeansNoAnswer", [](auto& in) { in.players[14].active = false; }, -1},
      // the lane's cone decides the block, not the distance alone: 9.4 m out, 45 degrees off the heading (past the 40-degree half cone)
      {"AnOpponentOffTheGateLaneLeavesTheLaneFree", [](auto& in) { in.players[14].pos = {8.0f, 5.0f}; }, -1},
      // the short picker 0x142126B70. TheScoredLimitRejectsATurnedMate: the limit is max(117, 45)
      {"turned 130", [](auto& in) { in.mates[0].recAVsFacing_deg = 130.0f; }, -1},
      {"turned 100", [](auto& in) { in.mates[0].recAVsFacing_deg = 100.0f; }, 5},
      {"TheCeilingCascadeRejectsAFarMate: 50 m over the default 40", [](auto& in) { in.mates[0].recADist_m = 50.0f; }, -1},
      // its one-touch lane: origin the ball advanced 12 m along his heading (0, toward GF -y), aimed back at the ball, length
      // clamp(12 / 5, 4, 12) = 4, so it covers z in [8, 12] at x = 0
      {"TheOneTouchLaneRejectsABlockedMate", [](auto& in) { Place(in.players[15], 0.0f, -10.0f); }, -1},
      // gate 4 (0x14259BE70 = 225) reads 0x140587E70, the S1 score row of the attack sign: the mate's d^2 to the goal behind the
      // team, 50 m. His nearest opponent, 2 m away, is not in that row
      {"TheShortGateReadsTheScoreRowNotTheNearestOpponent", [](auto& in) { in.mates[0].nearestOppD2 = 4.0f, in.mates[0].score = 2500.0f; }, 5},
      // AScoredNeedOverTheCapIsHeldTo135NotTheFloor (0x1421271C1-C6, raw asm): a class-5 mate 12 m out with a still carrier needs
      // 30 + 60 + 27 + 30 = 147
      {"a need of 147, turned 140", [](auto& in) { in.mates[0].recAClass = 5, in.mates[0].recAVsFacing_deg = 140.0f; }, -1},
      {"a need of 147, turned 100", [](auto& in) { in.mates[0].recAClass = 5, in.mates[0].recAVsFacing_deg = 100.0f; }, 5},
      // AKeeperIsHeldTo45WhateverHisNeed (0x1421271BC, raw asm)
      {"a keeper turned 100",
       [](auto& in) { in.mates[0].roleClass = 0, in.mates[0].recAClass = 5, in.mates[0].recAVsFacing_deg = 100.0f, in.pressCount1 = 1; }, -1},
      {"a keeper turned 40",
       [](auto& in) { in.mates[0].roleClass = 0, in.mates[0].recAClass = 5, in.mates[0].recAVsFacing_deg = 40.0f, in.pressCount1 = 1; }, 5},
      {"TheGoalMouthFlagSilencesTheUnit: +0x31C0", [](auto& in) { in.goalMouth = true; }, -1}});
}

TEST_F(SafetyUnitTest, PressureRunsTheThroughPicker) {
  // 0x14212B520 with k = 2 (press+0x30 > 0): the through picker's mate takes a through ball
  // (b = 3). The through run needs: idle gate (pressCount4 <= 162, or its pressure arm),
  // carrier 40+ m from his nearest opp, carrier advanced, the row scan reaching mate 5, and
  // the final lane free.
  in_.pressCount1 = 1;
  in_.pressCount4 = 0;
  // Positions carry the mirror (GF y is -PES z); the absolute headings stay as they were, so the sign of every turn holds.
  in_.sideAngle_deg = 0.0f;
  in_.laneHeading_deg = 0.0f;
  in_.carrierFacing_deg = 0.0f;
  in_.players[14].pos = {0.0f, -50.0f};  // carrier's nearest opp 50 m out (PES z = -GF y mirrors the others)
  in_.players[15].active = false;
  in_.mates[0].pos = {10.0f, 8.0f};  // advanced: k*x = 10 > 0
  in_.players[5].pos = {10.0f, 8.0f};
  in_.mates[0].recBTarget = {14.0f, 8.0f};
  in_.mates[0].recBDist_m = 12.0f;
  in_.mates[0].recBClass = 4;  // over the through picker's class-3 floor; the validator's facing gate skips
  const pes::PassAnswer a = pes::SafetyUnit(in_, k_);
  EXPECT_EQ(a.index, 5);
  EXPECT_EQ(a.kind, pes::kPassThrough);
}

// --- the OneTwo unit (kind 10; gate 0x14212AEB0, picker 0x142126A80) and the one-touch predicate
// 0x142128C10 it needs. The one-touch lane is the lane core, so the constants come from the install
// (PES21_ROOT). One situation passes every gate; each test breaks one. The carrier (home slot 3)
// stands at (30, 0) and attacks +x (attack angle 90 degrees); positions are metres.

constexpr int kOneTwoCarrier = 3;
constexpr int kOneTwoMate = 5;
constexpr int kOneTwoOpp = 14;
constexpr float kOneTwoHalfLen = 52.5f;

pes::TouchReceiver OneTwoMateAt(int index, float x, float z, float facing) {
  pes::TouchReceiver r{.index = index, .pos = {x, z}, .facing_deg = facing, .statusValid = true,
      .roleClass = 1,  // a field man: class 1, not the keeper
      .difficulty = 0.5f, .dist_m = 14.0f, .turnFacing_deg = 30.0f,  // within 60 degrees: the window's ramp is full
      .attackAngle_deg = 20.0f,  // under 120 degrees: the near window base
      .opennessClass = 3};
  return r;
}

class OneTwoUnitTest : public InstalledTest {
 protected:
  void SetUp() override {
    InstalledTest::SetUp();
    if (IsSkipped() || HasFatalFailure()) return;
    pes::TouchInput& t = in_.touch;
    Place(t.players[kOneTwoCarrier], 30.0f, 0.0f);
    Place(t.players[kOneTwoOpp], 38.0f, 0.0f);  // in the one-touch lane, 8 m out, outside the closing annulus
    Place(t.players[kOneTwoMate], 40.0f, 10.0f);
    t.carrierSlot = kOneTwoCarrier;
    t.carrierPos = {30.0f, 0.0f};
    t.attackSign = 1.0f;
    t.attackAngle_deg = 90.0f;
    t.carrierFacing_deg = 90.0f;
    t.planHeading_deg = 90.0f;  // the one-touch lane runs along +x
    t.planMode = 2;
    t.ownLine_m = -kOneTwoHalfLen;
    t.pitchBound_m = kOneTwoHalfLen;
    t.teamLevelRaw = 200;  // level 2 (x 100): G3 passes
    t.teamMode = 3;
    t.score = 2500.0f;     // 50 m: over the 40 m floor
    t.curve = FlatCurve(35.0f);  // the carrier 5 m behind the front line
    in_.carrierAngle_deg = 90.0f;
    in_.mates = {OneTwoMateAt(kOneTwoMate, 40.0f, 10.0f, 225.0f)};
  }

  pes::OneTwoInput in_{};
};

TEST_F(OneTwoUnitTest, TheFirstReceiverTakesAShortOneTouchBall) {
  // 0x14212AEB0: the angle gate passes, the one-touch holds, and the picker takes the first receiver.
  // The answer is a short ball (b = 0) with the one-touch flag.
  const pes::PassAnswer a = pes::OneTwoUnit(in_, k_);
  EXPECT_EQ(a.index, kOneTwoMate);
  EXPECT_EQ(a.kind, pes::kPassShort);
  EXPECT_TRUE(a.oneTouch);
}

TEST_F(OneTwoUnitTest, EachGateOfTheUnit) {
  Check<pes::OneTwoInput, int>(in_, [this](const auto& in) { return pes::OneTwoUnit(in, k_).index; }, {
      // TheAngleGateIsInclusiveAtNinetyDegrees (0x14212AF76, JBE): |wrap180(K+0x34 - C[4])|
      {"90 degrees off", [](auto& in) { in.carrierAngle_deg = 180.0f; }, kOneTwoMate},
      {"91 degrees off", [](auto& in) { in.carrierAngle_deg = 181.0f; }, -1},
      // AClosingOpponentOpensTheGateAgainstTheAngle (0x140A4E720): 4 m ahead of the carrier's 16-frame point, inside the attack
      // bearing, d2 = 16 in (0, 36), he counts even though the carrier faces away from the attack
      {"180 degrees off", [](auto& in) { in.carrierAngle_deg = 270.0f; }, -1},
      {"180 degrees off, closed", [](auto& in) { in.carrierAngle_deg = 270.0f, in.touch.players[kOneTwoOpp].pos = {34.0f, 0.0f}; }, kOneTwoMate},
      // the receiver predicate 0x142124950. M[r][c]: his facing within 120 degrees of the bearing to the carrier; this is 135
      {"AReceiverWhoDoesNotFaceTheCarrierIsRejected", [](auto& in) { in.mates[0].facing_deg = 180.0f; }, -1},
      // TheDifficultyLimitIsOneBeyondFifteenMetresAndTwoNearer: band 1
      {"20 m, difficulty 1.5", [](auto& in) { in.mates[0].dist_m = 20.0f, in.mates[0].difficulty = 1.5f; }, -1},
      {"20 m, difficulty 0.9", [](auto& in) { in.mates[0].dist_m = 20.0f, in.mates[0].difficulty = 0.9f; }, kOneTwoMate},
      {"14 m, difficulty 1.5", [](auto& in) { in.mates[0].dist_m = 14.0f, in.mates[0].difficulty = 1.5f; }, kOneTwoMate},
      {"TheReceiverNeedsHisStatus: b6c is 0xB", [](auto& in) { in.mates[0].statusValid = false; }, -1},
      // TheReceiverGateIsHisRoleClassNotTheKeeper: 0x142124A83 exits on snapshot[0xD] == 0, T(side)+0x4BD4[r%11], his role class
      {"a keeper", [](auto& in) { in.mates[0].roleClass = 0; }, -1},
      {"a field man", [](auto& in) { in.mates[0].roleClass = 1; }, kOneTwoMate},
      // TheFirstListedReceiverThatPassesTakesIt: 0x142126A80's loop
      {"mate 7 listed first",
       [](auto& in) { in.mates = {OneTwoMateAt(7, 40.0f, -10.0f, 315.0f), OneTwoMateAt(kOneTwoMate, 40.0f, 10.0f, 225.0f)}; }, 7},
      {"mate 7 listed second",
       [](auto& in) { in.mates = {OneTwoMateAt(kOneTwoMate, 40.0f, 10.0f, 225.0f), OneTwoMateAt(7, 40.0f, -10.0f, 315.0f)}; }, kOneTwoMate},
      // the one-touch 0x142128C10. G11: the lane 15 m along the plan heading must hold an opponent
      {"TheOneTouchLaneMustBeBlocked", [](auto& in) { in.touch.players[kOneTwoOpp].pos = {38.0f, 30.0f}; }, -1},
      // G11sLaneRunsAlongThePlanHeadingNotTheAttack: theta is ctx7+0xC0; the attack direction is another field (T+0x250). The
      // opponent is 8 m along +x
      {"plan 90", [](auto& in) { in.touch.planHeading_deg = 90.0f; }, kOneTwoMate},
      {"plan 0", [](auto& in) { in.touch.planHeading_deg = 0.0f; }, -1},
      {"plan 0, attack 0", [](auto& in) { in.touch.planHeading_deg = in.touch.attackAngle_deg = 0.0f; }, -1},
      {"plan 90, attack 0", [](auto& in) { in.touch.planHeading_deg = 90.0f, in.touch.attackAngle_deg = 0.0f; }, kOneTwoMate},
      // TheTeamLevelIsTheRawLevelOverOneHundred, G3: 0x140A40BD0 reads +0xA294 (zero when +0xA29C is set); 0x140A60360 compares
      // that level / 100 with 2
      {"TheTeamLevelGateNeedsLevelTwo", [](auto& in) { in.touch.teamLevelRaw = 100; }, -1},
      {"raw level 199", [](auto& in) { in.touch.teamLevelRaw = 199; }, -1},
      {"raw level 200", [](auto& in) { in.touch.teamLevelRaw = 200; }, kOneTwoMate},
      {"raw level 200, zeroed", [](auto& in) { in.touch.teamLevelRaw = 200, in.touch.teamLevelZero = true; }, -1},
      // G4TakesTheTeamModeThreeOrFourOrACategoryFourCarrier: `0x141052E30(param_1[6]) == 3 || == 4`, or the carrier's category >= 4.
      // The mode is his Intention at bp+0x32B0+8 (writer 0x1421197B0)
      {"mode 2", [](auto& in) { in.touch.teamMode = 2; }, -1},
      {"mode 3", [](auto& in) { in.touch.teamMode = 3; }, kOneTwoMate},
      {"mode 2, category 4", [](auto& in) { in.touch.teamMode = 2, in.touch.carrierCategory = 4; }, kOneTwoMate},
      // G8's +1 is for the attack level >= 3, mode 2 or mode 3. At level 2 (base 0) the cap is 1 for mode 3 and 0 for mode 4, so
      // mode 4 opens G4 and G8 closes it
      {"G8sIncrementDoesNotCoverModeFour", [](auto& in) { in.touch.teamMode = 4; }, -1},
      // TheScoreFloorIsFortyMetresSquared, G5
      {"score 1599", [](auto& in) { in.touch.score = 1599.0f; }, -1},
      {"score 1600", [](auto& in) { in.touch.score = 1600.0f; }, kOneTwoMate}});
}

TEST_F(OneTwoUnitTest, TheG12BandIsFromTheInstallFloorUpToTheCurveOnBothAttackSigns) {
  // 0x142128C10's G12, after the lane count: floor <= k*(x - curve(z)) < 0, with the curve read at the
  // carrier's own lateral z. The floor is the install's -10 (k_.touchBand_m), so the positions follow it.
  const float bandFloor = k_.touchBand_m;
  const auto oneTouchAt = [&](float x) {
    in_.touch.carrierPos.x = x;
    in_.touch.players[kOneTwoCarrier].pos.x = x;
    return pes::OneTouch(in_.touch, k_);
  };
  // Attack +x against a flat curve at 35: the band is x - 35.
  EXPECT_TRUE(oneTouchAt(35.0f + bandFloor + 0.5f));   // band floor + 0.5: inside
  EXPECT_FALSE(oneTouchAt(35.0f + bandFloor - 0.5f));  // band below the floor
  EXPECT_TRUE(oneTouchAt(35.0f - 0.1f));               // band -0.1: just behind the line
  EXPECT_FALSE(oneTouchAt(35.0f));                     // band 0: on the line is out
  // Attack -x against a flat curve at -35: the band is -(x + 35). The lane runs along -x and holds an
  // opponent at -38, so G11 passes at every position below.
  in_.touch.attackSign = -1.0f;
  in_.touch.ownLine_m = kOneTwoHalfLen;
  in_.touch.planHeading_deg = 270.0f;
  in_.touch.players[kOneTwoOpp].pos = {-38.0f, 0.0f};
  in_.touch.curve = FlatCurve(-35.0f);
  EXPECT_TRUE(oneTouchAt(-35.0f - (bandFloor + 0.5f)));   // band floor + 0.5: inside
  EXPECT_FALSE(oneTouchAt(-35.0f - (bandFloor - 0.5f)));  // band below the floor
  EXPECT_TRUE(oneTouchAt(-35.0f + 0.1f));                 // band -0.1: just behind the line
  EXPECT_FALSE(oneTouchAt(-35.0f));                       // band 0: on the line is out
}


// --- the DirectHighBall unit (kind 11; gate 0x142129BE0) ---
//
// The carrier (slot 3) stands at (30, 0) attacking +x. The ball is low (1.2 m, under the carrier's
// 1.8 m head plus 0.1 m) and opponent 14 stands 2 m from it, so the low-ball block passes. Mate 5
// stands 12 m ahead, unmoving, scoring over 900 (no branch A). The volatile flag (K+0x6E) is on, the
// unit's own gate. The one-touch is shut unless a test opens it (team level 0).

pes::DirectHighBallMate DirectHighBallMateAt(int index, float x, float z, float score) {
  pes::DirectHighBallMate m;
  m.receiver = OneTwoMateAt(index, x, z, 270.0f);
  m.receiver.dist_m = 10.0f;
  m.heading_deg = 90.0f;       // along +x: X = 0 against the attack
  m.speed_kmh = 0.0f;
  m.tableAngle_deg = 90.0f;    // the lane heading is 90 + 180
  m.recAClass = 2;
  m.score = score;
  return m;
}

class DirectHighBallUnitTest : public InstalledTest {
 protected:
  void SetUp() override {
    InstalledTest::SetUp();
    if (IsSkipped() || HasFatalFailure()) return;
    pes::TouchInput& t = in_.touch;
    Place(t.players[kOneTwoCarrier], 30.0f, 0.0f);
    Place(t.players[kOneTwoOpp], 32.0f, 0.0f);
    Place(t.players[kOneTwoMate], 42.0f, 0.0f);
    t.carrierSlot = kOneTwoCarrier;
    t.carrierPos = {30.0f, 0.0f};
    t.attackSign = 1.0f;
    t.attackAngle_deg = 90.0f;
    t.carrierFacing_deg = 90.0f;
    t.planHeading_deg = 90.0f;
    t.planMode = 2;
    t.ownLine_m = -kOneTwoHalfLen;
    t.pitchBound_m = kOneTwoHalfLen;
    t.teamLevelRaw = 0;
    t.teamMode = 3;
    t.score = 2500.0f;
    t.curve = FlatCurve(35.0f);
    in_.ballHeight_m = 1.2f;
    in_.carrierHeight_m = 1.8f;
    in_.ball = {30.0f, 0.0f};
    in_.volatileBall = true;
    in_.mates = {DirectHighBallMateAt(kOneTwoMate, 42.0f, 0.0f, 1000.0f)};
  }

  pes::DirectHighBallInput in_{};
};

TEST_F(DirectHighBallUnitTest, ALowBallWithAnOpponentAtHisFeetGivesTheThroughBall) {
  // 0x142129BE0: the low-ball block passes, the mate is taken, his lane is free: b = 3 (through).
  const pes::PassAnswer a = pes::DirectHighBallUnit(in_, k_);
  EXPECT_EQ(a.index, kOneTwoMate);
  EXPECT_EQ(a.kind, pes::kPassThrough);
  EXPECT_FALSE(a.oneTouch);
}

TEST_F(DirectHighBallUnitTest, EachGateOfTheUnit) {
  Check<pes::DirectHighBallInput, int>(in_, [this](const auto& in) { return pes::DirectHighBallUnit(in, k_).index; }, {
      // the low-ball block runs up to the head plus 0.1 m: the ball's nearest opponent must be within 5 m (d2 25). He is 8 m off here
      {"ALowBallWithNoOpponentWithinFiveMetresGivesNothing", [](auto& in) { in.touch.players[kOneTwoOpp].pos = {38.0f, 0.0f}; }, -1},
      {"AHighBallSkipsTheLowBallBlock",
       [](auto& in) { in.touch.players[kOneTwoOpp].pos = {38.0f, 0.0f}, in.ballHeight_m = 1.95f; }, kOneTwoMate},
      {"TheLowBallLineIsTheHeadPlusTenCentimetres",
       [](auto& in) { in.touch.players[kOneTwoOpp].pos = {38.0f, 0.0f}, in.ballHeight_m = 1.85f; }, -1},
      // TheVolatileFlagAndTheFirstTimeBitSilenceTheUnit: K+0x6E and rec+1's bit 5
      {"no volatile flag", [](auto& in) { in.volatileBall = false; }, -1},
      {"the first-time bit", [](auto& in) { in.volatileBall = in.firstTimeWhileReceiving = true; }, -1},
      // TheScoreFloorIs225ExactlyKept: the branch-A gap is 100, so the mate at 42 m with his opponent 10 m away is kept too
      {"score 224", [](auto& in) { in.mates = {DirectHighBallMateAt(kOneTwoMate, 42.0f, 0.0f, 224.0f)}; }, -1},
      {"score 225", [](auto& in) { in.mates = {DirectHighBallMateAt(kOneTwoMate, 42.0f, 0.0f, 225.0f)}; }, kOneTwoMate},
      // score 500 puts the mate in branch A: his nearest opponent is 8 m away
      {"ABranchAMateWithAnOpponentWithinTenMetresIsSkipped",
       [](auto& in) {
         in.touch.players[kOneTwoOpp].pos = {34.0f, 0.0f};
         in.mates = {DirectHighBallMateAt(kOneTwoMate, 42.0f, 0.0f, 500.0f)};
       }, -1},
      // his 9-frame point must stay 3 m or more from the ball; this one is at x 31.2
      {"ANineFrameCutOffSkipsTheMate", [](auto& in) { in.mates[0].velPerFrame = {-1.2f, 0.0f}; }, -1},
      {"TheSmallestTwentySevenFrameDistanceWins whatever the list order",
       [](auto& in) { in.mates = {DirectHighBallMateAt(kOneTwoMate, 42.0f, 0.0f, 1000.0f), DirectHighBallMateAt(7, 36.0f, 4.0f, 1000.0f)}; }, 7}});
}

TEST_F(DirectHighBallUnitTest, ABackwardsMateGetsAShortBall) {
  // X = wrap180(heading - attack) = -90: past 80 degrees the ball stays short and f10 is not written.
  pes::DirectHighBallMate m = DirectHighBallMateAt(kOneTwoMate, 42.0f, 0.0f, 1000.0f);
  m.heading_deg = 180.0f;
  in_.mates = {m};
  const pes::PassAnswer a = pes::DirectHighBallUnit(in_, k_);
  EXPECT_EQ(a.index, kOneTwoMate);
  EXPECT_EQ(a.kind, pes::kPassShort);
  EXPECT_FALSE(a.oneTouch);
}

TEST_F(DirectHighBallUnitTest, ATeammateInTheLaneMakesTheBallShort) {
  // The teammate lane (the branch the decode shows is live): a team-mate standing in the 15 m lane
  // from the mate's advanced origin means the ball is not free, so it goes short.
  Place(in_.touch.players[7], 30.0f, 1.0f);
  const pes::PassAnswer a = pes::DirectHighBallUnit(in_, k_);
  EXPECT_EQ(a.index, kOneTwoMate);
  EXPECT_EQ(a.kind, pes::kPassShort);
}

TEST_F(DirectHighBallUnitTest, TheFirstTouchFlagNeedsTheOneTouchAndTheReceiver) {
  // f10 is written when the one-touch predicate and the mate's receiver predicate both hold. The
  // high ball keeps the low-ball block out of it; the mate stands off the attack line.
  in_.ballHeight_m = 2.5f;
  in_.touch.teamLevelRaw = 200;
  in_.mates = {DirectHighBallMateAt(kOneTwoMate, 42.0f, 6.0f, 1000.0f)};
  const pes::PassAnswer a = pes::DirectHighBallUnit(in_, k_);
  EXPECT_EQ(a.index, kOneTwoMate);
  EXPECT_EQ(a.kind, pes::kPassThrough);
  EXPECT_TRUE(a.oneTouch);
}

// --- the attack heading (T+0x250) is PES's bearing of the attack direction ---

TEST_F(OneTwoUnitTest, TheAttackBearingIsTheXAxisSoABehindOpponentDoesNotClose) {
  // T+0x250 has one writer, 0x1404FEBD0, which stores 0x14045DF70's MA+0x228D8 (90) for attack sign +1
  // and MA+0x228D4 (270) for -1 through 0x140A71520: the bearing is on the x axis, not z. The angle
  // gate is |wrap180(carrierAngle - attackAngle)| <= 90, and the fixture's opponent (38, 0) sits
  // outside the 6 m closing annulus, so only the convention decides the answer.
  in_.carrierAngle_deg = 270.0f;                          // the carrier faces away from the attack
  in_.touch.attackAngle_deg = pes::AttackAngleDeg(1.0f);  // 90: the difference is 180, gate shut
  EXPECT_EQ(pes::OneTwoUnit(in_, k_).index, -1);
  in_.touch.attackAngle_deg = 0.0f;  // the z-axis value the controller used before: 90, gate open
  EXPECT_EQ(pes::OneTwoUnit(in_, k_).index, kOneTwoMate);
}

TEST(PesCarrierBearing, TheAttackAngleIsTheBearingOfTheAttackDirection) {
  // The relation the axis flips: the attack bearing must equal the bearing of the +x/-x direction, not
  // the +z/-z one the old 0/180 pair named.
  const float home = pes::AttackAngleDeg(1.0f);
  const float away = pes::AttackAngleDeg(-1.0f);
  const auto wrap180 = [](float a) {
    a = std::fmod(a + 180.0f, 360.0f);
    if (a < 0.0f) a += 360.0f;
    return a - 180.0f;
  };
  EXPECT_NEAR(std::fabs(wrap180(home - 0.0f)), 90.0f, 1e-3f);   // 90 from the +z axis: the attack is on x
  EXPECT_NEAR(std::fabs(wrap180(away - 180.0f)), 90.0f, 1e-3f);
  EXPECT_NEAR(std::fabs(wrap180(home - away)), 180.0f, 1e-3f);
}

TEST(PesCarrierBearing, ACarrierFacingTheGoalHeAttacksReadsZeroDegreesOffTheAim) {
  // The shoot gate's aim-vs-facing (report 5.1: angle(ball->aim, facing) > 100 at 0x142121920, and
  // central_eval's 60/90 term). The aim of a side attacking +x is the attack bearing (90) and the
  // facing is a PES bearing, so a carrier facing +x reads 0, not 180. The old controller subtracted a
  // mirrored angle (atan2(-y, -x) = 270 - bearing) from the bearing, which inverted this.
  EXPECT_NEAR(pes::AimVsFacingDeg(1.0f, 1.0f, 0.0f), 0.0f, 1e-3f);     // facing +x, attacking +x
  EXPECT_NEAR(pes::AimVsFacingDeg(1.0f, -1.0f, 0.0f), 180.0f, 1e-3f);  // facing his own goal
  EXPECT_NEAR(pes::AimVsFacingDeg(1.0f, 0.0f, 1.0f), 90.0f, 1e-3f);    // facing +z
  EXPECT_NEAR(pes::AimVsFacingDeg(-1.0f, -1.0f, 0.0f), 0.0f, 1e-3f);    // the other end mirrors
  EXPECT_NEAR(pes::AimVsFacingDeg(-1.0f, 1.0f, 0.0f), 180.0f, 1e-3f);
}

// --- the stock team level (G3's input): class x 100, from the install ---

TEST(PesCarrierInstall, TheStockTeamLevelIsAClassScaledByAHundred) {
  const char* root = std::getenv("PES21_ROOT");
  if (!root) GTEST_SKIP() << "PES21_ROOT not set";
  std::string err;
  auto exe = pes::PeImage::Open(std::string(root) + "/PES2021.exe", &err);
  ASSERT_TRUE(exe) << err;
  auto k = pes::LoadCarrierConstants(*exe, &err);
  ASSERT_TRUE(k) << err;
  // 0x140A602B0 stores clamp(class x 100, 0, 700) with class = the masked global (0x14810F4E0 ^ the
  // immediate at 0x15B5D8378); 0x140A602B0 is the scale, 0x140A602B5 the cap. GF has no
  // match-setting selector, so the value is the stock default class.
  EXPECT_GT(k->teamLevelRaw, 0);                      // read, not left at the 0 stand-in
  EXPECT_EQ(k->teamLevelRaw % 100, 0);                // a class scaled by the game's own 100
  EXPECT_LE(k->teamLevelRaw / 100, 7);                // inside 0x144286B70's 7-class cap
  EXPECT_GE(k->teamLevelRaw / 100, 2);                // the stock class opens G3 (0x140A60360's >= 2)
}

// --- G4's team mode: the carrier's Intention, written by 0x1421197B0 at bp+0x32B0+8 ---
//
// Read in order (raw asm 0x142119862..0x142119CD2): 4 is absorbing (0x142119868), then the
// shoot-zone angle test (0x1421198FC), then 3 (0x14211993A), then 2 (0x142119956), then the
// corridor block whose only stores are 2 (0x142119AD9), 1 (0x142119CB8) and 0 (the `xor edi,edi` at
// 0x1421199B8 reaching 0x142119CD2 past the `ja`). The reader 0x141052E30 = *(u32*)(p+8).

namespace {
// Every gate of the writer off: the penalty test under its line, the B3C/B58 lead test under its
// limit (so `B58 + 10 > B3C` is false), the shoot-zone test off and the corridor block shut.
pes::IntentionInput QuietIntention() {
  pes::IntentionInput in{.penaltyLine_m = 36.14f, .ballLimit_m = 1000.0f};
  return in;
}
}  // namespace

TEST(PesCarrierIntention, EveryArmOfTheWriterInItsOrder) {
  const struct { const char* what; int previous; void (*set)(pes::IntentionInput&); int want; } cases[] = {
      {"FourIsAbsorbing", 4, [](auto&) {}, 4},
      // TheShootZoneAngleTestGivesFour (0x1421198FC): IsClose(pred+0x9CC) and |wrap180(bp+0x2C - bp+0x4C)| < 100 (0x14253EE30, strict)
      {"close, 99 degrees", 1, [](auto& in) { in.closeBand = true, in.headingDiff_deg = 99.0f; }, 4},
      {"close, 100 degrees", 1, [](auto& in) { in.closeBand = true, in.headingDiff_deg = 100.0f; }, 2},
      {"not close, 0 degrees", 1, [](auto& in) { in.closeBand = false, in.headingDiff_deg = 0.0f; }, 2},
      // ThreeIsStickyAndThePenaltyAndLeadTestsGiveThree (0x142119909..0x142119938): prev == 3, or F[6] < attackSign*K.x, or
      // B3C <= B58 + 10 (0x142588210), both strict
      {"three is sticky", 3, [](auto&) {}, 3},
      {"past the penalty line", 1, [](auto& in) { in.attackDot = 36.15f; }, 3},
      {"on the penalty line", 1, [](auto& in) { in.attackDot = 36.14f; }, 2},
      {"B58 + 10 > B3C", 1, [](auto& in) { in.attackDot = 0.0f, in.ballLead_m = 24.0f, in.ballLimit_m = 33.0f; }, 3},
      {"B58 + 10 == B3C", 1, [](auto& in) { in.attackDot = 0.0f, in.ballLead_m = 24.0f, in.ballLimit_m = 34.0f; }, 2},
      // TheCorridorBlockGivesOneTwoOrZero (0x142119960): behind the guard (team+4 < 2 and prev != 2) and after both queries answer
      // (0x1421B7D40 count > 1 at 0x142119C91), the value is 1 when the block's own gate holds (0x142119C9A) and 0 when it does not
      // (the `xor edi,edi` path). Every other outcome latches at 2 (0x142119AD9)
      {"corridor", 1, [](auto& in) { in.corridorGuard = in.corridorAnswered = in.corridorState1 = true; }, 1},
      {"corridor, its gate shut", 1, [](auto& in) { in.corridorGuard = in.corridorAnswered = true, in.corridorState1 = false; }, 0},
      {"corridor, no answer", 1, [](auto& in) { in.corridorGuard = true, in.corridorAnswered = in.corridorState1 = false; }, 2},
      {"corridor, no guard", 1, [](auto& in) { in.corridorAnswered = true, in.corridorGuard = in.corridorState1 = false; }, 2},
      {"corridor after 2", 2, [](auto& in) { in.corridorGuard = in.corridorAnswered = true, in.corridorState1 = false; }, 2}};
  for (const auto& c : cases) {
    pes::IntentionInput in = QuietIntention();
    c.set(in);
    EXPECT_EQ(pes::NextIntention(c.previous, in, k), c.want) << c.what;
  }
}

}  // namespace

// K+0x6E (FUN_14063A490, 0x14063AA5E..0x14063AA91): set when the ctx4 height K+0x44 is above the
// carrier's height byte P+0xA1 / 100, and only while K+0x6C is 0 (0x14063AA62). Heights in metres.
TEST(CarrierVolatileBall, IsSetWhenTheBallIsAboveTheCarriersHeight) {
  pes::VolatileBallInput in{.ballHeight_m = 1.95f, .carrierHeight_m = 1.80f};
  EXPECT_TRUE(pes::VolatileBall(in));
  in.ballHeight_m = 1.50f;
  EXPECT_FALSE(pes::VolatileBall(in));
  in.ballHeight_m = 1.80f;  // strict: K+0x44 > byte / 100 (comiss at 0x14063AA8C)
  EXPECT_FALSE(pes::VolatileBall(in));
  in.ballHeight_m = 1.95f;
  in.humanCarrier = true;  // K+0x6C != 0 skips the write (0x14063AA62)
  EXPECT_FALSE(pes::VolatileBall(in));
}

// K+0x6E's ball-track arm (0x14063AB01..0x14063AB06): B+0x4C != 0, B+0x80 == 0 and r14 == 0 (d1 >= d2, 2-D).
TEST(CarrierVolatileBall, TheTrackArmSetsItWhenTheBallIsNotNearerItsAnchor) {
  pes::VolatileBallInput in{.ballTrackFlag = true, .ball = {0.0f, 0.0f},
      .anchor = {1.0f, 0.0f},  // d1 = 1: the ball is nearer its anchor, so r14 = 1 and the arm is off
      .target = {10.0f, 0.0f}};  // d2 = 100
  EXPECT_FALSE(pes::VolatileBall(in));
  in.anchor = {10.0f, 0.0f};  // d1 = 100 >= d2 = 1 (the target is now at 1): r14 = 0, so the arm sets K+0x6E
  in.target = {1.0f, 0.0f};
  EXPECT_TRUE(pes::VolatileBall(in));
  in.ballFlag80 = true;       // B+0x80 != 0 makes r14b nonzero, so the arm is off
  EXPECT_FALSE(pes::VolatileBall(in));
  in.ballFlag80 = false;
  in.ballTrackFlag = false;   // B+0x4C == 0: no arm
  EXPECT_FALSE(pes::VolatileBall(in));
}

// PES 2021's receiver status (0x142117c30): which team-mates a pass unit is offered.
pes::ReceiverStatusInput AMateAtRest() {  // 20 m behind the carrier, inside the pitch, onside
  pes::ReceiverStatusInput in{.pos = {-20.0f, 0.0f}, .attackSign = 1.0f, .offsideLine_m = 60.0f, .halfLen_m = pesFieldHalfLength,
      .halfWidth_m = pesFieldHalfWidth};
  return in;
}

TEST(ReceiverStatus, EveryStatusOfAMate) {
  pes::CarrierConstants words{};
  words.animeClassWord[2] = 1u << 9;  // MOVE, given a synthetic word with bit 9 here (not the install's word)
  using In = pes::ReceiverStatusInput;
  Check<In, int>(AMateAtRest(), [&](const In& in) { return int(pes::ReceiverStatusOf(in, in.anime == 2 ? words : pes::CarrierConstants{})); }, {
      {"ABackwardMateAtRestIsOffered", [](In&) {}, pes::kReceiverValid},
      // AMateAheadOfTheOffsideLineIsOffside
      {"the line 10 m behind him", [](In& in) { in.pos = {30.0f, 0.0f}, in.offsideLine_m = 20.0f; }, pes::kReceiverOffside},
      {"the line past him", [](In& in) { in.pos = {30.0f, 0.0f}, in.offsideLine_m = 40.0f; }, pes::kReceiverValid},
      // AMateWhoseEighteenFrameTargetLeavesThePitchIsPredictedOff: 50 + 18 * 0.2 = 53.6 m, past the 52.56 m goal line
      {"running off", [](In& in) { in.pos = {50.0f, 0.0f}, in.velPerFrame = {0.2f, 0.0f}; }, pes::kReceiverPredictedOff},
      {"at rest by the line", [](In& in) { in.pos = {50.0f, 0.0f}, in.velPerFrame = {0.0f, 0.0f}; }, pes::kReceiverValid},
      // ATripAnAnimeClassWithBusyBitAndKeeperPickupAreNotOffered
      {"STAGGER", [](In& in) { in.anime = 16; }, pes::kReceiverBusy8},
      {"MOVE with bit 9", [](In& in) { in.anime = 2; }, pes::kReceiverBusy7},
      {"KP_PICKUP_BALL", [](In& in) { in.anime = 87; }, pes::kReceiverBusy9},
      // AMateOffThePitchTheCarrierAndTheSetPieceTakerAreNotOffered
      {"off the pitch", [](In& in) { in.onPitch = false; }, pes::kReceiverNotOnPitch},
      {"the carrier", [](In& in) { in.carrier = true; }, pes::kReceiverCarrier},
      {"the set-piece taker", [](In& in) { in.setPieceTaker = true; }, pes::kReceiverSetPiece}});
}

TEST(ReceiverStatus, TheOffsideLineIsTheDeepestOfTheFirstFiveNonKeepersAndTheBall) {
  // Attacking +x: the first five listed men, a keeper skipped, and the ball, all 16 frames ahead.
  const std::vector<pes::OffsideEntry> listed = {
      {20.0f, 0.0f, false}, {45.0f, 0.0f, true}, {30.0f, 0.0f, false},
      {25.0f, 0.0f, false}, {10.0f, 0.0f, false}, {50.0f, 0.0f, false}};  // the sixth is not read
  EXPECT_FLOAT_EQ(pes::CarrierOffsideLine(1.0f, listed, -40.0f, 0.0f, 16), 30.0f);
  // The ball at 1.5 m a frame is 10 + 16 * 1.5 = 34 m, past the line.
  EXPECT_FLOAT_EQ(pes::CarrierOffsideLine(1.0f, listed, 10.0f, 1.5f, 16), 34.0f);
}

TEST(ReceiverStatus, ALineManIsReadSixteenFramesAhead) {
  // At 1 m a frame, a man on 10 m is on 26 m after 16 frames.
  EXPECT_FLOAT_EQ(pes::CarrierOffsideLine(1.0f, {{10.0f, 1.0f, false}}, -40.0f, 0.0f, 16), 26.0f);
}

TEST(ReceiverStatus, TheLineStartsAtHalfwayAndFollowsTheAttackDirection) {
  // Everyone behind halfway leaves the line on halfway: the running maximum starts at 0.
  EXPECT_FLOAT_EQ(
      pes::CarrierOffsideLine(1.0f, {{-40.0f, 0.0f, false}, {-35.0f, 0.0f, false}}, -20.0f, 0.0f, 16),
      0.0f);
  // Attacking -x (s = -1), the deepest is the most negative x: -30.
  EXPECT_FLOAT_EQ(pes::CarrierOffsideLine(-1.0f,
                                          {{-20.0f, 0.0f, false}, {-30.0f, 0.0f, false},
                                           {-25.0f, 0.0f, false}},
                                          0.0f, 0.0f, 16),
                  -30.0f);
}

TEST(ReceiverStatusInstall, TheOffsideFramesAndTheAnimeWordsAreTheInstallsValues) {
  const char* root = std::getenv("PES21_ROOT");
  if (!root) GTEST_SKIP() << "PES21_ROOT not set";
  std::string err;
  auto exe = pes::PeImage::Open(std::string(root) + "/PES2021.exe", &err);
  ASSERT_TRUE(exe) << err;
  auto k = pes::LoadCarrierConstants(*exe, &err);
  ASSERT_TRUE(k) << err;
  // int(54 x 0.30) = 16 frames.
  EXPECT_EQ(pes::ReceiverOffsideFrames(*k), 16);
  pes::ReceiverStatusInput in = AMateAtRest();
  in.anime = 56;  // bit 9 of its word (FUN_140a6e450)
  EXPECT_EQ(pes::ReceiverStatusOf(in, *k), pes::kReceiverBusy7);
  in.anime = 73;  // bit 27 of its word (FUN_140a6e110)
  EXPECT_EQ(pes::ReceiverStatusOf(in, *k), pes::kReceiverBusy10);
}

// PES's sample 0 (0x140874100): the first bounce after the ball has been a metre up.
pes::TrackPoint TrackAt(float x, float height, float z) { return pes::TrackPoint{x, height, z}; }

TEST(CarrierBallTrack, TheFirstBounceAfterAMetreUpIsTheSample) {
  // Heights 0.5, 1.2 (latched), 3.0, 1.5, 0.2, 0.7: the ball falls to 0.2 and turns up at tick 5.
  const std::vector<pes::TrackPoint> track = {
      TrackAt(10.0f, 0.5f, -4.0f),  TrackAt(10.5f, 1.2f, -4.0f), TrackAt(11.0f, 3.0f, -4.0f),
      TrackAt(11.5f, 1.5f, -4.0f),  TrackAt(12.0f, 0.2f, -4.0f), TrackAt(12.5f, 0.7f, -4.0f),
      TrackAt(13.0f, 1.5f, -4.0f)};
  const pes::BounceSample s = pes::FirstBounceSample(track, 1.0f);
  EXPECT_TRUE(s.valid);
  EXPECT_FLOAT_EQ(s.xz.x, 12.5f);
  EXPECT_FLOAT_EQ(s.xz.z, -4.0f);
}

TEST(CarrierBallTrack, ABounceBeforeTheBallHasBeenAMetreUpIsNotSampled) {
  // The ball bobs at 0.1 to 0.3 m (a bounce at tick 2), then rises to 2.0 m: only the bounce after that counts.
  const std::vector<pes::TrackPoint> track = {
      TrackAt(0.0f, 0.3f, 0.0f), TrackAt(1.0f, 0.1f, 0.0f), TrackAt(2.0f, 0.3f, 0.0f),
      TrackAt(3.0f, 2.0f, 0.0f), TrackAt(4.0f, 1.0f, 0.0f), TrackAt(5.0f, 0.4f, 0.0f),
      TrackAt(6.0f, 0.9f, 0.0f)};
  const pes::BounceSample s = pes::FirstBounceSample(track, 1.0f);
  EXPECT_TRUE(s.valid);
  EXPECT_FLOAT_EQ(s.xz.x, 6.0f);
}

TEST(CarrierBallTrack, ARollingOrFallingBallHasNoSample) {
  // A ball that never rises a metre is never latched, and a fall that never turns up has no bounce.
  const std::vector<pes::TrackPoint> rolling = {TrackAt(0.0f, 0.109f, 0.0f), TrackAt(1.0f, 0.12f, 0.0f),
                                                TrackAt(2.0f, 0.109f, 0.0f), TrackAt(3.0f, 0.12f, 0.0f)};
  EXPECT_FALSE(pes::FirstBounceSample(rolling, 1.0f).valid);
  const std::vector<pes::TrackPoint> falling = {TrackAt(0.0f, 3.0f, 0.0f), TrackAt(1.0f, 2.0f, 0.0f),
                                                TrackAt(2.0f, 1.0f, 0.0f), TrackAt(3.0f, 0.5f, 0.0f)};
  EXPECT_FALSE(pes::FirstBounceSample(falling, 1.0f).valid);
}

TEST(CarrierVolatileBall, TheTrackArmSetsItOnAValidSampleWithNoSideFlag) {
  // The ball at (10, -4) with its sample at (12.5, -4): the distance test is off (K+0x40 stands in as the ball).
  pes::VolatileBallInput in{.ballTrackFlag = true, .ball = {10.0f, -4.0f}, .anchor = {12.5f, -4.0f}, .target = {10.0f, -4.0f}};
  EXPECT_TRUE(pes::VolatileBall(in));
  in.ballFlag80 = true;  // B+0x80 set: arm B is off
  EXPECT_FALSE(pes::VolatileBall(in));
}

// K+0x40 (FUN_14063A490, 0x14063A854): the set-piece display point while the set piece runs, else the AI point.
TEST(CarrierCtxPoint, ASetPieceTakesTheDisplayPointAndOpenPlayTheCarriersAiPoint) {
  const pes::CtxPoint display{10.0f, 1.2f, -4.0f};
  const pes::CtxPoint aiPoint{-20.0f, 0.0f, 3.0f};
  const pes::CtxPoint inSetPiece = pes::CarrierCtxPoint(true, display, aiPoint);
  EXPECT_FLOAT_EQ(inSetPiece.x, 10.0f);
  EXPECT_FLOAT_EQ(inSetPiece.y, 1.2f);
  EXPECT_FLOAT_EQ(inSetPiece.z, -4.0f);
  const pes::CtxPoint openPlay = pes::CarrierCtxPoint(false, display, aiPoint);
  EXPECT_FLOAT_EQ(openPlay.x, -20.0f);
  EXPECT_FLOAT_EQ(openPlay.y, 0.0f);
  EXPECT_FLOAT_EQ(openPlay.z, 3.0f);
}

// PES 2021's scored limit (0x142126B70 L183-232, asm): a keeper's limit is the 45 floor (0x1421271BC), and a field
// mate's is clamp(need, 45, 135): a need over the 135 cap gives 135, not the floor.
TEST(CarrierShortLimit, AKeeperIsAt45AndAFieldMateIsCappedAt135) {
  pes::CarrierConstants k{.sfScoreDist_m = 10.0f,  // 0x142588210
      .sfClass4Bonus = 20.0f,  // 0x14259BE1C
      .sfNeedDanger = 120.0f,  // 0x14256AE30
      .sfNeedCap = 135.0f,  // 0x14259BE60
      .sfNeedFloor = 45.0f,  // 0x14259BE30
      .sfSpeedFloor_kmh = 5.0f,  // 0x14259222C
      .sfSpeedCeil_kmh = 25.0f,  // 0x14259BE20
      .sfSpeedSpan_kmh = -20.0f,  // 0x1425A946C
      .sfDistCeil_m = 30.0f,  // 0x142591140
      .sfNeedBase = 60.0f,  // 0x14259A764
      .sfNeedGain = 30.0f,  // 0x142591140
      .sfClass5Bonus = 30.0f};  // 0x142591140
  pes::SafetyInput in;
  in.carrierSpeed_kmh = 0.0f;  // wS = 1: a carrier at rest
  pes::SafetyMate m{.recADist_m = 5.0f,  // wD = 1: a distance under 10 m
      .recAClass = 4};  // +20: need = 30 + 60 + 30 + 20 = 140, over the cap
  EXPECT_FLOAT_EQ(pes::ShortLimit(in, m, /*keeper*/ false, k), 135.0f);
  m.recAClass = 3;             // need = 120: inside the cap
  EXPECT_FLOAT_EQ(pes::ShortLimit(in, m, /*keeper*/ false, k), 120.0f);
  EXPECT_FLOAT_EQ(pes::ShortLimit(in, m, /*keeper*/ true, k), 45.0f);
}

// PES's speed ramp reads the CARRIER's speed (0x142127109: CALL 0x140477130 on the passer's record); the mate's speed
// only gates the mates under 5 m (0x142127337).
TEST(CarrierShortLimit, TheSpeedRampReadsTheCarriersSpeed) {
  pes::CarrierConstants k{.sfScoreDist_m = 10.0f, .sfNeedCap = 135.0f, .sfNeedFloor = 45.0f, .sfSpeedFloor_kmh = 5.0f,
      .sfSpeedCeil_kmh = 25.0f, .sfSpeedSpan_kmh = -20.0f, .sfDistCeil_m = 30.0f, .sfNeedBase = 60.0f, .sfNeedGain = 30.0f};
  pes::SafetyInput in;
  in.carrierSpeed_kmh = 30.0f;  // a carrier past 25 km/h: wS = 0
  pes::SafetyMate m{.speed_kmh = 10.0f,  // the mate's speed must not enter the ramp
      .recADist_m = 20.0f,  // wD = (20 - 30) / -20 = 0.5
      .recAClass = 3};
  // need = 0 + 60 + 0.5 * 30 = 75
  EXPECT_FLOAT_EQ(pes::ShortLimit(in, m, /*keeper*/ false, k), 75.0f);
}

// Record B's target ("into space", carrier-ai 4.3): the mate's point, then 8 m + 5 m * clamp01(speed * cos(delta) / 20)
// along the attack angle turned by sigma * 45 deg * clamp01(d / 30), sigma the side of the carrier->mate bearing.
TEST(CarrierRecordB, TheIntoSpaceTargetTurnsFromTheAttackAngleByTheNearestOpponentGap) {
  pes::CarrierConstants k{.intoSpaceTurn_deg = 45.0f,  // 0x14259BE30
      .intoSpaceTurnDist_m = 30.0f,  // 0x142591140
      .intoSpaceBase_m = 8.0f,  // 0x14259BDF4
      .intoSpaceGain_m = 5.0f,  // 0x14259222C
      .intoSpaceSpeedScale = 20.0f};  // 0x14259BE1C
  // Attacking +x (90 deg). The mate 10 m ahead, still, 30 m from his nearest opponent: sigma +1, the turn +45, the
  // direction 135 deg, the length 8 m.
  const pes::CarrierPoint a = pes::IntoSpaceTarget({0.0f, 0.0f}, {10.0f, 0.0f}, 90.0f, 0.0f, 30.0f, 90.0f, k);
  EXPECT_NEAR(a.x, 15.656854f, 1e-4f);
  EXPECT_NEAR(a.z, 5.656854f, 1e-4f);
  // No opponent near him: no turn, so the direction is the attack angle.
  const pes::CarrierPoint b = pes::IntoSpaceTarget({0.0f, 0.0f}, {10.0f, 0.0f}, 90.0f, 0.0f, 0.0f, 90.0f, k);
  EXPECT_NEAR(b.x, 18.0f, 1e-4f);
  EXPECT_NEAR(b.z, 0.0f, 1e-4f);
  // The mate at 135 deg (PES) from the carrier is on the plus side of the attack: the turn is +45, so the direction is 135 deg.
  // Running 20 km/h along it (cos 1) lengthens the target to 13 m.
  const pes::CarrierPoint c = pes::IntoSpaceTarget({0.0f, 0.0f}, {10.0f, 10.0f}, 135.0f, 20.0f, 30.0f, 90.0f, k);
  EXPECT_NEAR(c.x, 19.192388f, 1e-4f);
  EXPECT_NEAR(c.z, 19.192388f, 1e-4f);
}

// 0x1421226C0 passes 0 as the lane call's frame count (0x142122D00 stores ESI = 0), so lane 1 scans the present
// positions. The opponent 9 m up the lane runs at the origin, 1.2 m a frame: 3 m in by the mate's slot frame (5).
TEST_F(BackSpaceUnitTest, TheLaneOneScansThePresentPositionsNotTheMatesSlotFrame) {
  const char* root = std::getenv("PES21_ROOT");
  if (!root) GTEST_SKIP() << "PES21_ROOT unset: the lane constants come from the install";
  std::string err;
  auto exe = pes::PeImage::Open(std::string(root) + "/PES2021.exe", &err);
  ASSERT_TRUE(exe) << err;
  auto lk = pes::lane::LoadLaneConstants(*exe, &err);
  ASSERT_TRUE(lk) << err;
  k_.lane = *lk;
  k_.bsLane1Len_m = 5.0f;   // the immediates at 0x142122cc1 / cc8 / cd8
  k_.bsLane1Cone_deg = 30.0f;
  k_.bsLane1Rad_m = 2.0f;
  Place(in_.players[12], 0.0f, 9.0f);
  in_.players[12].vel = {0.0f, -1.2f};
  EXPECT_EQ(pes::BackSpaceUnit(in_, k_).index, 5);
}
