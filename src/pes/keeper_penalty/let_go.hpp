// Does the goalkeeper let the ball go? True when it is on its way out over the goal line and nothing asks him to touch it:
// nobody gets there soon after it crosses, it misses the frame, and it passes wide or high enough of the goal and of him.
// `He` answers about the match (let_go_adapter.cpp).
#pragma once

#include <cmath>
#include <cstdint>

#include "let_go_numbers.hpp"

namespace pes::keeper_penalty {

// Where he looks against where the ball is and the way out of his end. `back`: he has his back to that way.
template <class He>
bool IsTurnedToWatchIt(He& he, const LetGoNumbers& n, float way_out, float to_ball, bool& back) {
  back = false;
  if (n.on_the_ball_deg > he.OffHisFacing(to_ball)) {
    if (he.OffHisFacing(way_out) > n.way_out_seen_deg) return false;
  } else {
    const float off = he.OffHisFacing(way_out);
    if (off > n.back_turned_deg) {
      back = true;
      return true;
    }
    if (off > n.half_turned_deg) return false;
  }
  return !(he.Apart(way_out, to_ball) > n.ball_side_deg);
}

// He stands in his penalty area, and not in the goal behind its line.
template <class He>
bool IsWhereHeCanLeaveIt(He& he) {
  const float x = std::fabs(he.Place().x), z = std::fabs(he.Place().z);
  if (x > he.HalfLength() && he.PostAcross() > z) return false;
  return !(he.AreaDepthLine() > x) && !(z > he.AreaHalfWidth());
}

template <class He>
bool LetsItGo(He& he, const LetGoNumbers& n, bool late, uint8_t frames) {
  he.LookAtHimself();
  const float way_out = he.WayOut();
  if (he.IsAlreadyLettingItGo()) return false;

  float to_ball = he.FromTheBall() + 180.f;
  if (0.f <= to_ball) {
    if (!(to_ball < 360.f)) to_ball -= 360.f;
  } else {
    to_ball += 360.f;
  }
  const bool soon = late && frames < uint32_t(he.Seconds(n.soon_s));

  bool back = false;
  if (!IsTurnedToWatchIt(he, n, way_out, to_ball, back)) return false;
  if (he.CannotAct()) return false;
  if (he.MotionKind() == n.refused_motion && !back) return false;
  he.LookAtTheScene();
  if (!IsWhereHeCanLeaveIt(he)) return false;

  he.LookAhead(uint8_t(he.Seconds(n.first_look_s)));
  const int horizon = he.Seconds(n.horizon_s);
  const int over_by = he.Seconds(n.over_the_bar_by_s);
  int from = he.Seconds(n.judges_from_s);
  if (soon) from = he.Seconds(n.soon_s);
  const float speed = he.BallSpeed();  // km/h
  const float margin = n.fast_kmh > speed ? n.margin_slow : n.margin_fast;

  struct Spot {
    float x, y, z;
  } crossing{0.f, 0.f, 0.f};
  int crossing_frame = int(n.never);
  bool close = false;

  for (int i = 0; i < horizon; ++i) {
    const auto ball = he.LookAhead(uint8_t(i));
    const auto then = he.HimIn(uint8_t(i));

    float bearing = 0.f;
    if (!(ball.z == then.z && ball.x == then.x)) {
      bearing = he.Atan2(ball.x - then.x, ball.z - then.z);
      if (0.f > bearing) bearing += n.turn_rad;
      bearing *= n.deg_in_a_rad;
    }
    if (he.Apart(to_ball, bearing) > n.comes_past_deg) {
      const float dz = then.z - ball.z, dx = then.x - ball.x;
      const float apart = std::sqrt(dz * dz + dx * dx);
      if (n.close_m > apart) close = true;
      if (!(i < he.Seconds(n.close_later_s)) && n.close_later_m > apart) close = true;
      // A ball that passes near him below the bar: he has to be clear of it, sideways and in height.
      if (n.near_him_m > apart && margin + he.BarHeight() > ball.y) {
        const float ability = float(he.Ability()) * 0.01f * 100.f / 180.f;
        const float height = he.Scaled(ability);
        if (!(apart > ability * n.clear_of_him)) return false;
        if (!(ball.y > height)) return false;
      }
    }

    if (he.HalfLength() > std::fabs(ball.x)) continue;
    if (crossing.x == 0.f) {
      crossing = {ball.x, ball.y, ball.z};
      crossing_frame = i;
      if (ball.y > he.BarHeight() + n.over_the_bar_m && over_by <= i) return false;
    }
    if (i < from) continue;
    if (std::fabs(then.x) > std::fabs(ball.x)) continue;

    // Somebody who reaches the ball where it is, the further the more it comes across the goal, asks for the next frame.
    const float off = he.AngleOffTheGoal();
    const float widen = n.across_from_deg >= off ? 0.f : off >= n.across_full_deg ? 1.f : (off - n.across_from_deg) / (n.across_full_deg - n.across_from_deg);
    if (he.SomebodyReaches(widen * n.reach_more_m + n.reach_m)) continue;

    // The ball is out of everybody's reach here: the rest is decided in this frame.
    const uint32_t first = uint32_t(crossing_frame);
    if (he.FramesTheyNeed() < first + he.TicksPerSecond() / n.third) return false;
    if (he.FramesWeNeed() < first + he.TicksPerSecond() / n.third) return false;
    const float wide = std::fabs(crossing.z), high = std::fabs(crossing.y);
    if (he.PostRadius() + n.ball_radius > std::fabs(wide - he.PostAcross())) return false;  // off the post
    if (std::fabs(he.ActionTurn()) > n.action_turn_deg) return false;

    if (back) {
      const float his = he.HisSpeed();
      if (he.PostAcross() - n.ball_across >= wide && he.BarHeight() - n.ball_across >= high && speed > n.back_fast_kmh && his > n.back_running_kmh)
        return true;
      const float outside = he.PostAcross() + n.ball_across;
      if (!(wide >= outside)) return false;
      if (!(std::fabs(he.Place().z) >= outside)) return false;
      if (!(n.back_near_m > std::fabs(he.Place().z - crossing.z))) return false;
      return his > n.back_running_kmh;
    }

    // Just past the post, fast, and out to the side of him near his line: left at once.
    if (he.PostAcross() + n.post_band_out >= wide && wide >= he.PostAcross() - n.post_band_in && he.BarHeight() - n.post_band_out >= high) {
      const float pace = he.FramesAMetre();
      if (!close && speed > n.fast_kmh) {
        const float limit = float(uint32_t(uint8_t(i))) * pace * n.post_pace + n.post_side_m;
        if (std::fabs(he.Place().z - crossing.z) > limit && std::fabs(he.Place().x) > he.HalfLength() - n.post_off_line_m &&
            uint32_t(uint8_t(i)) <= he.TicksPerSecond() / n.third)
          return true;
      }
    }

    const float dy = crossing.y - he.Place().y, dx = crossing.x - he.Place().x, dz = crossing.z - he.Place().z;
    if (he.PostAcross() + n.wide_band >= wide && wide >= he.PostAcross() + 1.f && he.BarHeight() + 1.f >= high) {
      if (dy * dy + dx * dx + dz * dz > n.wide_of_him_squared) return true;
    }
    if (high > he.BarHeight() + he.OverTheBar() - n.ball_radius) return he.BarHeight() + margin + 1.f >= high;
    if (he.SceneState() != n.scene_leaves) return false;
    if (!(he.PostAcross() + n.wide_band >= wide)) return false;
    if (!(he.BarHeight() + 1.f >= high)) return false;
    return dy * dy + dx * dx + dz * dz > n.scene_of_him_squared;
  }
  return false;
}

}  // namespace pes::keeper_penalty
