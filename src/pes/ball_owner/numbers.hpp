// Every number behind the question which team has the ball. The values are PES 2021's; this is the one place to change them. Lengths in metres,
// angles in degrees.
#pragma once
#include <cstdint>

namespace pes::ball_owner {

struct Numbers {
  uint32_t pass_counts_second_over = 6;     // for a sixth of a second a pass belongs to the side that played it
  uint32_t looks_every = 5, looks_from = 2; // ticks: after that PES looks at the race for a loose ball only now and then
  uint32_t early_s = 3;                     // INF: so soon after the start the side that played the ball last has it

  // Is it still open who gets a loose ball?
  struct Race {
    // The man the ball goes to must be so much sooner there than the first of the others:
    float own_part_up_to = -28;       // up the pitch from the middle: behind this line a second,
    float middle_up_to = 22;          // up to this one half a second, farther up nothing is open
    float high_ball = 1.5f;           // a second for a ball above this
    int keeper_s = 2;                 // a goalkeeper so much more

    float under_a_pass_squared = 64;  // the other side's high pass comes down with one of them so near to him: open
    // So is a pass younger than a second that does not run to him or is still away from him.
    float runs_past_him = 35, away_squared = 2.89f;
    float farther_away = 12;          // from a high ball: their man may be so much farther away than he and still make it open
  } race;
};

inline constexpr Numbers kPes;

}  // namespace pes::ball_owner
