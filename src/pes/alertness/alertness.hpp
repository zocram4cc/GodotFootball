// How alert a man without the say is, 0 (standing) to 7. Rules only; pes_adapter.cpp answers from PES's match.
// `d` throughout is the squared distance from the man to the ball.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::alertness {

inline constexpr int kDecidedAlready = 8;  // the level handed in that asks for a judgement

enum class Next { kSettled, kByTheBall, kByWhatGoesOn };

// Towards the ball when something may still happen to it: 2 to 6.
template <typename Man>
int ByTheBall(Man& m, float d, const Numbers& n) {
  const uint32_t carried_by = m.BallCarrier();
  const bool close = (carried_by <= 21 && n.carried_near_squared >= d) || n.near_squared >= d;
  int level;
  if (close && m.TeamFlag()) level = 4;
  else if (n.very_near_squared >= d) level = m.NearestOpponentSquared() > n.opponent_far_squared ? 6 : 4;
  else {
    const bool flag = m.TeamFlag();
    if (flag && carried_by > 21 && n.loose_near_squared > d) level = 4;
    else level = n.far_squared >= d || flag ? 5 : 6;
  }
  if (m.IsUpFromHisOwnBox() || m.IsWiderThanTheBox() || !m.SideMayPress()) return 2;
  return m.BallHeight() > n.ball_up_m ? 2 : level;
}

// By what goes on: the ball's whereabouts and who has it make `d` count as farther. 0 to 3, raised for the events 1, 2, 5 and 45.
template <typename Man>
int ByWhatGoesOn(Man& m, float d, const Numbers& n) {
  if (m.IsHeTakingRestart5()) return 3;
  const int32_t event = m.Event();
  const uint32_t holder = m.BallCarrier();
  if (holder > 21) {
    if (m.IsTheLastEventOlderThan(n.event_old_s)) {
      if (m.SquaredToTheBallAsAnalysed() > n.loose_beside_squared || m.BallHeightNext() > n.ball_high_m) d += n.loose_adds;
      if (m.IsHisWayTowardsTheBall(n.towards_deg)) d += n.side_adds;
    }
  } else if (m.IsOnHisSide(holder)) {
    d += n.side_adds;
    if (m.Me() == holder) d = n.holder_squared;
  }
  const int level = m.MotionLevel();
  float still_to = level >= 2 ? n.level_two_later_squared : n.level_two_squared;
  float two_to = level < 3 ? n.level_three_squared : n.level_three_later_squared;
  if (m.IsDeepBeforeHisOwnBox(n.before_box_m)) still_to += n.own_end_adds, two_to += n.own_end_adds;
  int result;
  if (n.still_below > d && m.IsInMove51Or52() && m.MatchStateIsOne()) result = 0;
  else if (still_to >= d) result = 1;
  else result = !(two_to >= d) ? 3 : 2;

  bool urged = m.IsCalledOn();
  if (m.IsAManOnMove65()) urged = true;
  const bool team_byte = m.TeamByte255();  // PES looks his team up whatever the event
  if (event == 2) {
    if (team_byte && uint32_t(result) < 2) result = 2;
  } else if (event == 1 || event == 45) {
    if (uint32_t(result) < 2) result = 2;
    if (urged) m.AsksTheTickRate();
  }
  if (urged && uint32_t(result) < 3) result = 3;
  if (event != 5) return result;
  if (m.Word878OfTheSecond() != 3) return 2;
  if (m.CountOfHisAsker() > 1) return 3;
  if (m.Word878OfTheThird() != 0 || !m.HasByte1454()) return 2;
  return n.at_his_target_squared > m.SquaredToHisTarget() ? 1 : 2;
}

template <typename Man>
int Judge(Man& m, const Numbers& n) {
  const float d = m.SquaredFromTheBall();
  if (m.MatchByte1775() == 11) {
    if (n.still_squared >= d) return 0;
    if (n.walk_squared >= d) return 1;
    return !(n.brisk_squared >= d) ? 3 : 2;
  }
  const int handed = m.Handed();
  if (m.IsBusyElsewhere()) return ByWhatGoesOn(m, d, n);
  if (m.IsADeadBallOfKind6OrState9()) {
    if (m.IsTheTakerOnHisSide()) return 6;
    return m.TakersMove() != 0x36 ? 5 : 4;
  }
  // 1: look at the ball, 2: the ball is high, 0: by what goes on, 3: he runs away from where he looks
  int what = 1, level = handed;
  if (m.TeamByte255() && m.TeamHasHadItForASecond()) what = 0;
  else if (m.BallHeightSoon() > n.ball_high_m) level = 2, what = 2;
  const int32_t event = m.Event();
  if (event == 5) what = 0;
  else if (event == 0x4D && m.DegreesHeRunsFromWhereHeLooks() > n.turned_deg) level = 6, what = 3;

  const int32_t restart = m.Restart();
  if (restart != 0) {
    const uint32_t taker = m.Taker();
    if (taker > 21) return 2;
    if (m.IsOnHisSide(taker) || restart == 3) return ByWhatGoesOn(m, d, n);
    if (!m.IsTheTakerAboutToKick()) return 2;
    return ByTheBall(m, d, n);
  }
  if (what == 2) return 2;
  if (what == 1) return ByTheBall(m, d, n);
  if (what == 0) return ByWhatGoesOn(m, d, n);
  return level;
}

// What a stoppage makes of the level.
template <typename Man>
int AtAStoppage(Man& m, int level, const Numbers& n) {
  if (m.MatchState() == 2 && level != 7) {
    m.AsksHisRecords();
    if (m.Word11D4() != 2) level = 3;
    else if (m.Taker() > 21) level = 3;
    else if (!m.IsTheTakersMoveMarked() && !m.TakesTheTakersMoveNoOrder()) level = 3;
  }
  if (m.MatchState() == 3 && m.Restart() == 2 && level > 2 && n.by_the_ball_squared > m.SquaredFromTheBallNow() &&
      n.crowded_squared > m.NearestOpponentToHimSquared())
    level = 2;
  return level;
}

}  // namespace pes::alertness
