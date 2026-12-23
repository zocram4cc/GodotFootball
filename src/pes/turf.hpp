#pragma once

#include <cmath>
#include <optional>

#include "pes/types.hpp"

namespace pes {

// PES's 3D grass (SceneTurf3dNodeImpl, update 0x141A34E80; docs/ports/pes-port-MatchGrass.md): a disc of fin tiles
// around the ground point at the middle of the screen's bottom edge.
constexpr float TURF_LENGTH_M = 139.82f, TURF_WIDTH_M = 78.91f;  // 0x141A34D78, 0x141A34D85: the turf textures' span
constexpr float TURF_TILE_M = 0.5f;                              // 0x142565600
constexpr int TURF_TILES = 51;                                   // 0x141A37759: tiles on a side
constexpr float TURF_RADIUS_SQ_M2 = 156.25f;                     // 0x142633FFC: 12.5 m
constexpr float TURF_MAX_HALF_SCREEN_M = 5.0f;                   // 0x14259222C: no grass when half the screen is taller
constexpr float TURF_BALL_STEP_M = 0.25f;                        // 0x142592228: longest ball step the grass follows

// Where the bottom edge of the screen meets the ground (0x141A343F0), or nothing when PES draws no grass
// (0x141A36B80-0x141A36BDC). `forward` and `up` are the camera's unit axes, `tanHalfFov` is of the vertical angle.
inline std::optional<Vec3> TurfFocus(const Vec3& eye, const Vec3& forward, const Vec3& up, float tanHalfFov) {
  const Vec3 ray{forward.x - up.x * tanHalfFov, forward.y - up.y * tanHalfFov, forward.z - up.z * tanHalfFov};
  if (ray.y >= 0.0f) return std::nullopt;
  const float depth = -eye.y / ray.y;
  if (depth < 0.0f || depth * tanHalfFov > TURF_MAX_HALF_SCREEN_M) return std::nullopt;
  const Vec3 at{eye.x + ray.x * depth, 0.0f, eye.z + ray.z * depth};
  if (std::fabs(at.x) > TURF_LENGTH_M || std::fabs(at.z) > TURF_WIDTH_M) return std::nullopt;
  return at;
}

}  // namespace pes
