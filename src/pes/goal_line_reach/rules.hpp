// Rules that need only their inputs.
#pragma once

namespace pes::goal_line_reach {

// One for a value that is not a number, as PES's jump takes it.
inline float Sign(float v) { return 0.0f > v ? -1.0f : 1.0f; }

// Is the ball on the other side of him, across, than the side of the pitch he stands on?
inline bool Across(float mine_z, float ball_z) { return 0.0f > Sign(ball_z - mine_z) * Sign(mine_z); }

}  // namespace pes::goal_line_reach
