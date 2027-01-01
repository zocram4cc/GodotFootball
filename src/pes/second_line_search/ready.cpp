#include "ready.hpp"

#include <cmath>
#include <cstdint>

namespace pes::second_line_search {
namespace {

bool IsPlayer(int man) { return uint32_t(man) <= 21; }
int SideOfMan(int man) { return man >= 11 ? 1 : 0; }

bool IsFreeToAct(Ready& ask, int man, const ReadyNumbers& numbers) {
  const int record = ask.RecordByte(man);
  if (ask.ByteAnswers(record) || record == numbers.flag_value_out) return false;
  if (uint32_t(record - numbers.flag_first_out) < uint32_t(numbers.flags_out)) return false;
  if (ask.ByteAnswers(ask.PadWord14(man))) return false;
  return ask.Action(man) != numbers.action_out;
}

}  // namespace

bool IsTheSidesManReady(Ready& ask, int side, const ReadyNumbers& numbers) {
  int man = ask.ManOnTheBall();
  if (IsPlayer(man)) return side == SideOfMan(man) && IsFreeToAct(ask, man, numbers);
  man = ask.AnalysisMan();
  if (!IsPlayer(man)) man = ask.TeamNamedMan();
  if (!IsPlayer(man) || side != SideOfMan(man)) man = ask.Passer();
  if (!IsPlayer(man)) return false;
  if (ask.RankedNumber(man) > numbers.no_owner_near_m2) return false;
  if (int(std::fabs(float(ask.FramesSinceTheLatestEvent()))) < numbers.no_owner_frames) return false;
  return IsFreeToAct(ask, man, numbers);
}

}  // namespace pes::second_line_search
