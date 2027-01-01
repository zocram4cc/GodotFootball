// How the goalkeeper of the computer's prepares his dive: the rules, in PES's order. No address of PES's in it. `He` answers what the rules read
// of the match; `numbers.hpp` holds the numbers.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"
#include "plan.hpp"

namespace pes::keeper_dive {

inline constexpr uint32_t kLookAhead = 250;  // ticks of the ball's predicted flight

inline float Within360(float degrees) {
  constexpr float kTurn = 360;
  if (0 > degrees) return degrees + kTurn;
  if (!(degrees < kTurn)) return degrees - kTurn;
  return degrees;
}

// How far apart two bearings are, the short way round.
inline float Apart(float one, float other) {
  float apart = one - other;
  if (std::abs(apart) > 180) apart -= (0 > apart ? -1.0f : 1.0f) * 360;
  return std::abs(apart);
}

// A time of so many ticks, in clip frames.
template <typename He>
float ClipTime(He& he, int32_t ticks, const Numbers& n) {
  const float frames = float(ticks) * n.clip_frames_per_s;
  return frames / float(uint32_t(he.TicksPerSecond()));
}

// ------------------------------------------------------------------------------------------------------------------------------------------
// A ball that gets round him (0x14210B890). `tick` is when it does, `rest` what he still needs to end the jump he is in.

template <typename He>
void PlanForABallGettingRoundHim(He& he, Plan& plan, const Vec3& point, uint32_t tick, uint32_t rest, const Numbers& n = kPes) {
  constexpr int kFirstReach = 3, kSecondReach = 4;  // OPEN: the two kinds of reach PES asks about (0x1406B9270)
  constexpr int kMotion = 70;
  plan.unknown_37 = 1;
  he.Point() = point;

  uint32_t needs = he.TicksToReach(kFirstReach, true) + rest;
  const uint32_t spare = uint32_t(uint64_t(he.TicksPerSecondAsNumber() / n.past_the_first_look_s));
  bool no_time = spare + needs < tick;
  if (!no_time) no_time = tick < uint32_t(he.TicksPerSecond()) / 10;
  uint8_t stays = kKindOne;
  if (!no_time) {
    needs = he.TicksToReach(kSecondReach, false) + rest;
    const uint32_t early = uint32_t(uint64_t(he.TicksPerSecondAsNumber() * n.long_before_s));
    no_time = early + needs < tick;
    stays = kKindThree;
  }
  if (no_time) {  // there is nothing to work out: he takes the point
    plan.kind = stays;
    plan.where = he.Point();
    plan.clip_time = ClipTime(he, int32_t(needs - 1), n);
    return;
  }

  // A push of the ball at 16 km/h towards the point, and the tick at which the ball is over his goal line.
  he.FindThePush(n.push_speed_mph, n.seconds_in_an_hour);
  he.CrossingTick() = he.AnUnknownAnswer();
  if (he.GoesOut() && tick < kLookAhead)
    for (uint32_t t = tick; t < kLookAhead; ++t)
      if (he.IsOverTheLine(t, n)) {
        he.CrossingTick() = t;
        break;
      }

  const uint32_t ticks = needs < kLookAhead - 1 ? needs : kLookAhead - 1;
  if (he.FindsATake(ticks)) {
    plan.kind = kKindThree;
    plan.ball_at = he.BallAt(uint32_t(he.WaitTicks()) + ticks);
    plan.where = he.Point();
    const float frames = float(int32_t(ticks - 1)) * n.clip_frames_per_s;
    const uint32_t rate = uint32_t(he.TicksPerSecond());
    plan.motion = kMotion;
    plan.wait_ticks = he.WaitTicks();
    plan.clip_time = frames / float(rate);
  } else if (he.WaitTicks() > 0) {
    plan.kind = kKindThree;
    plan.ball_at = he.BallAt(ticks);
    plan.where = he.Point();
    const float frames = float(int32_t(uint32_t(he.WaitTicks()) - 1 + ticks)) * n.clip_frames_per_s;
    const uint32_t rate = uint32_t(he.TicksPerSecond());
    plan.wait_ticks = 0;
    plan.motion = kMotion;
    plan.clip_time = frames / float(rate);
  } else {
    he.Point() = he.BallAt(he.CrossingTick());
    plan.where = he.Point();
    plan.kind = kKindThree;
    plan.clip_time = n.clip_frames_per_s / float(uint32_t(he.TicksPerSecond()));
  }
}

// ------------------------------------------------------------------------------------------------------------------------------------------
// The whole of the preparation (0x14210AAD0).

// Whether the dive he has planned still stands, when this is not the first tick of a save.
template <typename He>
bool DiveStillStands(He& he, Plan& plan, const Numbers& n) {
  if (he.EventIsNew()) {  // INF: what has just happened to the ball; he holds the plan for a fifth of a second, then asks again
    if (plan.hold_ticks == 0) {
      plan.hold_ticks = uint8_t(uint64_t(he.TicksPerSecondAsNumber() * n.after_an_event_s + 0.5f));
      return false;
    }
    --plan.hold_ticks;
    return plan.under_way != 0;
  }
  constexpr uint32_t kPlayersCount = 22;
  if (!(he.AskWhoHasTheBall() >= kPlayersCount) || plan.event_frame != he.EventFrame()) return false;  // a player has it, or a new event
  if (plan.under_way != 1) return plan.under_way != 0;
  // He moves towards one place while his clip looks at another: he gives it up.
  constexpr int kMovingFast = 3;
  return !(he.MotionPace() >= kMovingFast && he.HeadsOffHisFacing() > n.heads_off_deg);
}

// The ball's flight, tick by tick, for the first place where he can take it. True if a plan was made.
template <typename He>
bool LookAlongTheFlight(He& he, Plan& plan, Vec3 ball, uint32_t rest, float past_box, const Numbers& n) {
  plan.unknown_37 = 0;
  float rise = he.BallVelocity().y;
  const float ratio = he.HeightRatio();
  uint32_t first_well_off = kLookAhead;
  for (uint32_t t = 1; t < kLookAhead; ++t) {
    if (he.EventIsNew()) {  // the prediction does not know of it yet: a free flight
      const float rate = he.TicksPerSecondAsNumber(), again = he.TicksPerSecondAsNumber();
      ball.x += he.BallVelocity().x;
      ball.z += he.BallVelocity().z;
      rise -= n.gravity_mps2 / (rate * again);
      ball.y += rise;
    } else {
      ball = he.BallAt(t);
    }
    const float deep = std::abs(ball.x);
    if (past_box > deep) continue;
    const float line = he.HalfLength();
    if (deep > line - n.before_the_line_m && he.GoalAreaHalfAcross() > std::abs(ball.z)) {
      if (deep > he.HalfLength() && ball.y > he.BarHeight() + n.over_the_bar_m) {  // over the bar: he only goes there
        plan.where = ball;
        return true;
      }
      constexpr int kHighestReach = 11;
      if (he.Reach(kHighestReach, ratio) + n.reach_spare_m > ball.y) {  // into the mouth of the goal
        he.PlanTheSave(plan, ball, t, rest, ratio, false);
        return true;
      }
    }
    const float bearing = he.BearingFromHim(ball);
    const float off_attack = Apart(bearing, Within360(he.AttackHeading()));
    const float off_goalward = Apart(bearing, Within360(he.Goalward()));
    const float squared = he.SquaredFromHim(ball);
    if (off_goalward > n.well_off_goalward_deg) {
      if (first_well_off > t) first_well_off = t;
    } else if (!(n.under_him_squared_m2 > squared)) {
      continue;
    }
    constexpr int kReachRoundHim = 10;
    if (!(he.Reach(kReachRoundHim, ratio) > ball.y)) continue;

    // The ball passes him within reach.
    const float squared_to_it = he.SquaredFromHim(ball);
    if (off_goalward > n.right_behind_deg || n.near_the_attack_deg > off_attack) {
      constexpr int kReachOverHim = 9;
      if (ball.y > he.Reach(kReachOverHim, ratio) && squared_to_it > n.too_far_squared_m2) {
        const uint32_t eighth = uint32_t(he.TicksPerSecond()) >> 3;
        if (uint32_t(int32_t(std::abs(float(int32_t(t - first_well_off))))) > eighth) {
          he.PlanRoundHim(plan, ball, t, rest);
          return true;
        }
      }
    }
    uint32_t at = t;
    Vec3 take = ball;
    if (std::abs(ball.x) > he.HalfLength() - n.before_the_line_m) take = he.BallAt(--at);  // he takes it the tick before the line
    he.PlanTheSave(plan, take, at, rest, ratio, true);  // PES lends this point from its second copy
    return true;
  }
  return false;
}

template <typename He>
void PrepareTheDive(He& he, const Numbers& n = kPes) {
  Plan& plan = he.plan();
  he.Look();
  bool diving = false, keeps_the_noted_point = false;

  if (!he.IsInHisSavingMove() && plan.marked == 0)  // neither saving nor marked: everything anew
    he.ForgetThePlan();
  else
    diving = DiveStillStands(he, plan, n);
  if (!diving) plan.under_way = 0;  // PES's callees are lent the plan as it stands
  // A point noted for him (record +0x143C) that lies farther from the goal than he does.
  if (!diving && !he.EventIsNew() && he.NotedPointIsFresh() && he.NotedPointIsFartherThanHim())
    keeps_the_noted_point = he.MayKeepTheNotedPoint();

  const uint32_t rest = he.IsInHisPreJump() ? uint32_t(uint64_t(he.TicksPerSecondAsNumber() * n.after_an_event_s)) : 0;
  const float past_box = he.BoxLine() + n.past_the_box_m;

  if (keeps_the_noted_point) {
    diving = true;
    plan.where = he.NotedPoint();
    plan.event_frame = he.EventFrame();
    plan.clip_time = n.clip_frames_per_s / float(uint32_t(he.TicksPerSecond()));
  } else {
    const Vec3 ball = he.BallNow();
    if (diving) {
      // Already diving: when he is at his spot and the ball comes from behind him, the time starts over.
      if (n.keeps_the_spot_squared_m2 > he.SquaredFromHim(plan.where)) {
        const uint32_t rate = uint32_t(he.TicksPerSecond());
        if (he.BallComesFromBehind(rate >> 1) > n.ball_from_behind_deg) plan.clip_time = 0.0f / float(uint32_t(he.TicksPerSecond()));
      }
    } else {
      diving = LookAlongTheFlight(he, plan, ball, rest, past_box, n);
      // The plan is dropped when he is on his way somewhere that has nothing to do with it.
      const int pace = he.MotionPace();
      const float measure = he.UnknownClipMeasure();
      const bool may_drop = pace == 0 ? !(n.slow_clip > measure) : uint32_t(pace - 2) <= 2;
      if (may_drop && he.HeadsOffThePlan(plan.where) > n.dive_heading_off_deg) {
        diving = false;
        plan.clip_time = n.clip_frames_per_s / float(uint32_t(he.TicksPerSecond()));
      }
      plan.event_frame = he.EventFrame();
    }
  }
  plan.under_way = diving;
}

}  // namespace pes::keeper_dive
