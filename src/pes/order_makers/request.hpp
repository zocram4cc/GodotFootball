// What the five hand their maker: a place, one number and two bytes.
#pragma once
#include <cstdint>

namespace pes::order_makers {

struct Request {
  float x, y, z;
  float number;
  uint8_t first, second;
};

}  // namespace pes::order_makers
