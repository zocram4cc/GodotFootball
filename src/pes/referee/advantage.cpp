// The order of the sums is PES's: another one rounds differently.
#include "advantage.hpp"

#include <cmath>

namespace pes::referee {
namespace {

constexpr unsigned kDecidesInTheLast = 3;  // third of the hold
constexpr float kBallOnItsWay_m = 3.0f;

float Distance(Point a, Point b) {
  const float x = a.x - b.x, z = a.z - b.z;
  return std::sqrt(z * z + x * x);
}

}  // namespace

bool MayWaveOn(const PendingFoul& foul) {
  if (foul.hold / kDecidesInTheLast < foul.hold_left) return false;
  if (foul.kind == FoulKind::kSimulation || foul.kind == FoulKind::kOffside) return false;
  return !foul.on_a_diver;
}

LastBallEvent KindOfBallEvent(unsigned pes_number) {
  switch (pes_number) {
    case 1: case 2: case 3: case 4: case 6: return LastBallEvent::kPlayed;
    case 7: case 11: case 12: case 13: return LastBallEvent::kNeutral;
    default: return LastBallEvent::kOther;
  }
}

bool FouledSideIsNearer(const Chase& chase) {
  const float travelled = Distance(chase.ball_when_touched, chase.ball);
  if (kBallOnItsWay_m > travelled) return !(Distance(chase.fouled, chase.ball) > Distance(chase.fouling, chase.ball));
  return !(Distance(chase.fouled, chase.ball_expected) > Distance(chase.fouling, chase.ball_expected) + travelled);
}

}  // namespace pes::referee
