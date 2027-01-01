// The numbers of three questions the chance run asks. Each is PES's, read from its program; lengths in metres, angles in degrees.
#pragma once

namespace pes::chance_asked {

struct Numbers {
  // Whether he keeps off the general search (0x14060A4D0).
  float man_behind_target_margin_m = -4.0f;   // of PES's test of 0x140599D90's line against him (0x140A4C720)
  float free_man_pressed_m = 2.0f;            // 0x140A4E250 on the other man (INF: an opponent this near)
  float free_man_angle_deg = 90.0f;           // 0x140A4E720 on him, the way the team faces
  float free_man_reach_m = 6.5f;              // the same
  float looks_away_min_deg = 95.0f;           // the other man's heading off the man
  float man_ahead_of_team_way_max_deg = 24.0f;  // the man off the way the team faces, seen from the other
  float apart_min_m2 = 1024.0f;               // 32 m, squared (0x1404C8EA0)
  float other_ahead_margin_m = 5.0f;          // the other man against him along the pitch
  float other_line_margin_m = -7.5f;          // and against their line
  // The worth of the one-at-a-time kind (0x1406065B0).
  float worth_full = 100.0f;
  float pressure_free = 45.0f;                // 0x1405988F0's answer up to which nothing is taken off
  float pressure_full = 100.0f;               // and from which the whole is kept (INF: the sense of that answer)
  float pressure_cost = 10.0f;
  float across_free_m = 8.0f;                 // across from the ball, him and the place: nothing off up to here
  float across_full_m = 15.0f;
  float run_across_free_m = 4.0f;             // across from him to the place
  float run_across_full_m = 10.0f;
  float across_cost = 5.0f;                   // each of the three
  int forward_positions_from = 7;             // position number from which the next is taken off (OPEN which they are)
  float forward_cost = 3.0f;
  float style_cost = 5.0f;                    // with 0x140A6E340 yes for him (OPEN)

  // The run off a fresh pass (0x140602B20).
  float pass_off_team_way_max_deg = 28.0f;  // the ball seen from the pass's point (0x140A6CBD0, INF), off the way the team faces

  // The run from the middle with the ball out wide (0x140603830).
  float cross_ball_ahead_m = 8.0f;          // of PES's test of the ball against him (0x140A4C720)
  float cross_goal_line_margin_m = 12.0f;   // neither of them nearer the goal line than this
  float cross_ball_across_max_m = 24.0f;
  float cross_way_near_deg = 60.0f;         // 0x140A4FEA0 from the ball: first with this and that reach (INF: an opponent in the way)
  float cross_way_near_reach = 100.0f;
  float cross_way_wide_deg = 90.0f;         // then with these
  float cross_way_wide_reach = 10.0f;
  int32_t state_chance = 0x1E;              // a mate already on a chance run
  int32_t chance_record_taken = 13;         // with this at +0x28C of his record nobody else goes (OPEN)
  float mate_free_deg = 70.0f;              // 0x140A53DA0 on that mate
  float mate_free_reach = 50.0f;
  float far_post_radius_m = 9.0f;           // 0x140A4F720 at the point by their line, on the ball's side at the goal line's distance
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::chance_asked
