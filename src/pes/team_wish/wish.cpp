#include "wish.hpp"

#include <cmath>

namespace pes::team_wish {

void TakeTheTeamsWord(Asks& ask, const Numbers& numbers) {
  const int word = ask.TeamsWord();
  if (ask.IsRuledOut()) return ask.SetHisWord(numbers.when_ruled_out);
  if (word == 0 || word == numbers.no_wish || ask.SlotByteIsClear()) return ask.SetStartedAt(0);
  const int started = ask.StartedAt();
  if (started == 0) {
    if (ask.MayStart()) ask.SetStartedAt(ask.Frame());
    return;
  }
  const int age = int(std::fabs(float(ask.Frame() - started)));
  if (age < int(int64_t(ask.FramesASecond() * numbers.lasts_s + 0.5f))) ask.SetHisWord(word);
}

}  // namespace pes::team_wish
