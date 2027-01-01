// What is kept on a man from frame to frame, and one frame's renewal of it, in PES's order. No address of PES's in it.
#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "numbers.hpp"

namespace pes::watch_of_man {

using carrier::Vec3;

struct Watch {
  int32_t restart;        // a restart is being taken
  int32_t frame, frames, frames_with_it, since_event, frames_still;
  float unknown_18;
  Vec3 place, velocity;
  float facing, heading;
  int32_t third_of_a_second;  // in ticks
  Vec3 target;
  float clip_angle;
  uint8_t clip_angle_changed, unknown_51[3];
  Vec3 end_one, end_other;  // the middles of the two goal lines, his first
  uint8_t has_ball, has_it_cleanly, ball_out_of_reach, free_ahead, free_behind, wide_deep, wide_near_area, many_behind;
};
static_assert(offsetof(Watch, target) == 0x40 && offsetof(Watch, end_one) == 0x54 && offsetof(Watch, has_ball) == 0x6C && sizeof(Watch) == 0x74);

struct Who {  // what the caller says of him
  int32_t player, unknown_04, side, unknown_0C;
  float bearing, direction;
  Vec3 point;
};

inline float Wrapped(float degrees) {
  if (0 > degrees) return degrees + 360;
  if (!(degrees < 360)) return degrees - 360;
  return degrees;
}

inline float ShortWay(float apart) {
  if (std::abs(apart) > 180) apart -= (0 <= apart ? 1.0f : -1.0f) * 360;
  return std::abs(apart);
}

template <typename He>
void NoteTheBall(He& he, Watch& watch, const Who& who, const Numbers& n) {
  if (he.HasTheBall()) {
    watch.has_ball = 1;
    watch.has_it_cleanly = 1;
    if (he.CountOfRecords() <= n.recent_records && he.LastTouchIsLoose(n.high_ball_m, n.wide_ball_m)) watch.has_it_cleanly = 0;
  } else {
    watch.has_ball = 0;
    watch.has_it_cleanly = 0;
  }
  const int32_t frame = he.Frame();
  ++watch.frames;
  watch.frame = frame;
  watch.frames_with_it = watch.has_ball != 0 ? watch.frames_with_it + 1 : 0;
  watch.since_event = watch.frame - he.LastEventFrame(frame, who.side);
  bool still = false;
  if (he.IsInPlay() && watch.has_ball != 0) {
    const int action = he.MotionAction();
    still = action == 0 || uint32_t(action - 9) <= 1 || n.slow_ball > he.BallPaceMeasure();
  }
  watch.frames_still = still ? watch.frames_still + 1 : 0;
  watch.restart = 0;
  if (he.IsRestart()) {
    watch.restart = 1;
    if (he.RestartAlreadyTaken()) watch.restart = 0;
  }
}

// Where the ball is meant to go for him.
template <typename He>
void NoteTheTarget(He& he, Watch& watch) {
  if (watch.restart == 1) return he.TargetFromTheRestart(watch.target);
  if (he.BallState() == 4) {
    watch.target = he.Place();
    return;
  }
  if (he.MotionAction() != 5) {
    constexpr int kStrikingClip = 7;
    if (he.ClipKind() == kStrikingClip && !(he.ContactFrame() < he.ClipFrame()))
      watch.target = he.BallAt(uint32_t(he.ContactFrame() - he.ClipFrame()));
    else if (watch.has_ball != 0)
      watch.target = he.BallNow();
    else
      he.TargetHeld(watch.target, false);
    return;
  }
  if (he.UnknownOfTheClip()) return;  // 0x140A6E300
  if (watch.has_ball == 0) {
    const int32_t type = he.LastEventType();
    if (uint32_t(type - 1) <= 2 || type == 16) return;
  }
  he.TargetHeld(watch.target, true);
}

template <typename He>
void CountThoseBehind(He& he, Watch& watch, const Who& who, const Numbers& n) {
  uint8_t behind = 0, counted = 0;
  watch.many_behind = 0;
  constexpr int kTeamSize = 11;
  for (int nth = 0; nth < kTeamSize; ++nth) {
    const uint32_t player = uint32_t(who.side * kTeamSize + nth);
    if (player >= 22 || !he.IsOnThePitch(player)) continue;
    if (he.Flag(nth) - n.flag_from > n.flag_span) continue;
    const float x = he.PlaceOfNumber(nth);
    ++counted;
    const float his = he.XOf(player);
    if (!(x * who.direction - n.level_slack_m > who.direction * his)) ++behind;
  }
  if (behind >= n.enough_behind || (behind >= n.some_behind && !(float(behind) / float(counted) <= n.most_of_them))) watch.many_behind = 1;
}

template <typename He>
void Renew(He& he, Watch& watch, const Numbers& n = kPes) {
  const Who& who = he.who();
  he.Look();
  NoteTheBall(he, watch, who, n);
  if (0 > watch.unknown_18 || watch.frames == 1) watch.unknown_18 = he.UnknownNumberOfTheMatch();
  watch.place = he.Place();
  watch.velocity = he.Velocity();
  watch.facing = he.Facing();
  const float line = he.HalfLength();
  watch.end_one = {uint8_t(int32_t(who.direction)) == 1 ? line : -line, 0, 0};
  const float line_again = he.HalfLength();
  watch.end_other = {uint8_t(int32_t(who.direction)) == 255 ? line_again : -line_again, 0, 0};
  watch.target = he.AnalysisTarget();
  watch.third_of_a_second = int32_t(uint64_t(he.TicksPerSecondAsNumber() * n.a_third + n.rounding));
  NoteTheTarget(he, watch);
  watch.heading = watch.facing;

  if (watch.has_ball == 0) he.TurnTheHeading(watch);

  watch.ball_out_of_reach = 0;
  if (watch.has_ball == 0) {
    const float height = float(he.HeightCm()) / n.card_cm_per_m;
    if (watch.target.y > height) watch.ball_out_of_reach = 1;
    bool goes_away = he.BallByte80() != 0;
    if (!goes_away && he.UnknownOfTheBall()) goes_away = he.BallGoesFartherThanTheTarget(watch.target);
    if (he.BallByte4C() != 0 && !goes_away) watch.ball_out_of_reach = 1;
  }

  watch.free_ahead = 0;
  if (who.direction * he.Place().x > 0) {
    const float back = Wrapped(Wrapped(he.BearingOfTheirs() + 180));
    const float distance = std::sqrt(he.SquaredOfTheirs());
    const float apart = ShortWay(back - Wrapped(who.bearing));
    const float share = !(0 >= apart) ? (!(apart >= n.far_bonus_deg) ? apart / n.far_bonus_deg : 1.0f) : 0;  // an unordered one counts
    const float cone = share * n.cone_more_deg + n.cone_base_deg;
    if (he.NobodyCone(he.Place(), back, distance, cone, n.cone_record)) watch.free_ahead = 1;
  }
  watch.free_behind = 0;
  if (he.NobodyCone(who.point, Wrapped(who.bearing), n.back_cone_m, n.back_cone_deg, n.back_cone_record)) watch.free_behind = 1;

  watch.wide_deep = 0;
  watch.wide_near_area = 0;
  if (who.direction * he.BallNow().x > 0) {
    if (!(watch.target.x * who.direction <= he.BoxLine() - n.line_short_m) && !(std::abs(watch.target.z) <= he.AreaHalfWidth()))
      watch.wide_deep = 1;
    const float along = watch.target.x * who.direction;
    if (he.BoxLine() > along && along > he.HalfLength() * n.area_near_share && std::abs(watch.target.z) > he.AreaHalfWidth() + n.wide_of_area_m)
      watch.wide_near_area = 1;
  }

  CountThoseBehind(he, watch, who, n);

  if (watch.clip_angle_changed != 0 && he.EventSevenIsThere()) watch.clip_angle_changed = 0;
  const float angle = he.ClipAngle();
  if (0 > watch.clip_angle) watch.clip_angle = angle;
  const float apart = ShortWay(Wrapped(angle) - Wrapped(watch.clip_angle));
  if (apart > n.same_deg) {
    watch.clip_angle = angle;
    watch.clip_angle_changed = 1;
  }
}

}  // namespace pes::watch_of_man
