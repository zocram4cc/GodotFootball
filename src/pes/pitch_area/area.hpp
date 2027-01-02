// How far inside a named part of the pitch a point is: 1 inside, falling to 0 over `margin` metres outside (PES 0x140A72FB0). `along` is the
// coordinate towards the goal line, `across` the one towards the touchline.
#pragma once
#include <cmath>
#include <cstdint>

namespace pes::pitch_area {

// The measures of the pitch the parts are made of, at these places in PES's field record.
struct Field {
  float half_length, half_width;  // +0x00, +0x04
  float other[2];
  float goal_area_line, goal_area_half_width, box_line, box_half_width;  // +0x10 to +0x1C
};

// PES's own numbers for the parts (2 to 13); the names of 9 to 13 are read from their measures.
enum Part : uint8_t {
  kByTheTouchline = 2, kByTheGoalLine = 3, kPastTheMiddleBack = 4, kPastTheMiddle = 5, kOneSide = 6, kOtherSide = 7, kOutsideTheBoxWidth = 8,
  kGoalArea = 9, kBox = 10, kBoxToo = 11, kBeforeTheBox = 12, kBeforeTheBoxEdge = 13
};

inline constexpr float kBeforeTheBoxDepth = 8.0f, kEdgeUpTo = 12.0f;  // metres

// 1 from `to` on, 0 up to `to - margin`.
inline float Rising(float value, float to, float margin) {
  const float from = to - margin;
  if (from >= value) return 0.0f;
  if (value >= to) return 1.0f;
  return (value - from) / (to - from);
}

// 1 for a value of 0 or less, falling to 0 at `margin`.
inline float UnderNought(float value, float margin) {
  if (0.0f >= value) return 1.0f;
  if (value >= margin) return 0.0f;
  return (value - margin) / (0.0f - margin);
}

// 1 for a value of 0 or more, falling to 0 at `-margin`.
inline float OverNought(float value, float margin) {
  const float from = -margin;
  if (from >= value) return 0.0f;
  if (!(value >= 0.0f)) return (value - from) / (0.0f - from);  // PES: a value that is no number too
  return 1.0f;
}

inline float InBox(float a, float b, float a_from, float a_to, float b_from, float b_to, float margin) {
  if (a > a_from && a_to > a && b > b_from && b_to > b) return 1.0f;
  const float a_low = a_from - margin, a_high = a_to + margin, b_low = b_from - margin, b_high = b_to + margin;
  if (!(a > a_low) || !(a_high > a) || !(b > b_low) || !(b_high > b)) return 0.0f;
  if (!(b < b_from) && !(b_to < b)) {  // level with it: how far short or past along
    if (!(a_from <= a)) return (a - a_low) / (a_from - a_low);
    if (a_to >= a) return 1.0f;
    return (a - a_high) / (a_to - a_high);
  }
  if (!(b_to < b)) {  // short across
    if (!(b_to <= b)) {
      if (b >= b_from) return 1.0f;
      return (b - b_low) / (b_from - b_low);
    }
    if (b_to >= b) return 1.0f;
  }
  return (b - b_high) / (b_to - b_high);
}

inline float Inside(const Field& field, uint8_t part, float along, float across, float margin) {
  const float a = std::fabs(along), b = std::fabs(across);
  switch (part) {
    case kByTheTouchline: return Rising(b, field.half_width, margin);
    case kByTheGoalLine: return Rising(a, field.half_length, margin);
    case kPastTheMiddleBack: return UnderNought(along, margin);
    case kPastTheMiddle: return OverNought(along, margin);
    case kOneSide: return OverNought(across, margin);
    case kOtherSide: return UnderNought(across, margin);
    case kOutsideTheBoxWidth: return Rising(b, field.box_half_width, margin);
    case kGoalArea: return InBox(a, b, field.goal_area_line, field.half_length, 0.0f, field.goal_area_half_width, margin);
    case kBox:
    case kBoxToo: return InBox(a, b, field.box_line, field.half_length, 0.0f, field.box_half_width, margin);
    case kBeforeTheBox: return InBox(a, b, field.box_line - kBeforeTheBoxDepth, field.half_length, field.box_half_width, field.half_width, margin);
    case kBeforeTheBoxEdge: return InBox(a, b, kEdgeUpTo, field.box_line - kBeforeTheBoxDepth, field.box_half_width, field.half_width, margin);
    default: return 0.0f;
  }
}

}  // namespace pes::pitch_area
