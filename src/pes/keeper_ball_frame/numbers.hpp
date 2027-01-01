// Every number of the goalkeeper's question about one frame of the ball (0x140584480). The values are PES 2021's. Metres, degrees, km/h.
#pragma once

namespace pes::keeper_ball_frame {

struct Numbers {
  int probe_at_once = 60, probe_else = 58;  // of 0x1406B4580 (OPEN what each asks)
  float coming_back = 150;                  // the ball's move turned so far from the heading
  float at_once_fast_kmh = 55;
  float body_off = 120;
  float lifting = 0.025f;                   // upward speed a tick below this
  float beside_from = 80, beside_to = 100;  // the ball now, seen from him, so far off the heading
  float turned_while_waiting = 40;
  float past_the_goal_side = 30;
  float fast_kmh = 80;
  float nearly_headed = 60;
  int last_frame = 249;
  float towards = 45;                       // the bearing of the attack, of the ball's place
  float body_towards = 60;
  float apart_m = 1;
};

inline constexpr Numbers kPes{};

}  // namespace pes::keeper_ball_frame
