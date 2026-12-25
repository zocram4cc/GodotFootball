// Every number behind what the foot does to the ball. The values are PES 2021's; this is the one place to change them. Speeds in km/h where nothing
// else is said, lengths in metres. How far from the middle of the ball he hits it is told in radii of the ball.
#pragma once
#include "../bands.hpp"
#include "../ball_flight/flight.hpp"

namespace pes::kick_contact {

struct Numbers {
  // A ball coming in, off a foot held against it.
  struct Rebound {
    float along = 0.8f;      // of its speed along the foot is left,
    float back = 0.4f;       //   of its speed into the foot comes back,
    float body = 1;          //   of the foot's own speed is added,
    float spin = 0.2f;       //   and of its spin is left
  } rebound;

  // The kick.
  float slip = 2;                      // the foot goes across the ball this many times as fast as the spin it is to give asks for
  float spin_per_slip = 0.5f;          // of the foot's speed across the ball becomes spin
  float spin_most_least = 8;           // turns a second; more only for a kick meant with more,
  float spin_most_over_meant = 1;      //   by so much

  // The most he misses the middle of the ball by.
  struct OffCentre {
    float runs_fast_from = 22;
    // Sideways, by how he runs (stands, runs, runs fast), by his swing (short, middle, long; headers count as short) and by where the ball goes
    // (ahead, across, behind him).
    float sideways[3][3][3] = {{{0.08f, 0.1f, 0.16f}, {0.08f, 0.12f, 0.19f}, {0.08f, 0.14f, 0.22f}},
                               {{0.08f, 0.1f, 0.18f}, {0.09f, 0.12f, 0.21f}, {0.1f, 0.14f, 0.24f}},
                               {{0.08f, 0.1f, 0.18f}, {0.1f, 0.15f, 0.22f}, {0.12f, 0.16f, 0.26f}}};
    // In height, `on_the_ground` and `in_the_air` more for a ball in the air.
    struct Height {
      float on_the_ground, in_the_air;
    };
    Height ahead = {0.05f, 0.03f}, across = {0.06f, 0.04f};
    Height behind[3] = {{0.08f, 0.05f}, {0.11f, 0.06f}, {0.13f, 0.08f}};  // by his swing
    Band in_the_air = {2 * ball_flight::kBallRadius_m, 4 * ball_flight::kBallRadius_m};  // the ball's hop
    Band ball_fast = {15, 45};
    float for_fast_ball = 0.8f;        // so much more, all of it for a fast ball
    Band high_band = {1, 4};           // of kick::Choice::height_band
    float for_high_ball = 0.4f;
  } off_centre;
};
inline constexpr Numbers kPes;

}  // namespace pes::kick_contact
