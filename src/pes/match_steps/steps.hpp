// The steps a match takes whenever the ball is not in play, and the list that holds those still to come. PES's numbers.
#pragma once
#include <cstdint>
#include <initializer_list>

namespace pes::match_steps {

enum class Step : int32_t {
  // --- What comes next
  kAwaitTheJudge = 0x00,  // nothing to do until the judge decides
  kPlan = 0x01,           // writes the list for what the judge decided
  kPause = 0x02,          // 2.5 s; no list holds it

  // --- What happened
  kNoteTheStop = 0x03,  // when play stopped
  kGoalScene = 0x04,
  kFoulScene = 0x05,
  kBookingScene = 0x06,  // a card kept back while the advantage was played
  kPeriodEndScene = 0x07,
  kSubstitutionScene = 0x08,
  kHurtManScene = 0x09,
  kUnknownScene_0x0A = 0x0A,
  kBallOutScene = 0x0B,  // also an offside

  // --- From one picture to the next. The two short fades in are the same; the lists only tell them apart.
  kFadeInAtKickOff = 0x0C,
  kFadeInAfterBallOut = 0x0D,
  kFadeInSlowly = 0x0E,
  kFadeOut = 0x0F,
  kCut = 0x10,
  kWipe = 0x11,

  // --- Everybody to his place
  kListWhoPlays = 0x12,
  kChooseTakers = 0x13,
  kPlacePlayers = 0x14,
  kSettlePlayers = 0x15,
  kCarryOutSubstitutions = 0x16,
  kPlaceWall = 0x17,
  kAwaitQuickFreeKick = 0x18,
  kShowCaption = 0x19,
  kAwaitKick = 0x1A,

  // --- The ball in play, and the breaks
  kBreak = 0x1B,
  kInPlay = 0x1C,

  // --- Replays
  kReplay = 0x1D,
  kReplayOfSecondClip = 0x1E,  // INF: PES keeps up to four clips of what happened
  kReplayOfThirdClip = 0x1F,   // INF
  kReplayOfAdvantageFoul = 0x20,

  kMessage_0x21 = 0x21,
  kMessage_0x22 = 0x22,
  kOfferGamePlan = 0x23,  // to the coach of a hurt man
  kReleaseStopNote = 0x24,
  kEndThePeriod = 0x25,
  kEndTheMatch = 0x26,
  kNothing_0x27 = 0x27,
  kNothing_0x28 = 0x28,

  // --- The shoot-out
  kShootOut_0x29 = 0x29,
  kShootOut_0x2A,
  kShootOut_0x2B,
  kShootOut_0x2C,
  kShootOut_0x2D,  // the kick itself
  kShootOut_0x2E,
  kShootOut_0x2F,
  kShootOut_0x30,
  kShootOut_0x31,

  kNothing_0x32 = 0x32,
  kQuickThrowIn = 0x33,
  kAwaitCoaches = 0x34,  // somebody may still be busy with his game plan

  // --- Training and drills
  kTraining_0x35 = 0x35,
  kTraining_0x36,
  kTraining_0x37,
  kTraining_0x38,
  kTraining_0x39,
  kTraining_0x3A,
  kDrill_0x3B,
  kDrill_0x3C,
  kDrill_0x3D,
  kDrill_0x3E,
  kDrill_0x3F,
  kDrill_0x40,
  kDrill_0x41,
  kDrill_0x42,

  kDecideByThisGoal = 0x43,  // the goal ends the match
  kStartPeriodEnd = 0x44,    // INF: an empty list follows
  kReleaseMatch = 0x45,      // the menus may read the match's record again
  kStatisticsReplay = 0x46,  // INF: asks for a replay only in two kinds of match, and only if nobody was hurt
  kNothing_0x47 = 0x47,
  kNone = 0x48,
};

inline constexpr int kMostSteps = 30;

// PES's layout.
struct StepList {
  Step step[kMostSteps];
  uint8_t at, count;
  uint8_t phase, countdown;  // of the step that runs; its first phase is 0

  Step Current() const { return step[at]; }
  void Add(Step next) { step[count++] = next; }
  void Add(std::initializer_list<Step> next) {
    for (const Step s : next) Add(s);
  }
};

}  // namespace pes::match_steps
