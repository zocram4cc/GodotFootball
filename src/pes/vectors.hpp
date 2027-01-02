// Arrows in space as PES reckons with them, each sum in PES's order. Turns are in degrees; a turn about the upright axis goes with the bearings.
#pragma once
#include <cmath>

#include "ball_flight/pes_memory.hpp"
#include "pes_math.hpp"
#include "windows_math.hpp"

namespace pes {

using ball_flight::Quaternion;
using ball_flight::Vec3;

inline constexpr float kFullTurn_rad = 6.28318548f;  // 0x1425795E4

inline Vec3 operator+(const Vec3& a, const Vec3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(const Vec3& a, const Vec3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator*(const Vec3& v, float times) { return {v.x * times, v.y * times, v.z * times}; }
inline Vec3 operator/(const Vec3& v, float by) { return {v.x / by, v.y / by, v.z / by}; }
inline float Dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 Cross(const Vec3& a, const Vec3& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }

// 0x140A8F8F0: of length 1; a vector of no length stays so
inline Vec3 Unit(const Vec3& v) {
  const float length = Length(v);
  return length != 0 ? v / length : v;
}

// 0x140591A10
inline Vec3 TurnedAboutUpright(const Vec3& v, float degrees) {
  const float cosine = Cosine(degrees), sine = Sine(degrees);
  return {sine * v.z + cosine * v.x, v.y, cosine * v.z - sine * v.x};
}
// 0x140A8FB00: up (y) goes to ahead (z)
inline Vec3 TurnedAboutX(const Vec3& v, float degrees) {
  const float cosine = Cosine(degrees), sine = Sine(degrees);
  return {v.x, cosine * v.y - sine * v.z, cosine * v.z + sine * v.y};
}
// 0x140A8FBB0
inline Vec3 TurnedAboutZ(const Vec3& v, float degrees) {
  const float cosine = Cosine(degrees), sine = Sine(degrees);
  return {cosine * v.x - sine * v.y, sine * v.x + sine * v.y, v.z};  // PES has the sine twice, surely by mistake
}

// The way of this bearing and height, of this length.
inline Vec3 WayOf(float bearing, float elevation, float length) {
  const float level = Cosine(elevation) * length;
  return {Sine(bearing) * level, Sine(elevation) * length, Cosine(bearing) * level};
}

// 0x14086D210
inline Quaternion Product(const Quaternion& a, const Quaternion& b) {
  return {a.y * b.z - a.z * b.y + b.x * a.w + a.x * b.w, b.x * a.z - a.x * b.z + a.w * b.y + b.w * a.y, a.x * b.y - b.x * a.y + a.w * b.z + b.w * a.z,
          b.w * a.w - a.x * b.x - b.y * a.y - a.z * b.z};
}
inline Quaternion Reversed(const Quaternion& q) { return {-q.x, -q.y, -q.z, q.w}; }
// 0x140A93070
inline Vec3 Turned(const Quaternion& turn, const Vec3& v) {
  const Quaternion t = Product(Product(turn, {v.x, v.y, v.z, 0}), Reversed(turn));
  return {t.x, t.y, t.z};
}

// 0x140A933C0: the shortest turn that takes the one direction to the other
inline Quaternion TurnBetween(const Vec3& from, const Vec3& to) {
  constexpr float kOpposite = 9.99999975e-06f, kAlmostAlong = 0.899999976f, kQuarterTurn_rad = 1.57079637f;
  const Vec3 a = Unit(from), b = Unit(to);
  const float cosine_and_one = Dot(b, a) + 1, squared = cosine_and_one + cosine_and_one;
  if (squared >= kOpposite) {
    const float root = std::sqrt(squared);
    const Vec3 axis = Cross(a, b) / root;
    return {axis.x, axis.y, axis.z, root * 0.5f};
  }
  // Half a turn, about any axis across.
  const Vec3 tries[] = {TurnedAboutX(a, kQuarterTurn), TurnedAboutUpright(a, kQuarterTurn), TurnedAboutZ(a, kQuarterTurn)};
  Vec3 across = tries[0];
  for (int nth = 1; nth < 3 && Dot(across, across) * kAlmostAlong <= std::abs(Dot(across, a)); ++nth) across = tries[nth];
  const Vec3 axis = Unit(across - a * Dot(across, a)) * windows::sinf(kQuarterTurn_rad);
  return {axis.x, axis.y, axis.z, windows::cosf(kQuarterTurn_rad)};
}

}  // namespace pes
