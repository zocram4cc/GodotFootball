// The next points of a way that turns toward a wanted heading (PES's rules; what some of its numbers stand for is INF). No address of PES's here.
// Headings in degrees.
#pragma once
#include <cmath>

namespace pes::turning_path {

struct Numbers {
  float line_m = 20;                   // half the length of the line through him that the aim point is measured to
  float near_least_m = 3, near_full_m = 6, near_per_m = 1.5f, near_base_m = 2;  // how near that line the aim point must be, by his distance
  float extra_turn_deg = 45;           // added for the side's flagged case
  float long_line_m = 100;             // half the length of the line the first point is put on
  float heading_reached = 1.1920928955078125e-07f;
  float stops_within_squared = 1;      // a standing aim this near him ends the way where he is
};
inline constexpr Numbers kPes;

inline float SignOf(float value) { return 0 > value ? -1.0f : 1.0f; }

// From one heading to another, -180 to 180.
inline float Wrapped(float degrees) {
  if (std::fabs(degrees) > 180.0f) degrees -= SignOf(degrees) * 360.0f;
  return degrees;
}

inline float Ramp(float value, float full_below, float none_above) {
  if (!(full_below < value)) return 1;
  return value < none_above ? (value - none_above) / (full_below - none_above) : 0;
}

// How far from the line an aim point may be to turn the other way round, squared.
inline float NearSquared(float his_distance, const Numbers& n = kPes) {
  float share = 0;
  if (!(n.near_least_m >= his_distance))
    share = his_distance >= n.near_full_m ? 1.0f : (his_distance - n.near_least_m) / n.near_least_m;
  const float near = share * n.near_per_m + n.near_base_m;
  return near * near;
}

// `way` answers about the man, his aim and the way being laid.
template <class Way>
void Lay(Way& way, const Numbers& n = kPes) {
  way.Begin();
  const float turn = SignOf(Wrapped(way.WantedHeading() - way.Heading()));
  way.SetTurn(turn);
  if (way.MayKeepLastTurn() && way.LastTurn() != turn && way.AimIsOnTheTurningSide(turn)) way.SetTurn(way.LastTurn());

  const float step = way.TurnStep();  // signed degrees a point may turn
  way.LookAtTheSide();
  if (way.HasAMarkedMan() && !way.IsLastPoint()) {
    float sense = -1;
    const float quickest = SignOf(way.QuickestTurn());
    way.SetTurn(quickest);
    if (quickest != way.LastTurn() && way.AimIsNearHisLine(n) && way.StateIsOne()) {
      sense = 1;
      way.SetTurn(way.LastTurn());
    }
    float by = step;
    if (way.IsTheSidesFlaggedCase()) {
      const float ramp = Ramp(way.DistanceToAim(), way.FullWithin(), way.NoneBeyond());
      by += SignOf(step) * ramp * n.extra_turn_deg;
    }
    way.TurnFromHisLine(sense * by);
  } else {
    way.SetTurn(SignOf(Wrapped(way.WantedHeading() - way.Heading())));
    way.TurnTowardTheWanted(step);
  }

  way.ClearPoints();
  way.PutFirstPoint(n.long_line_m);
  if (!way.FirstPointEndsIt()) {
    way.AdjustFirstPoint();
    way.CountPoint();
    if (!(n.heading_reached > std::fabs(way.WantedHeading() - way.NextHeading()))) way.TurnOn();
  }
  if (way.IsLastPoint()) way.PutEndPoint();
  way.CloseWith(n);
}

}  // namespace pes::turning_path
