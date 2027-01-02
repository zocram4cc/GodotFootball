// Which parts of the pitch a place lies in, as one word of bits.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::lanes {

struct Pitch {             // the lines of PES's pitch, m from the centre spot; x along, z across
  float half_length;       // +0x00
  float half_width;        // +0x04
  uint8_t unknown8[8];     // OPEN
  float goal_area_x;       // +0x10
  float goal_area_half;    // +0x14
  float area_x;            // +0x18 the penalty area's front line
  float area_half;         // +0x1C
  uint8_t unknown20[0x24];  // OPEN
  float centre_radius;     // +0x44
};

enum Part : uint32_t {
  kOnPitch = 1u << 0,
  kOffPitch = 1u << 1,
  kPastTouchLine = 1u << 2,
  kPastGoalLine = 1u << 3,
  kNegativeHalf = 1u << 4,   // x not above 0
  kPositiveHalf = 1u << 5,
  kPositiveFlank = 1u << 6,  // z not below 0
  kNegativeFlank = 1u << 7,
  kWide = 1u << 8,           // as far across as the penalty area's side, or further
  kGoalArea = 1u << 9,
  kAreaOtherEnd = 1u << 10,  // penalty area, x against the sign given
  kAreaThisEnd = 1u << 11,   // penalty area, x with the sign given
  kWideDeep = 1u << 12,      // wide, near or past the area's front line
  kWideShort = 1u << 13,     // wide, short of that
  kCentre = 1u << 14,        // within the centre circle's square
};

inline uint32_t PartsAt(const Pitch& pitch, float x, float z, const int8_t& end_sign, const Numbers& n = kNumbers) {
  const float ax = std::fabs(x), az = std::fabs(z);
  uint32_t parts;
  if (pitch.half_length < ax || std::isunordered(pitch.half_length, ax)) {
    parts = kOffPitch | (ax > pitch.half_length ? kPastGoalLine : kPastTouchLine);
  } else if (pitch.half_width < az || std::isunordered(pitch.half_width, az)) {
    parts = kOffPitch | kPastTouchLine;
  } else {
    parts = kOnPitch;
  }
  parts ^= 0.0f >= x ? kNegativeHalf : kPositiveHalf;
  parts ^= !(z >= 0.0f) ? kNegativeFlank : kPositiveFlank;
  if (az >= pitch.area_half) {
    parts ^= kWide;
    if (ax > n.flank_from_m && pitch.area_x - n.channel_depth_m > ax) parts ^= kWideShort;
    if (ax > pitch.area_x - n.channel_depth_m && pitch.half_length > ax) parts ^= kWideDeep;
  }
  if (ax > pitch.area_x && pitch.area_half > az) {
    const float sign = float(end_sign);
    parts ^= sign * x > sign * 0.0f ? kAreaThisEnd : kAreaOtherEnd;
    if (ax > pitch.goal_area_x && pitch.goal_area_half > az) parts ^= kGoalArea;
  }
  if (pitch.centre_radius > ax && pitch.centre_radius > az) parts ^= kCentre;
  return parts;
}

}  // namespace pes::lanes
