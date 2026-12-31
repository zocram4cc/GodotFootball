// The last list: PES asks these one after another, and the first that holds ends the run.
#include "numbers.hpp"
#include "parts.hpp"

namespace pes::run_stop {
namespace {

enum Gate : uint8_t { kAlways = 0, kNotHeld = 1, kNotCounter = 2, kOnlyCounter = 4 };  // when a reason is not asked at all
enum class After : uint8_t { kAtOnce, kHalfSecond, kSecond, kTwoSeconds, kThreeSeconds };  // of the run
enum class Takes : uint8_t { kNothing, kCutOff, kHeld };

struct Last {
  Reason why;
  uint8_t gate = kAlways;
  After after = After::kAtOnce;
  Takes takes = Takes::kNothing;
};

constexpr Last kList[] = {
    {Reason::kCrossNeedsMen},
    {Reason::kStraightBeyondTheBall, kNotCounter},
    {Reason::kManOnTheBallLooksElsewhere, kNotCounter | kNotHeld},
    {Reason::kOpponentRunsWithHim, kNotCounter | kNotHeld},
    {Reason::kAnotherIsTheNearerChoice, kAlways, After::kThreeSeconds},
    {Reason::kTeamMateCrowdsHim, kNotHeld, After::kHalfSecond},
    {Reason::kNextToTheBallOutWide, kNotHeld},
    {Reason::kPassGoesAcrossAway, kNotHeld},
    {Reason::kBallLevelWithHim, kNotHeld},
    {Reason::kInTheWayToGoal, kNotHeld},
    {Reason::kWayFromTheBallIsShut, kNotHeld | kNotCounter, After::kTwoSeconds},
    {Reason::kWideOfABallInTheMiddle},
    {Reason::kWrongSideForTheCross, kNotHeld},
    {Reason::kPlaceWiderThanTheBall, kNotHeld},
    {Reason::kStandingInCover},
    {Reason::kOpenForTheSquarePass},
    {Reason::kCoveredAheadOfTheBall, kNotHeld},
    {Reason::kWaitedBehindAShutWay, kAlways, After::kAtOnce, Takes::kCutOff},
    {Reason::kOutWideWhenTheBallIsReached, kNotHeld},
    {Reason::kAnotherCounterRunnerHasIt, kNotHeld | kOnlyCounter},
    {Reason::kDribblerSprintsAway, kNotHeld, After::kAtOnce, Takes::kCutOff},
    {Reason::kWaitedTooLongShutOff, kNotHeld, After::kAtOnce, Takes::kCutOff},
    {Reason::kTooFarFromTheBall, kNotHeld},
    {Reason::kNoCrossCanReachHim, kNotHeld},
    {Reason::kRunningWideOfTheBox, kNotHeld},
    {Reason::kTikiTakaCallsHimBack, kAlways, After::kSecond},
    {Reason::kSecondLineRunSpent, kNotHeld},
    {Reason::kSecondLineRunPastTheLine, kNotHeld},
    {Reason::kNotNeededForTheCross, kNotHeld, After::kSecond},
    {Reason::kNoCrossComing, kAlways, After::kAtOnce, Takes::kHeld},
    {Reason::kAnotherChanceRunnerHasIt, kNotHeld},
    {Reason::kChanceRunTooLate, kNotHeld},
    {Reason::kPassWillNotReachHim, kNotHeld, After::kTwoSeconds},
};

bool IsOldEnough(Match& match, After after) {
  const auto older = [&](uint32_t frames) { return uint32_t(match.RunAge()) > frames; };
  switch (after) {
    case After::kAtOnce: return true;
    case After::kHalfSecond: return older(uint32_t(match.Fps()) >> 1);
    case After::kSecond: return older(uint32_t(Frames(match, 1.0f)));
    case After::kTwoSeconds: return older(uint32_t(Frames(match, kTwice_s)));
    case After::kThreeSeconds: return older(uint32_t(match.Fps()) * kLate_s);
  }
  return true;
}

}  // namespace

bool AnyLastReason(Match& match, bool held, bool cut_off) {
  const bool counter = match.TheRun() == runs::kCounter;
  for (const Last& last : kList) {
    if ((held && (last.gate & kNotHeld)) || (counter && (last.gate & kNotCounter)) || (!counter && (last.gate & kOnlyCounter))) continue;
    if (!IsOldEnough(match, last.after)) continue;
    const bool with = last.takes == Takes::kCutOff ? cut_off : last.takes == Takes::kHeld && held;
    if (match.Says(last.why, kPlayers, with)) return true;
  }
  return false;
}

}  // namespace pes::run_stop
