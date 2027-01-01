// How many ticks pass before a man takes part again, by 0x140594A10's reckoning: a base by how far he is from the ball, and on top of it
// what his action, his running and the side in possession add. The answer is the low byte of that count.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::lanes {

// W answers from PES. ticks_per_second() (a float); ball_distance_squared(man); the man's record: action() (its byte, signed),
// in_first_kind(action), in_second_kind(action), ticks_left() (record +0x1C less +0x1A, 0 if below), ticks_to_mark() (+0x24 less +0x1A,
// 0 if below), flag_of_record(); has_ball(man), state(man), ticks_of_state(man), turn_degrees(man) (from his facing to where his action
// heads), squared_to_target(man), target_speed() and pace_of_ball() for a turned man; is_named(man) (the ball's receiver or the like, OPEN),
// ball_speed_mps(), man_speed_ahead_kmh(man), event_tick() and play_tick() (the tick the play's record began).
template <typename W>
uint8_t ReactionTicks(W& w, uint32_t man, const Numbers& n = kNumbers) {
  w.ticks_per_second();  // asked and not used
  const float squared = w.ball_distance_squared(man);
  float seconds = n.reaction_near_s;
  if (n.near_m2 <= squared || std::isunordered(n.near_m2, squared))
    seconds = n.far_m2 <= squared || std::isunordered(n.far_m2, squared) ? n.reaction_far_s : n.reaction_middle_s;
  const uint32_t by_distance = uint32_t(uint64_t(w.ticks_per_second() * seconds + 0.5f));
  const uint32_t always = uint32_t(uint64_t(w.ticks_per_second() * n.reaction_extra_s + 0.5f));
  uint32_t wait = uint8_t(by_distance + always);
  if (man > n.last_man) return uint8_t(wait);

  w.read_record(man);
  const int action = w.action();
  if (w.in_first_kind(action) || w.in_second_kind(action)) return uint8_t(w.ticks_left());
  if (action == n.action_counted) return uint8_t(wait + w.ticks_left());
  w.read_motion(man);

  // What a side's own receiver gains from a ball played well ahead of him.
  float late_share = 0.0f;
  const auto receiver_part = [&] {
    if (!w.is_receiver(man)) return;
    const int32_t play_tick = w.play_tick();
    const float ball_kmh = w.ball_speed_mps() * n.km_h_per_mps;
    if (!(ball_kmh > n.moving_ball_km_h)) return;
    const float ahead = ball_kmh - w.man_speed_ahead_kmh(man);
    if (n.speed_gap_km_h < ahead || std::isunordered(n.speed_gap_km_h, ahead))
      late_share = ahead < n.speed_gap_full_km_h || std::isunordered(ahead, n.speed_gap_full_km_h)
                       ? (ahead - n.speed_gap_km_h) / (n.speed_gap_full_km_h - n.speed_gap_km_h)
                       : 1.0f;
    const uint32_t base = uint32_t(uint64_t(w.ticks_per_second() * n.reaction_extra_s + 0.5f));
    const int32_t since = w.ticks_since_event(play_tick);
    const uint32_t more = uint32_t(uint64_t(w.ticks_per_second() * n.late_extra_s + 0.5f));
    const int32_t allowed = int32_t(uint32_t(int64_t(float(more) * late_share + float(base))));
    const int32_t gone = int32_t(uint32_t(int64_t(std::fabs(float(since)))));
    if (gone < allowed) wait += uint32_t(allowed - gone);
  };

  if (action != n.action_turning) {
    if (w.has_ball(man)) {
      if (action == n.action_with_ball && !w.flag_of_record()) wait += w.ticks_to_mark();
    } else {
      const int state = w.state(man);
      if (state == n.state_timed_a || (w.state_again(man) == n.state_timed_b)) {
        float left = w.ticks_of_state(man);
        const float most = float(uint64_t(w.ticks_per_second() * n.state_most_s + 0.5f));
        if (!(left > most)) left = 0.0f > left ? 0.0f : left;
        else left = most;
        if (action == n.action_with_ball) wait += w.ticks_left();
        left += float(uint64_t(w.ticks_per_second() * n.reaction_extra_s + 0.5f));
        const uint32_t least = uint32_t(uint64_t(left));
        if (wait < least) wait = least;
      } else {
        wait += uint32_t(uint64_t(w.ticks_per_second() * n.state_other_s + 0.5f));
      }
    }
    receiver_part();
    return uint8_t(wait);
  }

  float turn = w.turn_degrees(man);
  if (std::fabs(turn) > 180.0f) turn -= (0.0f <= turn ? 1.0f : -1.0f) * 360.0f;
  if (std::fabs(turn) > n.turned_away_degrees) return uint8_t(wait + wait);
  const float to_go = w.squared_distance_left(man);
  if (to_go > n.turn_far_m2) {
    const float pace = w.per_second(n.meeting_speed);
    const float* ball_speed = w.ball_velocity();
    const float length = std::sqrt(to_go) - n.meeting_short_m;
    const float x = ball_speed[0], z = ball_speed[2];
    const float closing = std::sqrt(z * z + x * x) * n.ball_share / float(w.whole_ticks_per_second());
    const float frames = length / (pace - closing);
    if (frames > 0.0f) wait += uint32_t(uint64_t(frames));
  }
  receiver_part();
  return uint8_t(wait);
}

}  // namespace pes::lanes
