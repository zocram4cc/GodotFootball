// 0x14212E970: room for the move, and no opponent near its end.
#include <cmath>

#include "move_clear.hpp"

namespace pes::move_path {
namespace {

constexpr float kFast_kmh = 15;           // faster than this, and in a state ranked 3 or more, he may not turn much
constexpr int kFastStateRank = 3;
constexpr float kFastTurn_deg = 30;
constexpr float kSoon_s = 0.5f;           // the plan's moment must be this near
constexpr float kLeastReach_m = 15;       // the reach looked at: the second leg, at least this
constexpr float kRoomFactor = 1.2000000476837158f;

}  // namespace

bool MoveSixIsClear(Clear& match, float course, uint32_t left_out) {
  if (match.HisSpeed() > kFast_kmh && match.StateRank() >= kFastStateRank &&
      std::fabs(match.Turn(match.HisCourse(), course)) > kFastTurn_deg)
    return false;
  if (!match.NeedNotBeSoon() && match.TicksAhead() > uint32_t(match.FramesPerSecond() * 0.5f + 0.5f)) return false;
  const Path path = match.PathOfMoveSix(course);
  const float leg = match.Distance(path.first, path.second);
  const float reach = (kLeastReach_m > leg ? kLeastReach_m : leg) * kRoomFactor;
  if (reach > match.RoomFrom(path.first, course)) return false;
  // PES also lays a point `reach` beyond the first one and never reads it.
  for (uint32_t at = 0; at < 11; ++at) {
    const uint32_t other = match.OtherSideBase() + at;
    if (other == left_out || other >= 22 || !match.IsOnThePitch(other)) continue;
    if (reach > match.Distance(path.second, match.PlaceIn(other, match.TicksAhead()))) return false;
  }
  return true;
}

}  // namespace pes::move_path
