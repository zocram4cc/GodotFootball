// How the goalkeeper plans his save of a ball he can reach (PES's function 0x14210BE70): where he takes it, when, and which kind of motion.
// The rules in PES's order, no address of PES's in it. `He` answers what the rules read of the match.
#pragma once
#include <cmath>
#include <cstdint>

#include "dive.hpp"

namespace pes::keeper_dive {

// The height-scaled reaches of a dive, in metres for a keeper of 1.80 m (ratio 1): each class of dive counts 85 % of the way to the next.
struct Reaches {
  float step, near, middle, far, longest;
  static Reaches Of(float ratio, const Numbers& n) {
    const float a = ratio * n.reach_a_m, b = ratio * n.reach_b_m, c = ratio * n.reach_c_m, d = ratio * n.reach_d_m, e = ratio * n.reach_e_m;
    const auto towards = [&n](float low, float high) { return (high - low) * n.reach_share / 100 + low; };
    return {towards(a, b), towards(b, c), towards(c, d), towards(d, e), e};
  }
};

// A ball he has time for but that is 2.5 m or more away: he first moves towards it. False if even the longest dive does not make up his lateness.
template <typename He>
bool MovesTowardsIt(He& he, float distance, float bearing, uint32_t late, float ratio, uint32_t tick, const Numbers& n) {
  constexpr int kWayOfMoving = 2;
  const float pace = he.Pace(kWayOfMoving);
  const float rate = he.TicksPerSecondAsNumber();
  const Reaches reach = Reaches::Of(ratio, n);
  const float short_by = n.cm_in_a_metre / (rate * pace) * float(uint64_t(late));
  he.TakeHisOwnPlace();
  if (reach.near > short_by) {
  } else if (reach.middle > short_by) {
    const float left = distance - reach.step;
    distance = 1.0f > left ? 1.0f : left;
  } else if (reach.far > short_by || reach.longest > short_by) {
    distance -= reach.step;
  }
  if (short_by >= reach.longest + 1) return false;  // an unordered one goes on
  if (tick < uint32_t(he.TicksPerSecond()) * 10 / 48) return false;
  if (0 > distance) {
    distance = 0;
    he.ReachKind() = 0;
  }
  he.Move(Within360(bearing), distance);
  return true;
}

// He is too far for any dive: he goes to where the ball is over the line, or holds where he was told to stand.
template <typename He>
void RunsForIt(He& he, Plan& plan, uint32_t cross, uint32_t spare, const Numbers& n) {
  he.TakeTheBallAt(cross);
  const uint32_t to_there = he.TicksFromWhereHeStands();
  he.HoldHisHeldPointIfNearer(to_there, cross);
  plan.where = he.Point();
  plan.kind = kKindThree;
  const float frames = float(int32_t(uint32_t(int32_t(he.TicksToTheShot())) - spare)) * n.clip_frames_per_s;
  plan.clip_time = frames / float(uint32_t(he.TicksPerSecond()));
}

// A ball that is not worth a dive at once: too little time has passed, or it is close to him. He looks whether an opponent gets there.
template <typename He>
void WaitsOrGoesToMeetIt(He& he, Plan& plan, uint32_t& needs, uint32_t tick, uint32_t spare, float ratio, uint32_t cross, const Numbers& n) {
  constexpr int kHeadReach = 6, kHighestReach = 11;
  const auto time_of_one = [&] { return n.clip_frames_per_s / float(uint32_t(he.TicksPerSecond())); };
  const uint32_t opponent = he.TicksOfTheNearestOpponent();
  if (!he.AnOpponentIsNear() && !(uint32_t(he.TicksPerSecond()) + tick > opponent)) {
    const float head = he.Reach(kHeadReach, ratio);
    if (!(he.AskedPoint().y > head)) {
      plan.where = he.Point();
      plan.kind = kKindTwo;
      plan.clip_time = time_of_one();
      needs = 0;
      return;
    }
    plan.where = he.Point();
    if (!(needs + spare < tick)) {
      plan.kind = kKindTwo;
      plan.clip_time = time_of_one();
      return;
    }
    // The ball is high: the first tick at which it is down to where he can take it.
    const uint32_t half = uint32_t(he.TicksPerSecond()) >> 1;
    const uint8_t latest = uint8_t(uint8_t(tick) - uint8_t(needs) - uint8_t(spare) - uint8_t(half));
    for (uint32_t t = tick; t < kLookAhead && t - tick <= latest; ++t) {
      const Vec3 ball = he.BallAt(t);
      if (t < cross && !(head >= ball.y)) continue;
      const uint32_t to_there = he.TicksToReach(ball);
      if (uint32_t(uint8_t(half)) + to_there + spare < tick) {
        plan.where = he.LastBallAt();
        needs = to_there;
        plan.clip_time = time_of_one();
      }
      return;
    }
    return;
  }
  // An opponent is there, or gets there first: he goes to meet the ball.
  if (tick > needs + spare) {
    const uint32_t free = tick - needs - spare;
    const uint32_t half = uint32_t(he.TicksPerSecond()) >> 1;
    if (free > half && half - free + tick < kLookAhead) he.TakeTheBallIfLowEnough(half - free + tick, kHighestReach, ratio, n.reach_spare_m);
  }
  plan.where = he.Point();
  plan.kind = kKindTwo;
}

// Nothing has given him a motion: what is left for him.
template <typename He>
void WithoutAMotion(He& he, Plan& plan, uint32_t needs, uint32_t tick, uint32_t cross, const Numbers& n) {
  constexpr int kSecondReach = 4;
  const uint32_t late = needs > tick ? needs - tick : 0;
  he.NoteLateness(late);
  uint32_t reaches = 0;  // ticks to where the ball crosses
  if (cross < kLookAhead) reaches = he.TicksToReachAtTheLine(cross, kSecondReach);
  const uint32_t patience = uint32_t(he.TicksPerSecond()) * 12 / 10;
  const auto rate = [&he] { return uint32_t(he.TicksPerSecond()); };
  const auto time_of_one = [&] { return n.clip_frames_per_s / float(rate()); };
  if (needs < rate() && late < patience) {  // he can be there: the point he was asked about
    plan.where = he.AskedPoint();
    const float time = time_of_one();
    plan.kind = kKindOne;
    plan.clip_time = time;
    return;
  }
  const uint32_t third_and_needs = rate() / 3 + needs;
  if (cross > third_and_needs && cross > rate()) {
    plan.where = he.BallAt(cross);
    const float time = time_of_one();
    plan.kind = kKindFive;
    plan.clip_time = time;
    if (rate() / 3 + reaches < cross) {
      const float frames = float(int32_t(reaches - 1)) * n.clip_frames_per_s;
      const uint32_t per_second = rate();
      plan.kind = kKindOne;
      plan.clip_time = frames / float(per_second);
    }
    return;
  }
  if (cross > uint32_t(uint64_t(he.TicksPerSecondAsNumber() * n.long_way_s)) && late > (rate() >> 1)) {
    plan.where = he.BallAt(cross);
    const float time = time_of_one();
    plan.kind = kKindFive;
    plan.clip_time = time;
    if (rate() / 3 + reaches < cross) {
      he.SetClipTime(plan, int32_t(reaches - 1));
      plan.kind = kKindOne;
    }
    return;
  }
  int32_t wait = 0;
  const bool yes = he.AsksForOneMore(wait, cross);
  if (!yes && wait <= 0) {
    plan.where = he.AskedPoint();
    const float time = time_of_one();
    plan.kind = kKindThree;
    plan.clip_time = time;
    return;
  }
  plan.where = he.AskedPoint();
  const float frames = float(wait) * n.clip_frames_per_s;
  const uint32_t per_second = rate();
  plan.kind = kKindOne;
  plan.clip_time = frames / float(per_second);
}

// PES's three choices of a dive, each tried when the one before found nothing: motions 67, 68 and 70. `needs` is what he needs to get there.
template <typename He>
void ChooseTheDive(He& he, Plan& plan, uint32_t needs, uint32_t cross, float turned, const Numbers& n) {
  const auto frames_of = [&n](uint32_t ticks) { return float(int32_t(ticks)) * n.clip_frames_per_s; };
  const auto take = [&](uint32_t ball_tick) {
    plan.ball_at = he.BallAt(ball_tick);
    plan.where = he.Point();
  };
  const auto with_time = [&](float frames, int motion, int32_t wait) {
    const uint32_t rate = uint32_t(he.TicksPerSecond());
    plan.motion = motion;
    plan.wait_ticks = wait;
    plan.clip_time = frames / float(rate);
  };
  constexpr int kFirstDive = 67, kSecondDive = 68, kThirdDive = 70;

  if (he.FindsTheFirstDive(needs, cross, turned)) {
    take(uint32_t(he.WaitTicks()) + needs);
    with_time(frames_of(needs - 2), kFirstDive, he.WaitTicks());
  } else if (he.WaitTicks() > 0) {
    take(uint32_t(he.SecondWaitTicks()) + needs);
    with_time(frames_of(uint32_t(he.WaitTicks()) - 2 + needs), kFirstDive, he.SecondWaitTicks());
  } else if (!he.IsGivenUp()) {
    if (he.FindsTheSecondDive(needs, cross, turned)) {
      take(uint32_t(he.WaitTicks()) + needs);
      with_time(frames_of(needs - 1), kSecondDive, he.WaitTicks());
    } else if (he.WaitTicks() > 0) {
      take(uint32_t(he.SecondWaitTicks()) + needs);
      he.SetClipTime(plan, int32_t(uint32_t(he.WaitTicks()) - 1 + needs));
      plan.wait_ticks = he.SecondWaitTicks();
      plan.motion = kSecondDive;
    } else if (he.FindsTheThirdDive(needs, cross, turned)) {
      take(uint32_t(he.WaitTicks()) + needs);
      he.SetClipTime(plan, int32_t(needs - 2));
      plan.wait_ticks = he.WaitTicks();
      plan.motion = kThirdDive;
    } else if (he.WaitTicks() > 0) {
      take(uint32_t(he.SecondWaitTicks()) + needs);
      he.SetClipTime(plan, int32_t(uint32_t(he.WaitTicks()) - 2 + needs));
      plan.motion = kThirdDive;
    }
  }
}

// (0x14210BE70) `tick` is when the ball is where he is asked to take it (`he.AskedPoint()`), `ratio` his height against 1.80 m.
template <typename He>
void PlanTheSave(He& he, Plan& plan, uint32_t tick, float ratio, const Numbers& n = kPes) {
  constexpr int kFirstReach = 3;
  uint32_t cross = he.AnUnknownAnswer();
  if (he.GoesOut() && tick < kLookAhead)
    for (uint32_t t = tick; t < kLookAhead; ++t)
      if (he.IsOverTheLine(t, n)) {
        plan.ball_at = he.LastBallAt();
        cross = t;
        break;
      }

  he.ReachKind() = kFirstReach;
  he.Point() = he.AskedPoint();
  uint32_t needs = he.TicksToReachAskedPoint();
  const uint32_t spare = uint32_t(uint64_t(he.TicksPerSecondAsNumber() / n.past_the_first_look_s));
  const float distance = he.LookAtThePoint();  // from him, metres
  const float bearing = he.BearingOfThePoint();
  plan.kind = kKindOne;

  bool has_moved = false;
  if (!(spare + needs < tick) && !(n.worth_moving_m > distance)) {
    const uint32_t late = needs > tick ? needs - tick : 0;
    if (!MovesTowardsIt(he, distance, bearing, late, ratio, tick, n)) {
      RunsForIt(he, plan, cross, spare, n);
      return;
    }
    needs = he.TicksToReachWhereHeMoved();
    has_moved = true;
  } else {
    WaitsOrGoesToMeetIt(he, plan, needs, tick, spare, ratio, cross, n);
  }

  // The way to the point, and a push of the ball of 16 km/h that way.
  const float turned = he.AimAtThePoint(n);
  if (needs > kLookAhead - 1) needs = kLookAhead - 1;
  if (!has_moved) return;

  ChooseTheDive(he, plan, needs, cross, turned, n);
  if (plan.motion != 0) return;
  WithoutAMotion(he, plan, needs, tick, cross, n);
}

}  // namespace pes::keeper_dive
