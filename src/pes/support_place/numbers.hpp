// Every number of support_place, with its unit and meaning. All are PES's own.
#pragma once

namespace pes::support_place {

struct Numbers {
  // Which way a man counts as looking.
  float turn_that_counts_degrees = 10;  // between his wanted heading and his body's; less is no turn
  float part_of_the_turn_before_it_counts = 0.25f;  // of the move's frames

  // Where an opponent counts as standing.
  float opponent_seen_ahead_seconds = 0.35f;

  // A wish about support is dropped while the ball is high.
  float ball_too_high_metres = 1.5f;
};
inline constexpr Numbers kNumbers{};

// PES's map of the pitch: layers of kMapColumns by kMapRows values, one layer for each man and some more.
inline constexpr int kMapColumns = 70, kMapRows = 45, kMapLayers = 37;

}  // namespace pes::support_place
