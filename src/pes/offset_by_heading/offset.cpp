#include "offset.hpp"

namespace pes::offset_by_heading {

Point PlaceOffset(Asks& ask, float along, float across, const Point& from, const Numbers& numbers) {
  const float heading = ask.Heading_deg();
  Point offset{};
  offset.x = ask.Part(heading, along);
  offset.y = 0.0f;
  offset.z = ask.Part(heading + numbers.quarter_turn_deg, across);
  ask.Adjust(offset);
  return {offset.x + from.x, from.y + offset.y, from.z + offset.z};
}

}  // namespace pes::offset_by_heading
