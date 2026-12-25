#include "avoidance.hpp"

#include <cmath>

namespace pes::avoidance {

Room RoomWithTheBall(GivesWay gives_way, const Settings& settings, const Numbers& numbers) {
  const float set = gives_way == GivesWay::kWhileKeeperHolds ? settings.dist_defence : 0;
  if (std::abs(set) < numbers.nothing) return {numbers.usual_room, numbers.usual_core};
  return {set, 0};
}

Room RoomWithoutTheBall(GoesForIt how, const Settings& settings, const Numbers& numbers) {
  switch (how) {
    case GoesForIt::kPlaysIt: return {settings.dist, settings.dist_inner};
    case GoesForIt::kTowardsALooseBall: return {settings.dist_short, numbers.core_of_a_receiver};
    case GoesForIt::kAtTheOpponent: break;
  }
  return {numbers.room_of_a_worker, 0};
}

}  // namespace pes::avoidance
