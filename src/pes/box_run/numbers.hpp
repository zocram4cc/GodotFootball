// Numbers of the rule, each with unit and meaning.
#pragma once
namespace pes::box_run {

struct Numbers {
  float wider_than_box_m = 2;        // metres across past the box's side, at most
  int places_kind = 10;              // INF: what 0x140A63950 is asked
  float off_planned_place_m = 2;     // metres across from his planned place, then
  float mate_beyond_margin_m = -4.5f;  // what 0x140A4C9A0 is asked of a team-mate
  float mate_near_across_m = 12;     // metres across: a team-mate on the same side this near takes the run
  float walking_m_s = 0.6944444f;    // 2.5 km/h: PES's measure of a man who only stands
  int looks_ahead = 5;               // points of his run looked at: 1 s and then every half second
  float opponent_margin_m = 2;       // what 0x140A4C720 is asked of the nearest opponent
  float there_already_squared = 1;   // m^2: the point is where he stands
  float opponent_lane_m = 5;         // metres across from the point the opponent is taken to go
  float aim_off_deg = 30;            // degrees: how far off the line to him the other man may be going
  float aim_off_flagged_deg = 60;    // the same with the flag of 0x140615180
  float standing_rank = 3;           // INF: 0x140A58320 under this asks for his speed too
  float slow_m_per_hour = 14000;     // metres an hour: slower is slow
  float behind_along_m = 1.5f;       // metres along from him
  float beside_across_m = 8.5f;      // metres across from him
  float heading_to_him_deg = 35;     // degrees: off his side's attack to the line between them
  float heading_of_his_aim_deg = 30;  // degrees: off it to where the other goes
  float too_close_squared = 56.25f;  // m^2
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::box_run
