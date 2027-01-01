#pragma once

#include <cstdint>

namespace pes::small_list {

struct Numbers {
  int inline_capacity = 128;  // entries the list holds in itself before it spills into a growing one
};

}  // namespace pes::small_list
