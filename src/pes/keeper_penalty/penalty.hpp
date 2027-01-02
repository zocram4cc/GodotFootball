// What the goalkeeper does at a penalty, each frame. `He` answers about the match and gives the orders (pes_adapter.cpp).
//
// A keeper of the computer does not read the kicker. At one moment of the kicker's motion he draws one of three: one side,
// the other, or stay. Only the keeper who drew "stay" goes on to look at the ball's flight.
#pragma once

#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::keeper_penalty {

// What he is doing, as the numbers PES calls it.
enum Doing : int32_t { kNothing = 0, kOnGuard = 63, kSaves = 67, kSteps = 70, kDives = 72, kWaits = 77, kOtherSave = 80, kDrawn = 85 };

inline constexpr int kStays = 2;

// The one frame in which the kicker's motion is where the keeper takes it for the strike.
template <class He>
bool IsTheStrikeNow(He& he, const Numbers& n) {
  if (!he.HasAKicker() || he.KickersAction() != n.striking) return false;
  const uint32_t now = he.KickersMotionNow(), mark = he.KickersMotionMark();
  if (now < mark) return false;
  return now - mark == he.TicksPerSecond() * n.strike_14ths_of_48 / 48u;
}

template <class He>
void DrawAWay(He& he, const Numbers& n) {
  const int way = he.Draw(n.ways);
  he.KeepTheWay(way);
  he.Choose(kDrawn);
  if (way == kStays)
    he.TellHimToStay();
  else
    he.SendToASpot(float(way) * n.way_deg, n.step);
}

// The ball is on its way: he goes where he drew, if that still makes a save.
template <class He>
void GoTheWayDrawn(He& he, const Numbers& n) {
  const int way = he.Way();
  if (way == kStays) return;
  if (he.CanSaveThatWay(float(way) * n.way_deg)) {
    he.Choose(kSaves);
  } else {
    he.Choose(kSteps);
    he.SendToASpot(float(way) * n.way_deg, n.step);
  }
}

// In how many frames the ball is at the goal line, or short of it near a post; `otherwise` if it does not get there.
template <class He>
uint32_t FramesToTheGoal(He& he, const Numbers& n, uint32_t otherwise) {
  if (!(std::fabs(he.BallIn(n.looks_ahead - 1).x) > he.GoalLine())) return otherwise;
  for (uint32_t frames = 0; frames < n.looks_ahead; ++frames) {
    const auto& ball = he.BallIn(frames);
    const float inside = he.GoalSide() - std::fabs(ball.z);
    const float early = inside > n.near_post ? 0.f : n.meets_early;
    if (std::fabs(ball.x) > he.GoalLine() - early) return frames;
  }
  return otherwise;
}

// He who stayed: a save on his feet if there is one, else a dive, else the last kind of save.
template <class He>
void ReadTheBall(He& he, const Numbers& n) {
  const uint32_t frames = FramesToTheGoal(he, n, uint8_t(he.UsualFrames()));
  const bool straight = n.straight_at_him > std::fabs(he.BallIn(frames).z - he.Z());
  float since = 0.f;  // frames
  if (!straight) {
    if (he.ButtonIsDown()) return;
    since = he.FramesOfTheKick();
    if (!(since > he.FramesASecond() * n.waits_for_a_wide_one)) return;
  }
  if (he.SavesStanding(frames)) {
    he.Choose(kSaves);
    he.TellTheStandingSave();
    return;
  }
  if (!he.NeedsMore()) return;
  if (straight) {
    if (he.Dives())
      he.Choose(kDives), he.TellTheDive();
    else if (he.SavesOtherwise(false))
      he.Choose(kOtherSave);
    return;
  }
  if (since > he.FramesASecond() * n.waits_to_dive && he.Dives())
    he.Choose(kDives), he.TellTheDive();
  else if (he.SavesOtherwise(true))
    he.Choose(kOtherSave);
}

template <class He>
void AtThePenalty(He& he, const Numbers& n) {
  const int before = he.Doing();
  if (before == kNothing || before == kDives || before == kWaits || before == kOtherSave) he.Choose(kOnGuard);
  he.LookAtTheKick();
  if (!he.IsAPersons()) {
    if (he.IsKicked() && he.FramesSinceTheKick() >= n.goes_after_frames)
      GoTheWayDrawn(he, n);
    else if (IsTheStrikeNow(he, n)) {
      DrawAWay(he, n);
      return;
    }
  }
  if (he.CannotAct()) return;
  if (he.Doing() == kOnGuard && he.IsKicked() && he.FramesSinceTheKick() > n.reads_after_frames) ReadTheBall(he, n);
  if (!he.SceneLeavesHimAlone()) {
    he.DoAsAnyKeeper();
    if (he.Doing() == kNothing) he.Choose(kWaits);
  }
  if (!he.HasAKicker() || he.ButtonShows(n.no_second_try)) return;
  if (IsTheStrikeNow(he, n)) {
    he.Choose(kDrawn);
    he.TellHimToStay();
  }
}

}  // namespace pes::keeper_penalty
