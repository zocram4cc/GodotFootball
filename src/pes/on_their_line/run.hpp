// PES's rules. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::on_their_line {

float Wrapped(float degrees);  // into 0 to 360, one turn at most
// How far one direction lies off another, 0 to 180.
float Off(float from, float to);
struct Lanes {
  unsigned char first = 0, last = 0;
};
Lanes LanesFor(unsigned char own, bool ball_is_below, const Numbers& numbers = kPes);
// Is a place better than the best so far.
bool IsBetter(float off, int rank, float best_off, int best_rank, const Numbers& numbers = kPes);

}  // namespace pes::on_their_line
