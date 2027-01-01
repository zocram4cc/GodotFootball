// The numbers of PES's sums with angles and ways. Its own values; not for tuning, they are what a degree and a kilometre are to it.
#pragma once

namespace pes::bearings {

inline constexpr float kFullTurn_rad = 6.2831854820251465f, kHalfTurn_rad = 3.1415927410125732f, kQuarterTurn_rad = 1.5707963705062866f;
inline constexpr float kDegreesPerRadian = 57.2957763671875f;
inline constexpr float kFullTurn_deg = 360, kHalfTurn_deg = 180, kQuarterTurn_deg = 90;
inline constexpr int kSinesInAQuarterTurn = 512;      // steps of PES's table of sines, 0 to 90 degrees
inline constexpr float kStandsBelow_mPerS = 0.6944444179534912f;  // 2.5 km/h: INF, a slower man counts as standing where his way is asked
inline constexpr float kSecondsPerMinute = 60, kMinutesPerHour = 60, kMetresPerKilometre = 1000;

// PES's arc tangent: in four stretches, each a third-order sum round its own middle.
struct ArcTangent {
  // The stretch round 0 needs no middle.
  float middle = 1.0f, large = 1.5f;   // the middles of the next two
  float at_middle = 0.7853981852531433f, at_large = 0.9827937483787537f;  // the arc tangents there
  float third = 0.3333333432674408f;
};

}  // namespace pes::bearings
