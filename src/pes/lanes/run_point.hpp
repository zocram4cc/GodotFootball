// The point a man runs to from a place of his side's making: the place (given as seen with the side's play towards +x), then a step of a
// length from the numbers on a heading worked out from where he is on the pitch, how old the possession is and where the ball is.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"
#include "pitch_parts.hpp"

namespace pes::lanes {

struct RunNumbers {  // PES's tuning record 187 (0x141E5D4C0), as it lays it out
  uint8_t unknown0[0xC];
  float goal_pull;        // +0x0C percent: how far the heading turns to the own-half goal
  uint8_t unknown10[0x44];
  float flank_turn;       // +0x54 degrees
  float length_factor;    // +0x58
  float open_turn;        // +0x5C degrees
  float quiet_turn;       // +0x60 degrees
  float turn;             // +0x64 degrees
  float length_base;      // +0x68 m
};

inline float WrapOnce(float degrees, const Numbers& n) {  // into [0, 360) by at most one turn
  if (0.0f <= degrees || std::isunordered(0.0f, degrees))
    return degrees < n.full_circle_degrees || std::isunordered(degrees, n.full_circle_degrees) ? degrees : degrees - n.full_circle_degrees;
  return degrees + n.full_circle_degrees;
}

// W answers from PES; see the adapter. `out` is the caller's place, `heading`, `open` and `step` are kept where PES has them.
template <typename W>
void RunPoint(W& w, float* out, bool mirrored, const Numbers& n = kNumbers) {
  const float sign = w.sign();
  const float* seen = w.place_seen();
  out[0] = sign * seen[0], out[1] = sign * seen[1], out[2] = sign * seen[2];
  const Pitch& pitch = w.pitch();
  const float depth = std::fabs(out[0]), from = pitch.area_x - n.run_deep_before_m, to = pitch.area_x + n.run_deep_after_m;
  float deep = 0.0f;
  if (from < depth || std::isunordered(from, depth))
    deep = depth < to || std::isunordered(depth, to) ? (depth - from) / (to - from) : 1.0f;

  float& heading = w.heading();
  heading = n.run_heading_degrees;
  float base = n.run_heading_degrees;
  if (!(0.0f <= out[0] || std::isunordered(0.0f, out[0])) && !(deep <= 0.0f || std::isunordered(deep, 0.0f))) {
    w.bearing_to_goal(out);
    float share = deep * w.numbers().goal_pull;
    share *= heading - n.run_heading_degrees;
    share /= n.percent;
    share += n.run_heading_degrees;
    base = WrapOnce(share, n);
    heading = base;
  }

  float length = w.first_measure();
  const RunNumbers& numbers = w.numbers();
  length = length * numbers.length_factor + numbers.length_base;
  if (w.longer()) length += n.run_longer_m;

  w.step() = 0.0f;
  const float quiet = w.numbers_asked().quiet_turn, turn = w.numbers_asked().turn;
  float degrees;
  const float measure = w.second_measure();
  if (!w.open()) {
    degrees = WrapOnce(turn, n);
  } else {
    float lerp = w.numbers_asked().open_turn - quiet;
    const float percent = measure * n.percent;
    lerp *= percent;
    lerp /= n.percent;
    lerp += quiet;
    degrees = WrapOnce(lerp, n);
    float& open_turn = w.open_turn();
    open_turn = degrees;

    // Towards the man's bearing from the ball, when the ball has been the side's long enough.
    const auto lean = [&](float ball_z) {
      const float* man = w.man_position();  // {x, y, z}
      const float x = man[0] * sign, z = man[2] * sign;
      const float ball_x = w.ball_kept()[0] * sign;
      ball_z *= sign;
      float angle = 0.0f;
      if (!(z == ball_z && x == ball_x)) {
        angle = w.angle_of(x - ball_x, z - ball_z);
        if (0.0f > angle) angle += 6.2831854820251465f;
        angle *= 57.2957763671875f;
      }
      const float off = w.against_heading(angle);
      float share = 0.0f;
      if (n.run_off_from_degrees < off || std::isunordered(n.run_off_from_degrees, off))
        share = off < n.run_off_full_degrees || std::isunordered(off, n.run_off_full_degrees)
                    ? (off - n.run_off_from_degrees) / (n.run_off_full_degrees - n.run_off_from_degrees)
                    : 1.0f;
      const float part = w.against_open_turn(turn) * share;
      degrees = WrapOnce(w.turn_towards(degrees, turn, part), n);
    };

    if (w.kind() == 0) {
      w.keep_ball();
      const float ball_z = w.ball_kept()[2];
      const float across = std::fabs(ball_z);
      if (!(pitch.goal_area_half + n.run_ball_across_m <= across || std::isunordered(pitch.goal_area_half + n.run_ball_across_m, across)) &&
          w.holder() <= n.last_man) {
        if (w.possession_old()) lean(ball_z);
        else degrees = WrapOnce(turn, n);
      }
    } else {
      w.keep_ball();
      const uint32_t holder = w.view_holder();
      if (holder <= n.last_man) {
        const float squared = w.squared_distance_left(holder);
        if (!(n.run_near_m2 <= squared || std::isunordered(n.run_near_m2, squared))) {
          // PES takes the number of the quiet turn where the other way takes the ball's place across.
          if (w.possession_old()) lean(quiet);
          else degrees = WrapOnce(turn, n);
        }
      }
    }
  }

  if (mirrored) degrees = -degrees;
  degrees += base;
  degrees = WrapOnce(degrees, n);
  float& step = w.step();
  step = degrees;
  const float z = out[2];
  if ((0.0f > z) != mirrored) {
    const float limit = pitch.half_width - n.run_inside_m, across = std::fabs(z);
    float share = 0.0f;
    if (n.run_flank_from_m < across || std::isunordered(n.run_flank_from_m, across))
      share = across < limit || std::isunordered(across, limit) ? (across - n.run_flank_from_m) / (limit - n.run_flank_from_m) : 1.0f;
    share *= w.numbers_asked().flank_turn;
    if (mirrored) share = -share;
    step = WrapOnce(degrees + share, n);
  }
  w.move(length);
}

}  // namespace pes::lanes
