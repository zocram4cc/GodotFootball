#include "cross.hpp"

#include <cmath>

namespace pes::runs_cross {
namespace {

float Flat(const Vec3& a, const Vec3& b) {
  const float dx = a.x - b.x, dz = a.z - b.z;
  return std::sqrt(dz * dz + dx * dx);
}

struct Leg {
  Vec3 from, to;
  float length, speed;
};

// The stretch from point `i` of his path, and the leg it belongs to. False: PES gives the asking up.
bool LegAt(Match& m, Who who, int i, int& leg, Leg& out) {
  if (leg < m.Legs(who) - 1 && m.EndOfLeg(who, leg) == i) ++leg;
  out.from = m.Point(who, i);
  out.to = m.Point(who, i + 1);
  const int first = m.FirstWord(who, leg), second = m.SecondWord(who, leg);
  if (first == kNoMotion || second == 0) return false;
  out.length = Flat(out.from, out.to);
  out.speed = m.SpeedATick(first, second);
  return true;
}

}  // namespace

Found DoTheyMeet(Match& m, Vec3& at, const Numbers& n) {
  Found found;
  m.Copy(kOne);
  const int points = m.Points(kOne);
  if (points <= 1) return {};
  float before = 0.0f;  // ticks of the first man up to this stretch
  int leg = 0;
  for (int i = 0; i < points - 1; ++i) {
    Leg mine{};
    if (!LegAt(m, kOne, i, leg, mine)) return found;
    m.Copy(kOther);
    const int others = m.Points(kOther);
    float before_other = 0.0f;
    int other_leg = 0;
    for (int j = 0; j < others - 1; ++j) {
      Leg his{};
      if (!LegAt(m, kOther, j, other_leg, his)) return found;
      if (m.Crossing(mine.from, mine.to, his.from, his.to, at)) {
        const float one = Flat(mine.from, at) / mine.speed + before, other = Flat(his.from, at) / his.speed + before_other;
        found.crossed = true;
        const float window = float(uint32_t(int64_t(m.Fps() * n.together + 0.5f)));
        if (window > std::fabs(one - other)) {
          found.together = true;
          found.ticks_one = one, found.ticks_other = other;
          break;
        }
      }
      before_other += his.length / his.speed;
    }
    before += mine.length / mine.speed;
    if (found.together) return found;
  }
  found.together = false;
  return found;
}

}  // namespace pes::runs_cross
