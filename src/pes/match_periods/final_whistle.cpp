#include "final_whistle.hpp"

#include <cmath>
#include <cstdlib>

#include "numbers.hpp"

namespace pes::match_periods {
namespace {

using match_steps::Reason;
using restart::Restart;
constexpr const WhistleNumbers& n = kWhistle;

float Third(const Moment& now) { return now.half_length / 3; }
float UpThePitch(const Moment& now, const restart::Spot& spot) { return float(now.forward) * spot.x; }
// The negated comparisons here and below send a NaN PES's way.
bool IsInABox(const Moment& now) { return !(std::abs(now.ball.x) < now.box_line) && !(std::abs(now.ball.z) > now.box_half_width); }
bool MovesTowardsTheCentre(const Moment& now) { return now.ball.x < 0 ? !(now.ball_moves_x < 0) : now.ball_moves_x < 0; }
bool IsPlayer(int player) { return player >= 0 && player < 22; }
bool IsDuel(const Touch& touch) { return touch.kind >= n.first_duel_kind && touch.kind <= n.last_duel_kind; }

// A side builds up from the back.
bool PlaysOutOfItsHalf(const Moment& now) {
  return now.side_has_ball && now.last.frames_ago > now.frames_per_second && UpThePitch(now, now.ball) < 0 && !IsInABox(now) && MovesTowardsTheCentre(now) &&
         now.unknown_11A0 > n.after_restart_s * now.frames_per_second;
}

// The side has not come into the last third for a while.
bool IsNoAttack(const Moment& now, int32_t& frames_away) {
  if (frames_away != 0 && (frames_away < 0) != (now.forward < 0)) {
    frames_away = 0;
    return false;
  }
  if (!(UpThePitch(now, now.ball) < Third(now))) return false;
  if (PlaysOutOfItsHalf(now)) return true;
  frames_away += now.forward;
  return std::abs(frames_away) > int(n.no_attack_s * now.frames_per_second);
}

// The ball crosses the line of the side's own third, one way or the other.
bool CrossesOwnThird(const Moment& now) {
  const float line = -Third(now), before = UpThePitch(now, now.ball_before), at = UpThePitch(now, now.ball);
  return (before < line && at >= line) || (before > line && at <= line);
}

// A long ball away from a goal that takes a while to come down.
bool IsClearance(const Moment& now) {
  const float home = now.first_at_ball[0], away = now.first_at_ball[1], first = !(away > home) ? away : home;
  if (!(first > float(now.frames_per_second) * n.clearance_flies_s) || now.last.frames_ago <= now.frames_per_second) return false;
  if (IsInABox(now) || !MovesTowardsTheCentre(now) || !(first < n.clearance_flies_at_most_frames)) return false;
  const int first_side = !(away > home);
  return std::abs(now.ball_then.x) < now.half_length && first_side == now.last.side &&
         std::abs(home - away) < float(now.frames_per_second) * n.clearance_is_fought_for_s && UpThePitch(now, now.ball_then) < now.box_line - n.before_the_box_m;
}

// Two opponents touched it one after the other in the middle of the pitch.
bool IsLostInMidfield(const Moment& now) {
  if (!(std::abs(now.ball.x) < Third(now)) || !IsPlayer(now.last.player) || !IsPlayer(now.before_last.player)) return false;
  if ((now.last.player > 10) == (now.before_last.player > 10) || IsDuel(now.last)) return false;
  return IsDuel(now.before_last) || now.last.frames_ago > n.lost_for_frames;
}

// The ball is out: he waits for a corner, but not for a throw-in far from the goal, and never for a goal kick.
bool IsRestartNotWorthIt(const Moment& now, uint32_t since_time_up) {
  switch (now.next) {
    case Restart::kGoalKick: return true;
    case Restart::kThrowIn:
      return now.next_forward * now.next_spot_x < now.box_line - n.throw_in_before_the_box_m || since_time_up > n.throw_in_s * now.frames_per_second;
    case Restart::kCorner: return since_time_up > n.corner_s * now.frames_per_second;
    default: return false;
  }
}

// Counts how long nothing comes of it, wherever the ball is.
bool IsNothingGoingOn(const Moment& now, uint32_t& unplayed) {
  if (now.next == Restart::kNone) {
    if (now.holder_forward) {
      const bool moves = std::sqrt(now.ball_moves_z * now.ball_moves_z + now.ball_moves_x * now.ball_moves_x) != 0;
      const bool is_attack = moves && !(float(now.holder_forward) * now.ball.x < 0) && now.frames_since_kick < n.attack_s * now.frames_per_second;
      unplayed = is_attack ? 0 : unplayed + 1;
    } else {
      // PES counts a loose ball in a box twice.
      if (std::abs(now.ball.x) >= now.box_line && std::abs(now.ball.z) <= now.box_half_width) ++unplayed;
      const bool is_on_its_way = now.last.kind >= n.first_kick_kind && now.last.kind <= n.last_kick_kind;
      if (!is_on_its_way) unplayed = now.ball.y < n.high_ball_m ? unplayed + 1 : 0;
    }
  }
  return unplayed > n.nothing_s * now.frames_per_second;
}

}  // namespace

bool IsMomentToEnd(const Moment& now, Waiting& waiting) {
  if (++waiting.since_time_up > n.at_the_latest_s * now.frames_per_second) return true;
  if (IsNoAttack(now, waiting.away_from_goal)) return true;
  if (now.next == Restart::kNone) {
    if (now.before_last.unknown_1C || CrossesOwnThird(now) || IsClearance(now) || IsLostInMidfield(now)) return true;
  } else if (now.next_reason == Reason::kBallOut && IsRestartNotWorthIt(now, waiting.since_time_up)) {
    return true;
  }
  const bool is_chance = UpThePitch(now, now.ball) > Third(now) && std::abs(now.ball.z) < now.box_half_width;
  return !is_chance && IsNothingGoingOn(now, waiting.unplayed);
}

}  // namespace pes::match_periods
