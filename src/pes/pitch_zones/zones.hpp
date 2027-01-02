// The fifteen rectangles a side sees the pitch as (PES 0x140698340): where each is and how large. x runs along the pitch, z across, metres;
// `forward` is +1 or -1, the way the side attacks.
#pragma once
#include <cmath>
#include <cstdint>

namespace pes::pitch_zones {

struct Zone {
  int32_t shape;  // 0 in all of these: a rectangle (OPEN: other shapes)
  float x, z, length, width;
  uint8_t rest[8];  // PES leaves these alone
};
static_assert(sizeof(Zone) == 0x1C);

enum Name {
  kPitch, kTheirHalf, kTheirBox, kDeepInTheirHalf,
  kAcrossOne, kAcrossMiddle, kAcrossOther,  // thirds side by side
  kAlongOne, kAlongMiddle, kAlongOther,     // thirds one behind the other
  kBlockOne, kBlockMiddle, kBlockOther,     // thirds of the stretch between two of the side's lines
  kChannelOne, kChannelOther,               // beside their box
  kZones
};

struct Measures {
  float half_length, half_width, depth_of_deep;  // +0x00, +0x04, +0x08 (OPEN: what the third is)
  float box_line, box_half_width;                // +0x18, +0x1C
};

inline constexpr float kDeepWidthPart = 1.2000000476837158f, kThirds = 3.0f, kChannelInset = 3.0f;

inline float Sign(bool positive) { return positive ? 1.0f : -1.0f; }

inline void Put(Zone& zone, float x, float z, float length, float width) {
  zone.shape = 0;
  zone.x = x;
  zone.z = z;
  zone.length = length;
  zone.width = width;
}

inline void Lay(Zone (&zones)[kZones], const Measures& m, float forward, float line_near, float line_far) {
  const float length = m.half_length, width = m.half_width;
  Put(zones[kPitch], 0.0f, 0.0f, length + length, width + width);
  Put(zones[kTheirHalf], length * 0.5f * forward, 0.0f, length, width + width);
  Put(zones[kTheirBox], ((length - m.box_line) * 0.5f + m.box_line) * forward, 0.0f, length - m.box_line,
      m.box_half_width + m.box_half_width);
  const float half = length * 0.5f;
  Put(zones[kDeepInTheirHalf], (length - half * 0.5f) * forward, 0.0f, half, (m.depth_of_deep + m.depth_of_deep) * kDeepWidthPart);

  const float third_across = (width + width) / kThirds;
  Put(zones[kAcrossMiddle], 0.0f, 0.0f, length + length, third_across);
  Put(zones[kAcrossOne], 0.0f, Sign(0.0f <= -forward) * third_across, length + length, third_across);
  Put(zones[kAcrossOther], 0.0f, Sign(0.0f <= forward) * third_across, length + length, third_across);

  const float third_along = (length + length) / kThirds;
  Put(zones[kAlongMiddle], 0.0f, 0.0f, third_along, width + width);
  Put(zones[kAlongOne], third_along * forward, 0.0f, third_along, width + width);
  Put(zones[kAlongOther], third_along * forward, 0.0f, third_along, width + width);  // PES lays this one on kAlongOne

  const float stretch = std::fabs(line_near - line_far);
  const float third = stretch / kThirds;
  const float middle = stretch * 0.5f * forward + line_far;
  const float step = forward * third;
  Put(zones[kBlockMiddle], middle, 0.0f, third, width + width);
  Put(zones[kBlockOne], step + middle, 0.0f, third, width + width);
  Put(zones[kBlockOther], middle - step, 0.0f, third, width + width);

  const float deep = length - (m.box_line - kChannelInset);
  const float wide = width - (m.box_half_width - kChannelInset);
  const float x = forward * (length - deep * 0.5f), z = width - wide * 0.5f;
  Put(zones[kChannelOne], x, Sign(0.0f <= -forward) * z, deep, wide);
  Put(zones[kChannelOther], x, Sign(!(0.0f > forward)) * z, deep, wide);
}

}  // namespace pes::pitch_zones
