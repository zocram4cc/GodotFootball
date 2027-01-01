#include "excused.hpp"

#include <cstdint>

namespace pes::man_excused {
namespace {

bool HasBeenLongInHisAction(Asks& ask, const Numbers& numbers) {
  const int action = ask.Action();
  if (action != numbers.actions[0] && action != numbers.actions[1] && action != numbers.actions[2] && action != numbers.actions[3]) return false;
  const float start = float(ask.Frames1A());
  const int now = ask.Frames22();
  if (now == 0) return false;
  return float(now) > float(int64_t(ask.FramesASecond() * numbers.action_s + 0.5f)) + start;
}

}  // namespace

bool IsExcused(Asks& ask, const Numbers& numbers) {
  if (ask.IsTheTeamsMan()) return true;
  if (ask.CallersWord() < numbers.counted_from) return true;
  if (!ask.IsOnThePitch()) return true;
  if (ask.MatchValue() != numbers.match_value && ask.IsSomebodyNow()) return true;
  if (HasBeenLongInHisAction(ask, numbers)) return true;

  const float ahead = ask.XAhead(numbers.step, numbers.table, numbers.ahead_s);
  if (ask.RoleOfTheirSameNumber() != 0) return false;
  const int answer = ask.AnswerOf53F90();
  if (ask.Action() == numbers.action_out || int8_t(answer) > 0) return true;
  const float forward = ask.Forward(), along = forward * ahead;
  if (along > forward * ask.TheirLine() + numbers.margin_m) return true;
  return !(along <= forward * ask.BallX() + numbers.margin_m);
}

}  // namespace pes::man_excused
