#pragma once
#include <cstdint>

namespace pes::tagged_spot {

struct Numbers {
  // The first word of a record, PES's numbers; OPEN what each is used for.
  int32_t kind_paced = 0, kind_full = 2, kind_empty = 3;
  int records = 13;  // of the object that holds them
};

}  // namespace pes::tagged_spot
