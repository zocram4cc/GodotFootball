#pragma once

#include <array>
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
// pes3ddf_turf3d_2020 VS: a blade sinks TURF_BLADE_M x (distance from the focus / TURF_SINK_M)^2 into the ground, and
// below the ground it is not drawn (godot/shaders/pes_turf3d.gdshader).
constexpr float TURF_BLADE_M = 0.06f, TURF_SINK_M = 12.0f;
constexpr float TURF_TILE_REACH_M = 0.45f;  // the fin tile's corner (0.319, 0.288) from its centre
// The tiles far from the focus are drawn without the blades that are wholly under the ground there: band k holds the
// tiles whose centre is at least TURF_BAND_FROM_M[k] away. PES shades them all; the picture is the same.
constexpr std::array<float, 8> TURF_BAND_FROM_M = {0.0f, 6.0f, 8.0f, 9.0f, 10.0f, 11.0f, 11.6f, 12.2f};

// The band of a tile whose centre is this far from the focus.
inline int TurfBand(float distanceM) {
  int band = 0;
  while (band + 1 < int(TURF_BAND_FROM_M.size()) && distanceM >= TURF_BAND_FROM_M[band + 1]) ++band;
  return band;
}

// Every blade of a tile in this band that is no higher than this is under the ground, so it need not be drawn.
inline float TurfSunk(int band) {
  const float nearest = std::fmax(TURF_BAND_FROM_M[band] - TURF_TILE_REACH_M, 0.0f) / TURF_SINK_M;
  return TURF_BLADE_M * nearest * nearest;
}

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
