// Angles, distances and steps as PES reckons them. The pitch lies in x (along) and z (across); a bearing is in degrees from the z axis towards x, so a
// man looking along +x looks at 90. No address of PES's here.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::bearings {

// Its own arc tangent, good to about a third of a degree: a third-order sum round 0, 1 or 1.5, and the one of the reciprocal beyond.
float ArcTangentOf(float tangent);
// The angle of the way (along, across), in radians from -pi to pi.
float AngleOf(float along, float across);

// In degrees from 0 up; 0 when the two are the same point. `SumOfBearing` is not brought below 360 again, which a few of PES's callers do themselves.
float SumOfBearing(float from_along, float from_across, float to_along, float to_across);
float Bearing(float from_along, float from_across, float to_along, float to_across);

// The turn from one bearing to the other, -180 to 180. Both are first brought into 0 to 360.
float TurnBetween(float from, float to);
// How far apart two bearings are, 0 to 180. Only the one named `other` is brought into 0 to 360 first.
float Apart(float other, float bearing);
// The same the other way round, as PES has it twice: which of two NaNs comes out differs.
float ApartFrom(float bearing, float other);

// The step of `length` on `bearing` along x; the part across is that of bearing + 90. By PES's sines, to six decimals.
float StepAlong(float bearing, float length);

}  // namespace pes::bearings
