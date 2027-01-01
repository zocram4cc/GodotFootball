#include "point.hpp"

namespace pes::cover_point {

float Pull(float metres, const Numbers& n) {
  if (n.all_carrier >= metres) return 1;
  return metres >= n.no_carrier ? 0.0f : (metres - n.no_carrier) / (n.all_carrier - n.no_carrier);
}

float Towards(float from, float to, float pull) { return (to - from) * (pull * 100) / 100 + from; }

}  // namespace pes::cover_point
