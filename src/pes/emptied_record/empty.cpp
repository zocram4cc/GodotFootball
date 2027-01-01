#include "empty.hpp"

#include <initializer_list>

namespace pes::emptied_record {

void Empty(Asks& ask, const Numbers& numbers) {
  ask.Zero(0x10, 32);
  ask.Zero(0x30, 4);
  ask.Zero(0x3C, 4);
  for (uint64_t at : {0x44, 0x50, 0x58, 0x64, 0x6C, 0x74}) ask.Zero(at, 8);
  for (int pair = 0; pair < numbers.pairs; ++pair) ask.Zero(0x7C + numbers.pair_bytes * pair, numbers.pair_bytes);
  ask.BuildArray(0x94);
  ask.BuildArray(0x9C);
  ask.Zero(0xA8, 8);
  ask.Zero(0xB0, 4);
}

}  // namespace pes::emptied_record
