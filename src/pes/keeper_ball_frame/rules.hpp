// The goalkeeper and one frame of the ball's way (0x140584480): the questions. No address of PES's here.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::keeper_ball_frame {

// What the caller keeps about him between frames (its fields are PES's; what they count is OPEN).
struct Kept {
  int32_t kind;      // +0x00: 0, 1, 2 or 4
  int32_t frames;    // +0x04
  uint8_t unknown_08[8];
  int32_t word_10;   // +0x10
  uint8_t unknown_14[4];
  int16_t word_18, word_1A, word_1C;
  uint8_t unknown_1E[0x54 - 0x1E];
  uint8_t flag_54;
};

inline float Side(float turn) { return 0.0f > turn ? -1.0f : 1.0f; }

// The first probe was passed: is the frame nevertheless not to be taken at once?
struct AtOnce {
  float ball_move_off_heading, ball_kmh, body_off_own_goal;
};
inline bool IsHardBallComingBack(const Kept& k, const AtOnce& a, const Numbers& n = kPes) {
  if (k.word_18 > 0 || k.word_1C < 2 || !(a.ball_move_off_heading > n.coming_back)) return false;
  return a.ball_kmh > n.at_once_fast_kmh || a.body_off_own_goal > n.body_off;
}
inline bool MayBeLifting(const Kept& k, const AtOnce& a, const Numbers& n = kPes) {
  return k.word_18 <= 0 && k.word_1C == 0 && uint16_t(k.word_1A - 2) <= 2 && a.ball_move_off_heading > n.coming_back &&
         a.body_off_own_goal > n.body_off;
}

// The ball now is beside the heading, and at the frame asked it is on the other side.
inline bool CrossesBesideHim(float now_off_heading, float then_off_heading, float now_size, const Numbers& n = kPes) {
  if (!(now_size > n.beside_from) || !(n.beside_to > now_size)) return false;
  return Side(then_off_heading) * Side(now_off_heading) > 0.0f;
}

// The ball is on the same side of the attack's bearing as the post picked.
struct Posts {
  float post_off_attack, ball_off_attack;
};
inline bool IsWideOfThePost(const Posts& p, float ball_kmh, float turn_to_ball, const Numbers& n = kPes) {
  const float post = p.post_off_attack < 0 ? -p.post_off_attack : p.post_off_attack;
  const float ball = p.ball_off_attack < 0 ? -p.ball_off_attack : p.ball_off_attack;
  return ball_kmh > n.fast_kmh && post > ball + n.past_the_goal_side && n.nearly_headed > turn_to_ball;
}
inline bool IsOutsideThePost(const Posts& p) {
  const float post = p.post_off_attack < 0 ? -p.post_off_attack : p.post_off_attack;
  const float ball = p.ball_off_attack < 0 ? -p.ball_off_attack : p.ball_off_attack;
  return ball > post;
}

}  // namespace pes::keeper_ball_frame
