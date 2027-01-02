// Whom a safe pass is sent away to, into space (0x142128490): the questions. No address of PES's here.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::carrier_safe_pass {

// Long unpressed with an opponent at his very feet: then it is looked at wherever he stands.
bool IsHemmedAfterLongPeace(uint32_t frames_unpressed, uint32_t ticks_of_the_wait, float nearest_opponent_squared, const SpaceNumbers& n = kSpace);

// Else: far enough from the goal PES measures from (0x140A714C0 by his way of attack; INF his own), and not behind `line` in his own half.
bool IsFarEnoughUp(float from_goal_squared, float forward, float x, float line, const SpaceNumbers& n = kSpace);

bool IsTooFarToSendAway(float squared_distance, const SpaceNumbers& n = kSpace);
bool RunsTheWrongWay(float speed_kmh, float off_attack, const SpaceNumbers& n = kSpace);

struct SentAway {
  float off_attack_from_ball;  // the moved place seen from the ball, against the way of the attack
  int openness;
  float difficulty, from_his_facing;
  float forward, place_x, ball_x;
  float from_ball_squared;
};
bool IsAPlaceToSendHim(const SentAway& s, const SpaceNumbers& n = kSpace);

}  // namespace pes::carrier_safe_pass
