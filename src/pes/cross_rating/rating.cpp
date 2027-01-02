#include "rating.hpp"

#include <cmath>

namespace pes::cross_rating {
namespace {

float Sign(float value) { return 0.0f > value ? -1.0f : 1.0f; }  // no number is +1, as PES

bool IsInside(const Area& area, const Place& at) {
  const float half_x = area.long_x * 0.5f, half_z = area.wide_z * 0.5f;
  if (!(at.x > area.x - half_x && area.x + half_x > at.x)) return false;  // no number is outside, as PES
  if (at.z <= area.z - half_z) return false;
  return area.z + half_z > at.z;
}

int AfterOpponentsInside(Asks& ask, const Numbers& numbers) {
  int inside = 0;
  float nearest_middle = 100000.0f;
  for (int place = 0; place < 11; ++place) {
    int man = 0;
    if (!ask.Opponent(place, man)) break;
    if (ask.IsOut(man)) continue;
    const Place he = ask.Of(man);
    if (numbers.not_behind_m > std::fabs(ask.Passer().x - he.x)) continue;
    const Area area = ask.Target();
    if (!IsInside(area, he)) continue;
    ++inside;
    const float across = std::fabs(he.z - area.z);
    nearest_middle = across < nearest_middle ? across : nearest_middle;
  }
  int mark = numbers.full;
  if (inside > 2) mark = numbers.opponents_many;
  else if (inside != 0) mark = numbers.opponents_one;
  if (inside != 0 && numbers.on_the_line_m > nearest_middle) mark -= numbers.on_the_line;
  return mark;
}

int ForTheMates(Asks& ask, const Place& expected, int mark, const Numbers& numbers) {
  int near = 0, running = 0;
  for (int place = 0; place < 11; ++place) {
    int man = 0;
    if (!ask.Mate(place, man)) break;
    if (ask.IsThePasser(man) || ask.IsTheReceiver(man)) continue;
    const Place he = ask.Of(man);
    if (!ask.Past(ask.Passer().x, he.x, numbers.mates_line_slack_m)) break;
    const Area area = ask.Target();
    if (Sign(area.z - expected.z) != Sign(he.z - expected.z)) continue;
    if (numbers.mate_near_across_m > std::fabs(area.z - he.z)) ++near;
    if (ask.IsRunning(man)) ++running;
  }
  if (near > 2) mark -= numbers.crowd;
  if (running != 0) mark -= numbers.mate_running;
  return mark;
}

bool IsTheAreaCovered(Asks& ask, const Place& expected, const Numbers& numbers) {
  ask.IsTheirKeeper(-1);  // PES asks who keeps their goal before it looks at anyone
  for (int place = 0; place < 11; ++place) {
    int man = 0;
    if (!ask.Opponent(place, man)) break;
    if (ask.IsTheirKeeper(man) || ask.IsOut(man) || ask.IsTheirNamedMan(man)) continue;
    const Place he = ask.Of(man);
    if (ask.Forward() * ask.Passer().x > he.x * ask.Forward()) break;
    if (!ask.Past(expected.x, he.x, numbers.cover_slack_m)) continue;
    const Area area = ask.Target();
    if (Sign(he.z - expected.z) != Sign(area.z - expected.z)) continue;
    if (ask.MarksSomebodyElse(man, numbers.order_that_marks)) continue;
    if (IsInside(area, he)) return true;
  }
  return false;
}

int ForTheDefenderAcross(Asks& ask, const Numbers& numbers) {
  float nearest = 10000.0f;
  for (int place = 0; place < 11; ++place) {
    int man = 0;
    if (!ask.OpponentFromGoal(place, man)) break;
    if (ask.IsTheirKeeper(man) || ask.IsOut(man) || ask.IsTheirNamedMan(man)) continue;
    const Place he = ask.Of(man);
    if (!ask.Past(ask.Passer().x, he.x, numbers.defender_passer_slack_m)) break;
    if (!ask.Past(ask.TheirLine(), he.x, numbers.defender_line_slack_m)) break;
    const float across = std::fabs(he.z - ask.Target().z);
    nearest = across < nearest ? across : nearest;
  }
  float share = 1.0f;
  if (0.0f < nearest) share = nearest < numbers.defender_far_across_m ? (nearest - numbers.defender_far_across_m) / -numbers.defender_far_across_m : 0.0f;
  return int(share * numbers.defender);
}

}  // namespace

int RateTheArea(Asks& ask, const Numbers& numbers) {
  const Place expected = ask.Expected(numbers.ahead_s);
  int mark = AfterOpponentsInside(ask, numbers);
  mark = ForTheMates(ask, expected, mark, numbers);
  if (IsTheAreaCovered(ask, expected, numbers)) mark -= numbers.covered;
  if (ask.LaneToTheAreaIsTaken(numbers.lane_m)) mark -= numbers.lane_to_the_area;
  if (ask.LaneAcrossIsTaken(numbers.lane_m)) mark -= numbers.lane_across;
  mark -= ForTheDefenderAcross(ask, numbers);
  if (mark > 100) return 100;
  return mark < 0 ? 0 : mark;
}

}  // namespace pes::cross_rating
