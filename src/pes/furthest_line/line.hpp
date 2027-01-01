// PES's rule. Places are metres up the pitch; `direction` (+1 or -1) is the way the asking side attacks. Nothing here knows PES's memory.
#pragma once

namespace pes::furthest_line {

// Of the ball and the first opponent's spot, the one further along `direction`.
float FurtherOfBallAnd(float spot, float ball, float direction);
// Then the second opponent's: the ball if it is beyond both, else the spot if it is beyond the line, else the line.
float WithSecond(float line, float spot, float ball, float direction);

}  // namespace pes::furthest_line
