// Who gets on the end of a cross: PES's rules. No luck in them. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::cross_receiver {

// Across the pitch: does the other man leave nothing for me to do beside him. `ball` is the ball's place across. `one_of_the_four`: he is one
// of the men PES was handed, not one from the side's list.
bool TakesMyPlace(float mine, float his, float ball, bool one_of_the_four, const Numbers& numbers = kPes);

// The ball is out on a wing, level with the box or a little before it: wider than the goal area, not far outside the box.
bool IsACrossingPlace(float across, float up, float goal_area_half_width, float box_line, float box_half_width, const Numbers& numbers = kPes);
// For a man whose spot is near the middle: it is on the ball's side.
bool SpotSuits(float spot_across, float ball_across, const Numbers& numbers = kPes);

// How wide the ball must be for a cross: the box's width at the box line, wider the nearer the goal line.
float WideEnough(float up, float half_length, float box_line, float box_half_width, float field_8);

}  // namespace pes::cross_receiver
