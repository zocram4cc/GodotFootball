// The numbers of the questions who may make a forward run, each PES's own.
#pragma once

namespace pes::counter_may {

struct Numbers {
  // The side (0x1405938A0).
  float line_far_past_ball_m = -12.0f;  // 0x140A4C720: their offside line against the ball
  float line_past_ball_m = -6.0f;       // their line at +0x3C against the ball
  float ball_own_half_m = -15.0f;       // a ball further back than this may hold the side
  float early_s = 4.0f;                 // and only this long (OPEN from when)
  float by_the_line_m = 10.0f;          // this near their goal line the ball must be inside the box's width
  // The man (0x140593430).
  float still_offering_of_second = 2.0f;  // a state-47 man who can be passed to: this many of 0x141E532E0
  float short_of_line_m = 8.0f;
  float short_of_box_m = 3.0f;
  float goal_area_margin_m = 1.5f;
  float asked_ahead_m = 6.5f;           // for 0x140A4E250
  float asked_behind_m = -12.0f;        // for 0x140A4C9A0
  float ball_deeper_m = 3.0f;
  float asked_pace = -0.1f;             // for 0x1405951B0 (OPEN)
  // Which way he moves (0x140593BD0).
  float step_m_s = 0.69444442f;         // 2.5 km/h
  float turned_within_deg = 135.0f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::counter_may
