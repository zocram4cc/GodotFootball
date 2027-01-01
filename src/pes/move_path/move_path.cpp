// 0x14063D3C0: where a move of the man with the ball takes it.
#include <cmath>

#include "move_path.hpp"

namespace pes::move_path {
namespace {

constexpr float kTurn_deg = 360, kKmhPerMs = 3.5999999046325684f;
constexpr int kEventOfKind6 = 6;  // INF: the ball is at his feet: his own facing is the course

float WithinATurn(float deg) {
  if (0.0f > deg) return deg + kTurn_deg;
  return deg >= kTurn_deg ? deg - kTurn_deg : deg;
}

// Which table of moves the caller's number takes (0x14063D884).
int TableOf(uint32_t move) {
  constexpr int kTables[] = {0, 0, 2, 3, 2, 4, 5};
  return move < 7 ? kTables[move] : 2;
}

}  // namespace

Path MovePath(Match& match, uint32_t move, float wanted) {
  Vec3 from;
  float course, speed_kmh = 0;
  int what = 0;
  if (match.BallIsOnItsWay()) {
    from = match.Ball();
    what = match.TouchWhat();
    const Vec3 v = match.TouchVelocity();
    speed_kmh = std::sqrt(v.z * v.z + v.x * v.x) * kKmhPerMs;
    course = WithinATurn(match.AngleOf(match.TouchVelocity()));
    from = match.TouchEnd();
    if (match.TouchKind() == kEventOfKind6 && what == kEventOfKind6) {
      what = match.TouchWhat();
      course = WithinATurn(match.HisFacing());
    }
  } else {
    from = match.Ball();
    course = WithinATurn(match.AngleOf(match.TouchVelocity()));
  }

  float turn = WithinATurn(wanted) - course;
  if (!(std::fabs(turn) <= 180.0f)) turn -= (0.0f > turn ? -1.0f : 1.0f) * kTurn_deg;
  const Row row = match.RowFor(what, TableOf(move), turn);
  const float scale = row.speed_kmh > 0.0f ? speed_kmh / row.speed_kmh : 1.0f;

  const float gone = match.FromBall(from);
  const Vec3 leg = match.Along(course, row.least_length > gone ? row.least_length : gone);
  Path path;
  path.first.x = from.x + leg.x * scale;
  path.first.y = from.y + leg.y * scale;
  path.first.z = from.z + leg.z * scale;
  const Vec3 next = match.Along(match.Between(course, wanted, row.turn), row.second_length);
  path.second.x = next.x + path.first.x;
  path.second.y = next.y + path.first.y;
  path.second.z = next.z + path.first.z;
  return path;
}

}  // namespace pes::move_path
