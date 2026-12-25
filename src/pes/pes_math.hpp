// PES's own arithmetic of angles: a table for the sine, short series for the arctangent, both to its last bit. Angles in degrees, bearings from 0
// (along +z) by 90 (along +x) to 360.
#pragma once
#include <cmath>

#include "angles.hpp"
#include "ball_flight/pes_memory.hpp"
#include "pes_call.hpp"

namespace pes {

inline constexpr float kQuarterTurn = 90, kHalfTurn = 180, kFullTurn = 360;
inline constexpr float kDegreesPerRadian = 57.2957764f;  // 0x14259BE40

// 0x140A92C80
inline float Sine(float degrees) {
  constexpr uint64_t kTable = 0x142655950;  // of a quarter turn
  constexpr int kSteps = 512;
  float angle = !(degrees > 0) ? degrees + kFullTurn : degrees >= kFullTurn ? degrees - kFullTurn : degrees;
  float sign = 1;
  if (angle >= kHalfTurn) angle -= kHalfTurn, sign = -1;
  if (angle >= kQuarterTurn) angle = kHalfTurn - angle;
  const float place = angle / kQuarterTurn * kSteps;
  const int step = int(place);
  if (unsigned(step) >= unsigned(kSteps)) return sign;
  const float rest = place - float(step);
  const auto& table = At<const float[kSteps + 1]>(kTable);
  return ((1 - rest) * table[step] + rest * table[step + 1]) * sign;
}
inline float Cosine(float degrees) { return Sine(degrees + kQuarterTurn); }

// 0x140A92DC0, radians
inline float ArcTangent(float x) {
  constexpr float kThird = 0.333333343f, kNearZero = 0.4375f, kNearOne = 1.1875f, kNearThreeHalves = 2.4375f;
  constexpr float kOfOne = 0.785398185f, kOfThreeHalves = 0.982793748f, kOfInfinity = 1.57079637f;
  const float size = std::abs(x);
  if (size < kNearZero) return x - x * x * kThird * x;
  float rest, around;
  if (size < kNearOne) rest = (size - 1) / (size + 1), around = kOfOne;
  else if (size < kNearThreeHalves) rest = (size - 1.5f) / (size * 1.5f + 1), around = kOfThreeHalves;
  else rest = -1 / size, around = kOfInfinity;
  const float answer = around - (rest * rest * kThird * rest - rest);
  return std::signbit(x) ? -answer : answer;
}
// 0x140A92D40, radians: the angle whose tangent is `opposite` over `adjacent`
inline float ArcTangent(float opposite, float adjacent) {
  constexpr float kPi = 3.14159274f, kHalfPi = 1.57079637f;
  if (adjacent == 0) return opposite <= 0 ? -kHalfPi : kHalfPi;
  const float angle = ArcTangent(opposite / adjacent);
  if (!(adjacent < 0)) return angle;
  return opposite < 0 ? angle - kPi : angle + kPi;
}

// 0x14046F260: the bearing of a way of x and z; 0 for no way at all
inline float BearingOf(float x, float z) {
  constexpr float kTurn_rad = 6.28318548f;
  if (z == 0 && x == 0) return 0;
  float angle = ArcTangent(x, z);
  if (angle < 0) angle = angle + kTurn_rad;
  angle = angle * kDegreesPerRadian;
  if (angle < 0) return angle + kFullTurn;
  return angle >= kFullTurn ? angle - kFullTurn : angle;
}
inline float BearingOf(const ball_flight::Vec3& way) { return BearingOf(way.x, way.z); }
inline float Bearing(const ball_flight::Vec3& from, const ball_flight::Vec3& to) { return BearingOf(to.x - from.x, to.z - from.z); }

// Always summed in this order.
inline float Length(const ball_flight::Vec3& v) { return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }
inline float LengthOnTheGround(const ball_flight::Vec3& v) { return std::sqrt(v.x * v.x + v.z * v.z); }

// 0x1405B02F0: of length 1; no way at all stays none.
inline ball_flight::Vec3 Direction(const ball_flight::Vec3& way) {
  const float length = Length(way);
  return length == 0 ? way : ball_flight::Vec3{way.x / length, way.y / length, way.z / length};
}
// So far on the ground in that direction.
inline ball_flight::Vec3 Along(float bearing, float length) { return {Sine(bearing) * length, 0, Cosine(bearing) * length}; }
// 0x1404BCAD0: turned about the upright, to greater bearings for a positive angle.
inline ball_flight::Vec3 Turned(const ball_flight::Vec3& way, float degrees) {
  const float by = Wrapped(degrees), cosine = Cosine(by), sine = Sine(by);
  return {sine * way.z + cosine * way.x, way.y, cosine * way.z - sine * way.x};
}

}  // namespace pes
