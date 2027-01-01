// May he go past the man who runs across him? With the ball at his feet and him nearer to it than the man, he turns toward one of the
// two points beside that man: sharply behind him when the man cuts across 2 to 5 m ahead, else two thirds of the way.
#pragma once

#include "../carrier_memory.hpp"
#include "angle.hpp"
#include "numbers.hpp"

namespace pes::dribble_ways {

using carrier::Vec3;

// where PES builds its answer on its stack; what it does not set there goes along
enum class Slot { kFirst, kTurned, kPlain };

template <typename He>
void CarryOn(He& he, const Numbers& n, Slot slot, float course, float angle, float weight) {
  he.Clear(slot);
  he.Answer(slot, he.ChooseAWay(course, angle, weight), angle);
}

// The crossing man runs, the ball goes, and where the two lanes meet says how he passes him.
template <typename He>
void GoPastHim(He& he, const Numbers& n, float course) {
  const float ticks_ahead = he.TicksPerSecond() * n.glance + n.glance;
  const auto ahead = int64_t(ticks_ahead);
  const Vec3 now = he.OtherAfter(0.f);
  const Vec3 later = he.OtherAfter(float(uint32_t(ahead)));
  const Vec3 ball = he.BallAfter(0);
  const Vec3 ball_later = he.BallAfter(uint32_t(ahead));
  he.LookAtTheBall();
  const float heading = he.OtherHeading(n.walking);
  (void)heading;  // PES asks for it and does not use it
  const float side = he.SignedFromCourse(course, he.Angle(ball, now));

  Vec3& lane_end = he.RoomForTheLane();  // PES builds it where it later builds its first answer
  lane_end = ball;
  he.MoveAlongCourse(lane_end, n.lane);
  const Vec3 meet = he.WhereTheyMeet(ball, lane_end, now, later);
  bool turn_to_second = 0.f <= side;
  bool behind = false;
  if (!(meet.y < 0.f)) {
    float angle = course;
    if (0.f > course) angle = course + n.full_circle;
    else if (!(course < n.full_circle)) angle = course - n.full_circle;
    Vec3 later_end = ball_later;
    he.Move(later_end, angle, n.lane);
    const float squared = he.SquaredDistance(meet, ball);
    behind = !(squared <= n.cut_across_from) && !(n.cut_across_to <= squared);
  }
  float turn[2];
  if (behind) {
    turn[0] = n.cut_behind;
    turn[1] = -n.cut_behind;
    turn_to_second = !turn_to_second;
  } else {
    for (int k = 0; k < 2; ++k) {
      const float apart = he.ApartFromCourse(he.Angle(ball, he.SidePoint(k)));
      turn[k] = apart > n.turn_most ? n.turn_most : (n.turn_least > apart ? n.turn_least : apart);
    }
    turn[1] = -turn[1];
  }
  const float by = turn[turn_to_second];

  if (he.NoTrickPause() && he.HasTheSkill(n.skill)) {
    he.AnswerTrick(course + by * n.half_turn_share, turn_to_second ? -1 : 1);
    he.RememberCourse(course);
    return;
  }
  const int step = he.LatestStep();
  if (step != 3 && step != 7 && he.HisCount() >= n.pairs && behind && he.HisFacingApartFromBest() < n.turn_least) {
    he.Clear(Slot::kFirst);
    he.Answer(Slot::kFirst, 3, course + by);
    return;
  }
  CarryOn(he, n, Slot::kTurned, course, (by + by) / n.carry_thirds + course, n.carry_weight);
}

template <typename He>
void MayHeGoPastHim(He& he, const Numbers& n, float course) {
  // a run just begun is carried on
  if (he.Latest().kind == n.feint_kind && he.Latest().step == n.feint_step && he.Latest().detail == n.feint_detail &&
      !he.LatestTwoAlike()) {
    he.BeginRunOn();
    he.AnswerRunOn(he.ChooseAWay(course, course, n.carry_weight));
    return;
  }
  if (!(he.CrossingMan() <= n.last_player)) return CarryOn(he, n, Slot::kFirst, course, course, n.carry_weight);
  he.TakeTheCrossingMan();
  he.AskTheCrossingMansHeading(n.walking);
  const float frames = float(he.FramesOfTheThought());
  Vec3 off = he.OtherAfter(frames);
  const Vec3 ball = he.BallForTheDistance(uint32_t(he.FramesOfTheThought()));
  off.y -= ball.y;
  off.x -= ball.x;
  off.z -= ball.z;
  if (!(off.y * off.y + off.x * off.x + off.z * off.z <= n.far_squared))
    return CarryOn(he, n, Slot::kFirst, course, course, n.carry_weight_clear);
  const uint32_t mine = he.MyNumber();
  const float my_ball = he.SquaredToBall(mine);
  const bool nearer = !(my_ball > he.SquaredToBall(he.CrossingMan()));
  const bool too_far = mine <= n.last_player && he.SquaredToBall(mine) > n.at_his_feet_squared;
  if (too_far || !nearer) return CarryOn(he, n, Slot::kPlain, course, course, n.carry_weight);
  GoPastHim(he, n, course);
}

}  // namespace pes::dribble_ways
