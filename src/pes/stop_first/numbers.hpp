// Numbers of the rules, each with unit and meaning.
#pragma once
namespace pes::stop_first {

struct Numbers {
  // A pass goes to him (0x1405A7D10)
  float giver_near_squared = 324;      // m^2: how near the ball he is for the giver's look to count
  float giver_faces_him_deg = 45;      // degrees: how far the giver may be turned from him then
  float kick_towards_deg = 25;         // degrees: how near the kick's direction a man counts as meant
  float kick_reach_squared = 400;      // m^2: and how near the giver
  // A pass went short behind him (0x140692810)
  float pass_far_squared = 400;  // m^2: from the ball to where the pass ends
  // Another runs that depth (0x14068BD90)
  float same_depth_m = 10;             // metres across (z): two places this close are one run
  float walking_kmh_in_m_s = 0.6944444f;  // 2.5 km/h: PES's measure of a man who only stands, for his velocity
  float beyond_margin_m = -4;  // what 0x140A4C9A0 is asked with
  float ticks_of_the_run = 22.5f;      // INF: with the two below, 100 / (fps * 22.5) * 0.8 metres a tick
  float run_metres = 100;
  float run_share = 0.8f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::stop_first
