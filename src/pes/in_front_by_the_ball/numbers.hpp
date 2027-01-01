// Every number of the test 0x1405948D0. The values are PES 2021's. Metres.
#pragma once

namespace pes::in_front_by_the_ball {

struct Numbers {
  int answer_asked = 0x3CC;   // of 0x140A62D90 about him (OPEN what it names)
  int word_asked = 2;         // of his own word of the team (+0x8828, OPEN)
  float short_of_the_box_line = 5;
  float ball_squared = 64;    // 8 m
};

inline constexpr Numbers kPes{};

}  // namespace pes::in_front_by_the_ball
