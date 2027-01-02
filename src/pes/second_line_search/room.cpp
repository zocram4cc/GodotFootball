#include "room.hpp"

#include <cmath>

namespace pes::second_line_search {
namespace {

float Sign(float value) { return 0.0f > value ? -1.0f : 1.0f; }

// 0 up to `from`, 1 from `to` on, linear between; no number stays none, as in PES.
float Share(float value, float from, float to, float span) {
  if (from >= value) return 0.0f;
  if (value >= to) return 1.0f;
  return (value - from) / span;
}

float Square(float x, float z) { return z * z + x * x; }

struct Me {
  int man;
  bool running;      // the run is mine already
  bool forward;      // my way goes forward
  bool lane_differs; // my own target lies far across from the spot
  bool striker;      // the role 9 with order 38
  float bonus, way_m, reach_m2, bearing_deg, heading_deg;
};

// How near a mate's target may lie to the spot.
float ReachSquared(Room& room, const RoomNumbers& numbers) {
  float depth = 0.0f;
  if (room.SideAnswersKind0() || !room.TeamByteB6E0()) {
    const float along = room.Forward() * room.Spot().x, end = room.PitchEnd();
    float by_depth = 0.0f;
    if (0.0f >= along) by_depth = 1.0f;
    else if (!(along >= end)) by_depth = (along - end) / (0.0f - end);
    const float inner = room.PitchLine14() + numbers.wide_margin_m, outer = room.PitchLine1C() + numbers.wide_margin_m;
    const float wide = std::fabs(room.Spot().z);
    float by_width = 0.0f;
    if (!(inner >= wide)) by_width = !(wide >= outer) ? (wide - inner) / (outer - inner) : 1.0f;
    depth = by_width > by_depth ? by_width : by_depth;
  }
  const float reach = depth * numbers.reach_depth_m + numbers.reach_m;
  return reach * reach;
}

// The metres against a mate whose way to the spot crosses the ball's side.
float CrossingMetres(Room& room, float off_deg, const RoomNumbers& numbers) {
  return Share(off_deg, numbers.across_from_deg, numbers.across_to_deg, numbers.across_to_deg - numbers.across_from_deg) * numbers.across_full_m;
}

// A runner close to me whose way turns the same way as mine: the more our ways part, the more room his target takes.
void WidenForARunnerNearby(Room& room, const Me& me, int man, const Place& mate, const Place& target, float& reach_m2, const RoomNumbers& numbers) {
  const float side_of_him = Sign(room.Difference_deg(me.heading_deg, room.BearingOfMate_deg(man)));
  const float my_turn = room.Difference_deg(me.heading_deg, me.bearing_deg);
  const float turning = room.Turn(my_turn);
  if (turning != side_of_him) return;
  const Place his = room.OtherTarget(man);
  if (!room.PastTheLine(his.x, 1.0f)) return;
  const float his_way = room.WayBearing_deg(mate, his);
  const float his_turn = room.Difference_deg(me.heading_deg, his_way);
  // Turning unlike me, but on the same side of me across the pitch as the spot is: compared whatever the angles.
  bool compare = false;
  if (Sign(his_turn) != turning) compare = Sign(target.z - room.Mine().z) == Sign(room.Spot().z - room.Mine().z);
  if (!compare) compare = std::fabs(his_turn) > numbers.same_turn_deg || std::fabs(my_turn) > numbers.same_turn_deg;
  if (!compare) return;
  const float parting = std::fabs(room.Difference_deg(me.bearing_deg, his_way));
  const float reach = Share(parting, numbers.parting_from_deg, numbers.parting_to_deg, numbers.parting_span_deg) * numbers.parting_reach_m +
                      numbers.reach_m;
  const float squared = reach * reach;
  reach_m2 = squared > reach_m2 ? squared : reach_m2;
}

// True: this mate takes the spot.
bool Takes(Room& room, const Me& me, int number, int man, bool watch_the_passer, bool even_if_old, int passer, const RoomNumbers& numbers) {
  if (room.IsNamedAway(man)) return false;
  const int order = room.OrderOf(number);
  if (order == 1 && room.Order1Flag(number)) {
    const Place his = room.OtherTarget(man), spot = room.Spot();
    if (numbers.crowding_order1_m2 > Square(spot.x - his.x, spot.z - his.z)) return false;
  }
  bool running = room.IsRunning(man);
  if (order == 30 && uint8_t(room.PadState(man)) == 4) return false;
  if (!running && order != 39) {
    room.PadState(man);
    if (order != 38) return false;
    running = true;
  }
  if (!even_if_old) {
    if (room.MyOrder() == 38 && order == room.MyOrder()) return false;
    if (room.OrderIsYounger(number, numbers.order_age_s)) return false;
  }
  const Place mate = room.Of(man);
  if (room.PastTheLine(mate.x, numbers.line_slack_m)) return false;
  if (!even_if_old && std::fabs(room.Mine().z - mate.z) > numbers.mate_across_m) return false;
  if (me.running && !even_if_old && room.SpotFitsMateToo(man)) return true;

  const Place target = room.Target(man);
  const int agreed = room.ReachSideValue(man);
  float reach_m2 = me.reach_m2;
  if (room.HasTask(number) && room.IHaveNoTask() && room.TeamB824Is(agreed)) reach_m2 = numbers.busy_reach_m2;
  const float ball_z = room.BallZ();
  if (Sign(room.Spot().z - ball_z) != Sign(target.z - ball_z))
    reach_m2 = reach_m2 < numbers.other_half_reach_m2 ? reach_m2 : numbers.other_half_reach_m2;

  const int pad = room.PadState(man);
  const bool run_order = uint32_t(order - 29) <= 2;
  const bool runner = run_order ? pad == 1 : order != 38 || pad >= 9;
  if (runner && numbers.runner_near_m2 > room.Apart(man)) WidenForARunnerNearby(room, me, man, mate, target, reach_m2, numbers);

  const Place spot = room.Spot();
  if (Square(target.x - spot.x, target.z - spot.z) > reach_m2) return false;
  if (!watch_the_passer) return true;
  if (uint32_t(passer) <= 21 && room.PasserAimsAt(passer) == man) return true;

  const float his_way_m = std::sqrt(Square(mate.x - target.x, mate.z - target.z));
  float against = running ? 0.0f : numbers.free_mate_penalty_m;
  if (Sign(room.BallZ() - mate.z) != Sign(room.Spot().z - mate.z) && !room.BehindTheBall(man, numbers.across_behind_slack_m))
    against += CrossingMetres(room, std::fabs(room.Difference_deg(me.heading_deg, room.WayBearing_deg(mate, spot))), numbers);
  if (me.running && me.forward && !room.Past(room.Mine().x, mate.x, numbers.behind_slack_m)) against += numbers.behind_m;
  const float his_bearing = room.Bearing_deg(mate, target);
  const bool mate_forward = numbers.forward_mate_deg > std::fabs(room.Difference_deg(me.heading_deg, his_bearing));
  if (running && mate_forward && room.Past(room.Mine().x, mate.x, numbers.forward_mate_slack_m)) against += numbers.forward_mate_m;
  if (!me.running && running && std::fabs(target.z) > room.PitchLine1C() && std::fabs(mate.z) > std::fabs(room.Mine().z))
    against += numbers.wider_mate_m;
  float gain = 0.0f;
  if (even_if_old && running && me.lane_differs) gain = room.MateGain(man);
  if (me.striker && room.RoleOf(number) != 9 && !room.BehindTheBall(man, numbers.not_behind_slack_m)) against += numbers.striker_penalty_m;
  if (room.HasTheByteFlag(man)) against += numbers.flag_bonus_m;
  if (numbers.short_way_m > me.way_m && his_way_m > me.way_m + numbers.short_way_margin_m) return false;
  against += his_way_m;
  const float mine = me.bonus + me.way_m;
  against -= gain;
  return mine > against;
}

}  // namespace

bool AMateTakesTheSpot(Room& room, int man, bool watch_the_passer, bool even_if_old, const RoomNumbers& numbers) {
  Me me{};
  me.man = man;
  const Place mine = room.Mine(), spot = room.Spot();
  me.way_m = std::sqrt(Square(mine.x - spot.x, mine.z - spot.z));
  const int order = room.MyOrder();
  me.reach_m2 = ReachSquared(room, numbers);
  me.running = room.IsRunning(man);
  if (!me.running && order == 38) {
    const int pad = room.PadState(man);
    me.running = pad >= 9 || pad == 6;
  }
  me.bonus = me.running ? 0.0f : numbers.my_bonus_m;
  const float bearing = room.Bearing_deg(room.Mine(), room.Spot());
  me.heading_deg = room.Heading_deg();
  const float off = std::fabs(room.Difference_deg(bearing, me.heading_deg));
  me.forward = numbers.forward_deg > off;
  if (!me.forward && Sign(room.BallZ() - room.Mine().z) != Sign(room.Spot().z - room.Mine().z) &&
      !room.BehindTheBall(man, numbers.across_behind_slack_m))
    me.bonus += CrossingMetres(room, off, numbers);
  if (room.HasTheByteFlag(man)) me.bonus += numbers.flag_bonus_m;
  const int passer = room.Passer();
  me.striker = room.RoleOf(-1) == 9 && order == 38;
  Place target{};
  room.WayTarget(target);
  me.lane_differs = !me.running || room.TargetAcrossFromSpot(numbers.same_lane_m);
  me.bearing_deg = room.Bearing_deg(room.Mine(), target);

  for (int number = 0; number < 11; ++number) {
    const int mate = (man >= 11 && man < 22 ? 11 : 0) + number;
    if (uint32_t(mate) > 21) continue;
    if (Takes(room, me, number, mate, watch_the_passer, even_if_old, passer, numbers)) return true;
  }
  return false;
}

}  // namespace pes::second_line_search
