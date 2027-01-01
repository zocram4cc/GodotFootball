#include "at_restart.hpp"

#include <cmath>

namespace pes::marking_needs {

namespace {

constexpr uint32_t kTeam = 11;

bool Give(marking::Marking& marking, uint32_t his_place, uint32_t man_place) {
  marking.marked_by[his_place] = int32_t(man_place);
  marking.marks[man_place] = int32_t(his_place);
  marking.available[man_place] = 0;
  return true;
}

void List(marking::Marking& marking, uint32_t his_place, uint8_t& count) {
  if (count < kTeam) marking.to_mark[count] = int32_t(his_place);
  ++count;
}

// The nearest man to him who is fit, no keeper and (where asked) not busy with 0x6D.
bool NearestTakesHim(RestartQuestions& q, marking::Marking& marking, bool skip_6d) {
  for (int rank = 0; rank < int(kTeam); ++rank) {
    const uint32_t man = q.NearHim(rank);
    const uint32_t place = man < 22 ? man % kTeam : 0;
    if (q.Unfit(man) || q.PlaceKind(place) == 0) continue;
    if (skip_6d && q.Does6D(place)) continue;
    return Give(marking, q.HisPlace(), place);
  }
  return false;
}

}  // namespace

bool SettledAtRestart(RestartQuestions& q, const Numbers& n, marking::Marking& marking, int32_t restart, uint8_t& count) {
  const uint32_t his = q.HisPlace();
  const Body ahead = q.Ahead();
  const uint32_t before = marking.marker_before[his];
  if (q.ManGivenAtOnce(before) && NearestTakesHim(q, marking, true)) return true;

  if (restart == 3) {
    if (q.Asks62180()) return false;
    const float reach = q.Reach(), line = q.BoxLine();
    if (!(reach > q.DistanceToSpot()) && !(q.Forward() * q.HisX() > line - n.short_of_line_m)) return false;
    uint32_t man;
    if (!q.NearestForwardTakesHim(man)) return false;
    marking.marked_by[his] = int32_t(man);
    if (int32_t(man) <= 10) marking.marks[man] = int32_t(his);
    marking.available[man] = 0;
    return true;
  }
  if (restart != 4 && restart != 5) return false;

  const float way = q.Forward(), extra = before <= 21 ? n.marked_before_extra_m : 0.0f;
  const bool in_area = extra + q.BoxHalfWidth() > std::fabs(ahead.z) && -(ahead.x * way) > q.BoxLine() - extra;
  if (in_area) {
    if (q.InSlots() && !q.Asks52A350(before <= 21) && q.MatchPlayIs3() && NearestTakesHim(q, marking, true)) return true;
    List(marking, his, count);
    if (q.Asks52F370())
      marking.set_piece_men |= uint16_t(1u << his);
    else
      marking.set_piece_bits |= int32_t(1u << his);
    return true;
  }
  if (restart == 5) {
    const float on = ahead.x * way;
    if (on > way * q.SpotX() + way && on > 0.0f) return true;
    if (q.InSlots() && !q.Asks52A350(before <= 21) && q.MatchPlayIs3() && NearestTakesHim(q, marking, false)) return true;
  } else if (q.Asks14()) {
    List(marking, his, count);
    if (q.Asks52F370())
      marking.set_piece_men |= uint16_t(1u << his);
    else
      marking.set_piece_bits |= int32_t(1u << his);
    return true;
  }
  if (q.Asks52F370()) {
    List(marking, his, count);
    marking.set_piece_men |= uint16_t(1u << his);
    return true;
  }
  const float x = q.SpotX() - ahead.x, z = q.SpotZ() - ahead.z;
  if (!((restart == 4 ? n.near_spot_4_m2 : n.near_spot_5_m2) > z * z + x * x)) return false;
  List(marking, his, count);
  marking.set_piece_bits |= int32_t(1u << his);
  return true;
}

}  // namespace pes::marking_needs
