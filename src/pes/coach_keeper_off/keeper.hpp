// The computer coach when his goalkeeper is sent off (PES's conditions). No address of PES's here.
#pragma once

namespace pes::coach_keeper_off {

inline constexpr int kGoalkeeper = 0;  // the side's role of the place

// `Bench` answers about the stoppage and the man who fouled.
template <class Bench>
void BringAKeeper(Bench& bench) {
  if (!bench.MayAct() || !bench.IsStoppedForAFoul()) return;
  if (!bench.OfOurSideFouled()) return;
  const int card = bench.CardShown();
  if (card != 3 && card != 4) return;  // the two that send a man off (INF)
  if (card == 3 && bench.HisValue() < 2) return;  // OPEN what 0x1414DAB90 gives; card 4 is not asked
  if (bench.RoleOfHisPlace() == kGoalkeeper) bench.ChangeForAKeeper();
}

}  // namespace pes::coach_keeper_off
