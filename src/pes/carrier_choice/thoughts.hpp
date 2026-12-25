// Where PES keeps what the man on the ball could do now: a list in order, and an answer for each kind.
#pragma once
#include <cstddef>
#include <cstdint>

#include "choice.hpp"

namespace pes::carrier_choice {

struct Answer {
  Act act;
  int32_t unknown_04, receiver;  // a dribble keeps here how good it is
  float direction;
  uint8_t unknown_10[0x0C];
};
static_assert(sizeof(Answer) == 28);

struct Thoughts {
  uint32_t count;
  int32_t kind[kNothing];
  int8_t place[kNothing];  // of each kind in the list, below 0: not in it
  uint8_t unknown_81[3];
  Answer answer[kNothing];
};
static_assert(offsetof(Thoughts, place) == 0x68 && offsetof(Thoughts, answer) == 0x84);

}  // namespace pes::carrier_choice
