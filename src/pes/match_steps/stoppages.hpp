// Which steps follow which stoppage. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <optional>

#include "../restart/restart.hpp"
#include "steps.hpp"

namespace pes::match_steps {

using restart::Restart;

// Why play stopped, PES's numbers.
enum class Reason : int32_t {
  kMatchBegins = 0,
  kPeriodOver = 1,
  kForfeit = 2,
  kGoal = 3,
  kBallOut = 4,
  kFoul = 5,
  kPlacedAgain = 6,
  kTraining = 7,
  kDrill = 8,
  kShootOut = 9,
  kCalledOff = 10,
};

// PES's number for the list as a whole; the caption before the kick asks for it.
enum class Programme : int32_t {
  kPlan = 1,  // also: everybody to his place once more
  kMatchBegins = 2,
  kKickOff = 3,
  kCorner = 4,
  kGoalKick = 5,
  kThrowIn = 6,
  kFoul = 7,
  kPeriodEnd = 8,
  kInPlay = 9,
  kGoal = 10,
  kOtherMatch = 12,  // INF
  kTraining = 14,
  kDrill = 15,
};

struct Stoppage {
  Reason reason;
  Restart restart;
  bool is_offside, is_offside_goal;  // the second: the ball was in the goal, then the flag
};

Programme ProgrammeOf(Restart restart);

// What else decides what is shown.
struct Shown {
  bool is_fast_forward;  // INF: no replays, and every fade is over at once
  bool has_replay, has_scene_0x0A;
  bool man_is_hurt;
  bool man_is_down;                // INF
  bool card_is_due;                // kept back while the advantage was played
  bool advantage_was_signalled;    // then its foul is replayed after the card
  enum Substitution { kNobody = 0, kUnseen = 1, kWithScene = 2 } substitution;  // INF: the two that wait
};

// The scene of what happened. A card kept back goes before everything but a goal and the end of a period.
std::optional<Step> SceneOf(const Stoppage& stoppage, bool card_is_due);
void AddScene(StepList& steps, const Stoppage& stoppage, bool card_is_due, bool fades_in_first = false);

// From what happened up to the last picture before the restart; returns how the next one fades in.
Step AddOffside(StepList& steps, const Stoppage& stoppage, const Shown& shown);
Step AddFoul(StepList& steps, const Stoppage& stoppage, const Shown& shown);
Step AddThrowIn(StepList& steps, const Stoppage& stoppage, const Shown& shown);
Step AddGoalKick(StepList& steps, const Stoppage& stoppage, const Shown& shown);
Step AddCorner(StepList& steps, const Stoppage& stoppage, const Shown& shown);

// Everybody to his place, then the kick.
void AddPlacement(StepList& steps, Restart restart);
void AddAwaitKick(StepList& steps, Step fade_in);
// The same without a look at the coaches: in training, and when a side changed its mind after everybody stood ready.
void AddShortPlacement(StepList& steps, Restart restart);

struct Goal {
  bool is_fast_forward;
  bool decides_the_match;  // the next goal wins
  bool is_online;          // INF: there nobody waits for the scene of a substitution
};
void AddGoal(StepList& steps, const Stoppage& stoppage, const Goal& goal);
void AddPeriodEnd(StepList& steps, const Stoppage& stoppage, bool match_is_over, bool shoot_out_follows);

}  // namespace pes::match_steps
