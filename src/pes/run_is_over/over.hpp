// Whether the run of a side's `nth` man is over.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::run_is_over {

inline constexpr uint32_t kPlayersCount = 22;

template <typename He>
bool IsRunOver(He& he, const Numbers& n = kPes) {
  if (!he.IsInPlay()) return true;
  constexpr int kTeamSize = 11;
  if (he.Nth() >= kTeamSize) return true;
  if (he.RunState() != n.running) return true;
  if (he.UnknownStop()) return true;                  // 0x140A53F90
  if (he.GiverOfTheRun() != he.UnknownOfTheSide()) return true;  // 0x140632BC0
  if (he.Kind() == kKindFive && he.TakerOfKindFive() != he.Player()) return true;
  if (!he.IsTheBallOrItsNextHigh(n.ball_high_m) && !he.IsTheBallFast(n.ball_high_m)) {
    const uint32_t expected = he.Expected(), held = he.RecordsMan();
    if (held < kPlayersCount && !(expected < kPlayersCount && expected == held)) return true;
  } else if (he.RecordsMan() < kPlayersCount) {
    return true;
  }
  const int32_t length = he.Length();
  const uint16_t kind = he.Kind();
  if (kind == kKindThree && !he.IsTheRunsOwnTaker()) return false;
  if (he.UnknownEnd(kind)) return true;  // 0x140633350
  if (kind == kKindFive) {
    const uint32_t carrier = he.CarrierOrTheSidesMan();
    if (carrier >= kPlayersCount) return true;
    if (he.SquaredFrom(carrier) >= n.carrier_near_squared_m2) return true;
  }
  const bool marked = he.IsMarked();
  if (he.Receiver() < kPlayersCount && he.Giver() < kPlayersCount) {
    he.TakeThePlaces();
    if (!he.SomebodyHasTheBall() && he.GiverFromTheTarget() > he.ReceiverFromTheTarget()) return true;
    if ((kind == kKindFour || kind == kKindSeven) && !marked) {
      if (!he.UnknownOfTheSideAllows()) {  // 0x140A63950
        float apart = he.BearingFromGiverToHim_LessToReceiver();
        if (std::abs(apart) > 180) apart -= (0 <= apart ? 1.0f : -1.0f) * 360;
        if (n.same_line_deg > std::abs(apart)) return true;
      }
      if (he.OwnFlag() == 0) return true;
    }
  }
  // Unsigned, as PES compares: a length below nothing counts as a long one.
  if (uint32_t(length) > uint32_t(he.TicksPerSecond() * n.patience_s) && he.Receiver() < kPlayersCount && he.UnknownOfReceiver() > n.far_unknown)
    return true;
  return false;
}

}  // namespace pes::run_is_over
