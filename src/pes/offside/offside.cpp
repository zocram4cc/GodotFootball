// Every number is PES's (0x1405B5A00). Comparisons are strict where PES's are.
#include "offside.hpp"

#include <cmath>

namespace pes::offside {
namespace {

constexpr float kFullTurn = 360.0f, kHalfTurn = 180.0f;

constexpr float kFliesAway = 120.0f;  // degrees between the ball's heading and the way to the keeper
constexpr float kSightDistance_m = 3.0f, kSightAngle = 15.0f;

constexpr float kOverEveryHead_m = 3.0f, kBouncing_m = 0.5f;
constexpr float kNearRollingBall_m = 8.0f, kNearBouncingBall_m = 20.0f;
constexpr float kMateClearlyFarther_m = 2.0f;
constexpr float kSameWay = 30.0f;
constexpr float kInTheAir_m = 1.0f;

constexpr float kHighBall_m = 3.0f;
constexpr float kHighBallLead_frames = 25.0f, kHighBallSoon_frames = 60.0f;
constexpr float kLowBallLead_m = 4.0f, kAtTheBall_m = 5.0f;

}  // namespace

float SquaredDistance(Point a, Point b) {
  const float x = a.x - b.x, z = a.z - b.z;
  return z * z + x * x;
}

float Wrapped(float bearing) {
  if (bearing < 0) return bearing + kFullTurn;
  return bearing >= kFullTurn ? bearing - kFullTurn : bearing;
}

float AngleBetween(float a, float b) {
  float angle = b - a;
  if (std::abs(angle) > kHalfTurn) angle -= angle < 0 ? -kFullTurn : kFullTurn;
  return std::abs(angle);
}

bool SaveIsOver(Point ball, Point keeper, float ball_heading, float ball_to_keeper) {
  return AngleBetween(ball_heading, ball_to_keeper) > kFliesAway && SquaredDistance(ball, keeper) > kKeepersReach_m * kKeepersReach_m;
}

bool StandsInHisSight(Point man, Point keeper, float keeper_to_man, float keeper_to_ball) {
  return SquaredDistance(keeper, man) < kSightDistance_m * kSightDistance_m && AngleBetween(keeper_to_man, keeper_to_ball) < kSightAngle;
}

bool FarFromTheBall(float distance_m, float ball_height_m) {
  if (ball_height_m > kOverEveryHead_m) return true;
  return distance_m >= (ball_height_m > kBouncing_m ? kNearBouncingBall_m : kNearRollingBall_m);
}

bool LeavesItToAMate(float mate_distance_m, float his_distance_m) { return mate_distance_m - his_distance_m <= kMateClearlyFarther_m; }

bool RunsWhereHeIsSent(float heading, float bearing_of_his_target) { return AngleBetween(bearing_of_his_target, Wrapped(heading)) < kSameWay; }

bool IsInTheAir(float ball_height_m) { return ball_height_m > kInTheAir_m; }

bool IsHighBall(float crest_m) { return crest_m >= kHighBall_m; }

bool WinsHighBall(float his_frames, float rival_frames, bool his_side_sent_him) {
  return rival_frames - his_frames > kHighBallLead_frames && (his_side_sent_him || his_frames < kHighBallSoon_frames);
}

bool WinsLowBall(float his_distance_m, float rival_distance_m) {
  return rival_distance_m > his_distance_m + kLowBallLead_m || his_distance_m < kAtTheBall_m;
}

}  // namespace pes::offside
