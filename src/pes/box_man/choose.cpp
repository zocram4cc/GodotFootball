// 0x142134C20.
#include "choose.hpp"

namespace pes::box_man {

uint32_t ChooseMan(Match& match, uint32_t man) {
  const int side = man >= kTeamSize && man < kPlayers;
  const uint8_t forward = match.ForwardByte();
  uint32_t best = kNobody;
  int32_t best_score = 0;
  for (uint32_t number = 0; number < kTeamSize; ++number) {
    const uint32_t player = uint32_t(side) * kTeamSize + number;
    if (!match.IsOnThePitch(player)) continue;
    if (match.StateOf(number) != kNumbers.state_wanted) continue;
    if (match.Distance(man, player) >= kNumbers.most_from_man_m) continue;

    const float half = match.HalfLength();
    const Vec3 goal{match.ForwardByteNow() == 1 ? half : -half, 0.0f, 0.0f};
    const float back = Wrapped(match.Heading() + 180.0f);
    const bool near_goal = match.IsInCone(player, goal, back, kNumbers.cone_deg, kNumbers.cone_m);
    const float room = match.OpponentsMeasure(side ^ 1, player);
    const Vec3 mark{float(int8_t(forward)) * match.PenaltyMark(), 0.0f, 0.0f};
    const float away = match.PlaceMeasure(player, mark);
    if (!near_goal) continue;
    const int32_t score = int32_t(room) - int32_t(away) + kNumbers.score_base;
    if (score <= best_score) continue;
    best_score = score;
    best = player;
  }
  if (best < kPlayers) return best;

  if (uint32_t(match.Fps() * kNumbers.second_look_s) > match.TicksWaited()) return best;
  const Vec3 mark{float(int8_t(forward)) * match.PenaltyMark(), 0.0f, 0.0f};
  for (int rank = 0; rank < kNumbers.second_look_ranks; ++rank) {
    const uint32_t player = match.ManByThePlace(side, mark, uint8_t(rank));
    if (player >= kPlayers || !match.IsOnThePitch(player)) continue;
    if (match.StateOf(player % kTeamSize) == kNumbers.state_wanted) return player;
  }
  return best;
}

}  // namespace pes::box_man
