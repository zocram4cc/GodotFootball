// Does 0x14063CD90 find none of the other side's men (0x14063DC10)? It is handed an empty list and the answer is whether the list stays empty.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::none_of_theirs {

struct Found {
  int32_t man;
  float value;
};

struct List {
  int32_t first, count;
  Found entries[Numbers::kEntries];
};

class Search {
 public:
  virtual void Fill(List& list) = 0;  // 0x14063CD90
};

bool FindsNone(Search& search, const Numbers& numbers);

}  // namespace pes::none_of_theirs
