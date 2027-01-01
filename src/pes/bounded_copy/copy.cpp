#include "copy.hpp"

#include <iterator>

namespace pes::bounded_copy {

void TakeWhatIsInRange(uint8_t* to, const uint8_t* from) {
  for (unsigned i = 0; i < std::size(kMost); ++i) {
    const uint8_t value = from[i];
    if (value <= kMost[i]) to[i] = value;
  }
}

}  // namespace pes::bounded_copy
