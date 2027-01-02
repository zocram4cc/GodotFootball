// The place of one of two men who hold to a third (INF), pulled in when it lies too square to him. Rules only; pes_adapter.cpp measures. All
// places are seen the way their side attacks.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::two_places {

struct Point {
  float x, y, z;
};

inline float Sign(float v) { return 0 > v ? -1.f : 1.f; }

template <typename Men>
void Place(Men& m, int which, const Numbers& n) {
  if (m.HisNumber() >= 11) return;
  const float way = m.Way();
  const Point formation = m.HisFormationPlace();
  Point out = m.Out();
  const float z = formation.z * way;
  if (Sign(out.z) != Sign(z) || std::fabs(z) > std::fabs(out.z)) return;  // only outwards of his place in the formation, on its side
  const Point third = m.Third();
  const Point at{third.x * way, third.y * way, third.z * way};
  if (Sign(at.z - out.z) != Sign(z - out.z)) return;
  float apart = m.Apart();
  if (m.IsFarther()) apart += n.more_m;
  m.SetOutZ(z);
  out.z = z;

  const float lo = m.BoxLine() - n.before_box_m, hi = m.BoxLine() + n.past_box_m, up = std::fabs(at.x);
  const float deep = lo >= up ? 0.f : up >= hi ? 1.f : (up - lo) / (hi - lo);
  m.LooksUpTheRecord();
  float about = n.down_deg;
  if (0 > at.x && deep > 0) {
    about = deep * m.TurnPercent() * (m.BearingToTheGoal(at) - n.down_deg) / n.percent + n.down_deg;
    if (0 > about) about += 360.f;
    else if (about >= 360.f) about -= 360.f;
  }
  const float bearing = m.BearingFromTo(at);
  float angle = m.Angle();
  if (angle > m.DegreesBetween(n.down_deg, bearing)) {
    m.SetOut(at);
    if (which == 0) angle = -angle;
    m.MoveOut(angle + about, apart);
  }
  const float least = m.LeastX();
  if (least > m.OutX()) m.SetOutX(least);
}

}  // namespace pes::two_places
