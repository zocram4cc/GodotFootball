// The numbers of "is he coming back from up front", to read and to tune. PES's own. Lengths are metres, angles degrees, times seconds.
// INF: what the number is for is read from how it is used, not known.
#pragma once
#include <cstdint>

namespace pes::goes_back {

struct Numbers {
  float short_of_the_box = 2;      // he is at least this far up: the box line less this
  float run_seconds = 1;           // his run lasts this long
  uint8_t kinds_below = 9;         // of 0x140A580A0
  float against_our_way = 95;      // degrees off the team's heading that he makes for
  float goes_squared = 1.44f;      // m^2 at least
  float ball_short_of_box = 3;     // the ball no further up than this short of the box line
  float ahead_of_ball = 6;         // m he is from the ball along the pitch
  int instruction = 7;             // OPEN

  // 0x140676210, the man of roles 7 and 9.
  float wide_seconds = 4;          // what began for him is at most this old
  float wide_ahead_of_ball = 3;    // m, of 0x140A4C720
  float wide_against_our_way = 125;
};

inline constexpr Numbers kPes{};

}  // namespace pes::goes_back
