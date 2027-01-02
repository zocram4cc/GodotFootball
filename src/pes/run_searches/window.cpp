// 0x140643A30: a cross is on - the ball is far enough out and far enough up, and the lane from the ball is narrow, or the ball is far up and wide.
#include "deg.hpp"

namespace pes::run_searches {

namespace {
constexpr int kCrossOrder = 7;  // OPEN: what the team order is
}  // namespace

bool IsCrossOn(Match& m, const Numbers& n, int side, uint32_t holder) {
  uint32_t on_ball = m.BallHolder();
  if (on_ball >= kPlayers) on_ball = m.NextOnBall();
  const int8_t forward = m.Forward(side);
  if (on_ball >= kPlayers) on_ball = m.SideMan78(side);
  if (on_ball >= kPlayers) return false;

  // Which way he moves.
  const Vec3 v = m.Velocity(on_ball);
  float moving = 0.0f;
  if (!(v.z == 0.0f && v.x == 0.0f)) {
    moving = Towards(m, v.x, v.z);
    if (0.0f > moving) moving += 360.0f;
    else if (moving >= 360.0f) moving -= 360.0f;
  }
  const float attack = m.AttackHeading(forward);

  const bool ordered = m.TeamOrder(side, kCrossOrder);
  const bool by_concept = !ordered && m.KeptByConcept(side, NumberOf(holder), holder);
  const bool asked = ordered || by_concept;
  const Lines& lines = m.Pitch();
  const float box = lines.box_line;

  // Unasked and short of the box, only a holder going more or less up the pitch.
  if (!asked && box > float(forward) * m.Ball().x) {
    float off = moving - attack;
    if (std::fabs(off) > 180.0f) off -= (0.0f > off ? -1.0f : 1.0f) * 360.0f;
    if (std::fabs(off) > n.cross_shape_turn_deg) return false;
  }

  const float up = float(forward) * m.Ball().x;
  // Central and short of the box: nothing to cross from. Asked of the side, a ball outside the goal area's width and not past the other
  // side's line may be so while it is still well short.
  bool early = false;
  if (asked) {
    const int other = side == 0;
    if (std::fabs(m.Ball().z) > lines.goal_area_half_width && !m.Past(m.LineOfSide44(other), m.Ball().x, uint8_t(forward), -15.0f))
      early = box - n.ball_deep_for_any_width_m > up;
  }
  if (!early && box > up && lines.box_half_width > std::fabs(m.Ball().z)) return false;

  // Asked of the side: the ball must be as wide as the box some way out, and less wide the farther up it is.
  if (asked) {
    float share = 1.0f;
    if (!(n.ball_deep_for_any_width_m >= up)) {  // a depth that is not a number takes the ramp, as PES's jump does
      const float from = box * n.width_grows_from_box_share;
      share = !(up >= from) ? (up - from) / (n.ball_deep_for_any_width_m - from) : 0.0f;
    }
    const float width = (lines.box_half_width - n.width_floor_m) * (share * 100.0f) / 100.0f + n.width_floor_m;
    if (width > std::fabs(m.Ball().z)) return false;
  }

  // The man on the ball: somebody of the other side before him or near him asks for a wider lane from the ball.
  bool pressed = m.OtherAhead(on_ball, attack, n.holder_cone_half_deg, n.holder_cone_m);
  if (!pressed) pressed = m.CrowdAround(on_ball, n.holder_near_m) != 0;
  const float lane = m.LaneWidth(n.lane_kind, n.lane_m);
  const float wanted = pressed ? n.lane_wanted_pressed_m : n.lane_wanted_m;
  if (!(wanted >= lane)) return true;

  // No lane: still on, if the ball is up enough and wide, or at the goal line outside the posts.
  const float now_up = float(forward) * m.Ball().x;
  if (!asked) {
    if (box - n.short_of_box_m > now_up) return false;
  } else if (by_concept) {
    if (box - n.short_of_box_by_concept_m > now_up) return false;
  } else if (0.0f > now_up) {
    return false;
  }
  const float across = std::fabs(m.Ball().z);
  if (!(lines.goal_area_half_width + n.beside_goal_area_m > across)) return true;
  if (lines.goal_area_line > now_up) return false;
  return !(lines.goal_half_width > across);
}

}  // namespace pes::run_searches
