#include "lane.hpp"

#include <cmath>

namespace pes::own_lane {

bool IsInHisLane(float place, float direction, float spot, const Numbers& numbers) { return numbers.lane > float(std::abs(double(place - direction * spot))); }

}  // namespace pes::own_lane
