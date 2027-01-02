#include "at_man.hpp"

namespace pes::feint_at_man {
namespace {

// Out of 255.
float Chance(Asks& ask, float apart, const Numbers& numbers) {
  float near = 1.0f;
  if (!(numbers.near_full >= apart)) near = apart < numbers.move_within ? (apart - numbers.move_within) * -1.0f : 0.0f;
  float chance = near * numbers.chance_near + numbers.chance_base;
  const int time = ask.Time();
  const int mode = ask.Mode();
  if (mode == 1) return chance * (time < numbers.late_from ? 0.0f : numbers.late_share);
  if (mode != 3) return chance;
  if (time > numbers.thrice_over) {
    if (ask.MySideIsNotAhead()) chance *= numbers.thrice;
  } else if (time >= numbers.twice_from) {
    if (ask.MySideIsNotAhead()) chance = chance + chance;
  }
  return chance;
}

bool IsTheMomentRight(Asks& ask, const Numbers& numbers) {
  if (!ask.MyByteAnswers() || numbers.least_of_body > ask.OfMyBody() || !ask.PadWord14IsZero()) return false;
  for (int i = 0; i < numbers.team_bytes_clear; ++i)
    if (!ask.TeamByteIsClear(i)) return false;
  return ask.OfTheMatch() > numbers.least_of_match && ask.RatingsAllow() && ask.NothingAgainst();
}

}  // namespace

bool TriesTheMove(Asks& ask, int& opponent, const Numbers& numbers) {
  if (!ask.IsAllowed() || !ask.AnswersKind21()) return false;
  if (!ask.IsInTheZone()) {
    ask.OutOfTheZone();
    return false;
  }
  if (!IsTheMomentRight(ask, numbers)) return false;
  float distance = 0.0f;
  if (!ask.NearestOpponent(opponent, distance) || distance > numbers.opponent_within) return false;
  if (!ask.OpponentStandsToBeBeaten()) return false;
  const float apart = ask.FromHisMove();
  if (apart > numbers.move_within) return false;
  const uint16_t frames = ask.HisRecordFrames();
  if (frames < uint64_t(ask.FramesASecond() * numbers.opponent_still_s + 0.5f)) return false;
  if (!ask.HisRecordBit15()) return false;
  const float chance = Chance(ask, apart, numbers);
  return !(ask.Draw() > chance);
}

}  // namespace pes::feint_at_man
