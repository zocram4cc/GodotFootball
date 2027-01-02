#include "crossing.hpp"

#include <cmath>

namespace pes::second_line_search {
namespace {

float Square(float z, float x) { return z * z + x * x; }

// 0 to 360.
float Wrapped(float bearing) {
  if (0.0f <= bearing) return bearing >= 360.0f ? bearing - 360.0f : bearing;
  return bearing + 360.0f;
}

// How far off the heading, -180 to 180.
float OffTheHeading(float bearing, float heading) {
  float off = Wrapped(bearing) - heading;
  if (std::fabs(off) > 180.0f) off -= (0.0f <= off ? 1.0f : -1.0f) * 360.0f;
  return off;
}

// The run that is a man's own already counts as shorter.
bool IAmFarther(Crossing& ask, float mine, float his, const CrossingNumbers& numbers) {
  const bool i_run = ask.IsRunning(false), he_runs = ask.IsRunning(true);
  if (i_run) mine += -numbers.own_run_m;
  if (he_runs) his += -numbers.own_run_m;
  return mine > his;  // no number is not farther, as in PES
}

bool CrossAsTheyAre(Crossing& ask, const Point3& at, float line_slack, const CrossingNumbers& numbers) {
  if (ask.PastTheirLine(at.x, line_slack)) return false;
  const Point3 me = ask.Mine();
  const float my_m2 = Square(me.z - at.z, me.x - at.x);
  if (my_m2 > numbers.most_to_crossing_m2) return false;
  const float my_m = std::sqrt(my_m2);
  const Point3 mate = ask.Mates();
  const float his_m = std::sqrt(Square(mate.z - at.z, mate.x - at.x));
  const float pace = ask.Pace(numbers.pace);
  const float apart = std::fabs(my_m / pace - his_m / pace);
  if (apart > ask.FramesASecond() / numbers.frames_part) return false;
  return IAmFarther(ask, my_m, his_m, numbers);
}

bool CrossDrawnLong(Crossing& ask, const Point3& target, float my_bearing, float his_bearing, const CrossingNumbers& numbers) {
  Point3 mine_long = ask.Mine();
  float turn = Wrapped(my_bearing);
  ask.Move(mine_long, turn, numbers.long_ray_m);
  Point3 his_long = ask.Mine();  // from my place too, along his bearing
  turn = Wrapped(his_bearing);
  ask.Move(his_long, turn, numbers.long_ray_m);
  Point3 at{};
  if (!ask.Cross(at, ask.Mine(), mine_long, ask.Mates(), his_long)) return false;
  if (ask.PastTheirLine(at.x, numbers.line_slack_m)) return false;
  const Point3 me = ask.Mine();
  const float my_m = std::sqrt(Square(me.z - at.z, me.x - at.x));
  const float my_way = std::sqrt(Square(me.z - target.z, me.x - target.x));
  if (my_m > my_way + numbers.beyond_the_way_m) return false;
  const Point3 mate = ask.Mates(), his_target = ask.MatesTarget();
  const float his_m = std::sqrt(Square(mate.z - at.z, mate.x - at.x));
  const float his_way = std::sqrt(Square(mate.z - his_target.z, mate.x - his_target.x));
  if (his_m > his_way + numbers.beyond_the_way_m) return false;
  return IAmFarther(ask, my_m, his_m, numbers);
}

}  // namespace

bool AMatesWayComesFirst(Crossing& ask, const CrossingNumbers& numbers) {
  const float heading = ask.Heading_deg();
  const Point3 target = ask.MyTarget();
  if (ask.BehindTheBall(false, 0.0f) || ask.BehindTheBall(true, 0.0f)) return false;
  const float my_bearing = ask.Bearing_deg(ask.Mine(), target);
  const float his_bearing = ask.MateBearing_deg();
  const float my_side = 0.0f > OffTheHeading(my_bearing, heading) ? -1.0f : 1.0f;
  const float his_side = 0.0f > OffTheHeading(his_bearing, heading) ? -1.0f : 1.0f;
  if (my_side == his_side) return false;
  if (numbers.least_parting_deg > std::fabs(ask.Difference_deg(my_bearing, his_bearing))) return false;
  Point3 at{};
  if (ask.Cross(at, ask.Mine(), target, ask.Mates(), ask.MatesTarget())) return CrossAsTheyAre(ask, at, numbers.line_slack_m, numbers);
  return CrossDrawnLong(ask, target, my_bearing, his_bearing, numbers);
}

}  // namespace pes::second_line_search
