// What the search for a chance run's spot tests, one rule each. Angles in degrees, lengths in metres; x along the pitch, z across.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::chance_main {

// 0 to 360, for an angle no further than one turn outside it.
float Wrapped(float deg);
// The smaller angle between two headings.
float TurnBetween(float from_deg, float to_deg);

struct Zones {
  int from, to;  // empty when from > to
};
// The window round `zone`: eight each way, ten towards the side `wing` says (+1 up, -1 down, 0 neither), never wider than `most`.
Zones Window(uint8_t zone, int wing, uint8_t most);

// The share of an opponent's radius that counts, by how far his heading is off the team's.
float OpponentRadius(float off_heading_deg);
// An opponent at (dx, dz) from the spot blocks it for a runner `to_spot_m` away from it.
bool Blocks(float dx, float dz, float to_spot_m, float radius_m);

// 0 at from, 1 at to; used for "how far forward is the ball".
float BallForward(float ball_forward_m, float pitch_figure_m);

// What a partner further out earns the spot, on top of the score.
uint16_t PartnerBonus(float spot_z, float partner_z, float ball_z, float half_width_m);
// How good the direction from the runner to the spot is, 0 to 1, by its turn away from the best angle.
float BearingShare(float off_best_deg);
// The score after the two cuts for a spot on the wrong side of the ball.
uint16_t WrongSide(uint16_t score, float ball_z, float spot_z, float within_m);
// The score less the cut for a spot far across, away from the ball, with the ball well forward.
uint16_t FarAcross(uint16_t score, float ball_forward_m, float pitch_figure_m, float ball_z, float spot_z);

}  // namespace pes::chance_main
