// The numbers of what the keeper does with his hands to a ball coming. PES's own values. Lengths metres, angles degrees, speeds km/h, times seconds.
#pragma once

namespace pes::keeper_hands {

struct Numbers {
  int last_frame = 249;            // the ball is looked ahead no further
  float far = 20;                  // from the spot of the latest event: a full share at this
  float far_gain = 20, far_base = 70, catch_base = 60;  // the catching limit: base + (base far + gain * share - base) * ability
  float straight = 5;              // the ball's course off the analysis' bearing to him: less, and reachable, may catch harder ones
  float reach_share = 0.9f;        // of the ability 0x31 in metres
  float long_way = 30, long_turned = 12, long_bonus = 1.2f, turned = 8, bonus = 1.1f;
  float moving = 2;                // km/h: faster he may be running away from it
  float across_from = 70, across_to = 110;  // his run off the way he faces
  float away = 155;                // and off the bearing to the ball
  float soonest = 0.25f, latest = 0.5f;     // of a second: how soon after the event he can act, by ability
  float setting_share_num = 2, setting_share_den = 3;  // of the setting's +0x20, seconds
  int setting = 0x2F;              // 0x141E5CA20 (OPEN)
  float punch_base = 80, punch_gain = 30;  // the punching limit: base + gain * ability
};

}  // namespace pes::keeper_hands
