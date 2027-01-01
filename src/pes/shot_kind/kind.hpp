// Which shot the man takes from where he is to the target, or none (PES 0x14211FE20). Two questions to the goal pick the branch:
// 0x140699820 (a shot in range), else 0x1406997A0, else the third.
#pragma once

#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::shot_kind {

inline float WithinATurn(float degrees) {
  if (!(0.f > degrees)) return degrees < kNumbers.turn || degrees != degrees ? degrees : degrees - kNumbers.turn;
  return degrees + kNumbers.turn;
}

inline float TheShortWay(float difference) {
  if (!(std::fabs(difference) > kNumbers.half_turn)) return difference;
  return difference - (0.f > difference ? -1.f : 1.f) * kNumbers.turn;
}

// Whether nobody stands in front of him: an opponent near and within 100 degrees of the shot, or the view's two counts.
template <class Man>
bool IsTheFrontFree(Man& he) {
  if (he.FrontCount() > kNumbers.front_count_most) return true;
  const float way = he.WayToTheTarget();
  bool free = true;
  for (uint32_t k = 0; k < he.Opponents(); ++k) {
    const uint64_t entry = he.Opponent(k);
    if (he.OpponentNear(entry) > kNumbers.front_far) break;
    if (kNumbers.front_angle > std::fabs(he.Turn(way, he.OpponentAngle(entry)))) {
      free = false;
      break;
    }
  }
  if (!he.IsTheBallComing()) {
    if (he.FrontA() >= kNumbers.front_a)
      free = false;
    else if (he.FrontB() >= kNumbers.front_b)
      free = false;
  }
  return free;
}

// The body's angle, moved to the shooting side for a man whose attribute 38 is low.
template <class Man>
float BodyAngle(Man& he, bool other_side) {
  float body = WithinATurn(he.SensedAngle());
  if (he.Attribute38() < kNumbers.attribute_38_below)
    body = WithinATurn(body + (other_side ? -kNumbers.off_foot_turn : kNumbers.off_foot_turn));
  return body;
}

// From where he may still hit it: narrower the nearer the end of view +0xB54.
template <class Man>
float OpenAngle(Man& he) {
  const float end = he.ViewB54(), at = he.Distance();
  const float start = end - kNumbers.near_end_margin;
  float share = 0.f;
  if (!(start >= at)) share = !(at >= end) ? (at - start) / (end - start) : 1.f;
  return kNumbers.angle_open - he.ViewB40() - share * kNumbers.angle_open_less;
}

// The last look: the target drawn `share` of the way, and 0x14211FAF0 says whether that line is there.
template <class Man>
bool IsTheLineThere(Man& he, float share_of, float divided_by) {
  he.DrawTheTarget(share_of, divided_by);
  return he.Asks14211FAF0();
}

// In range: 5 with a close weak-footed chance, 4 a narrow first-time one, else 1.
template <class Man>
int Granted(Man& he, float aim_off) {
  if (he.IsInRange()) {
    if (!(he.SensedShare() > kNumbers.body_share_least)) return kNumbers.plain;
    if (!(kNumbers.close_8_m > he.Distance())) return kNumbers.plain;
    return he.Power() < kNumbers.power_below ? kNumbers.kind_5 : kNumbers.plain;
  }
  int kind = kNumbers.plain;
  if (he.HasSkill(kNumbers.skill_8) && he.IsTheBallComing() && kNumbers.angle_small > aim_off && he.Power() < kNumbers.power_below_4)
    kind = kNumbers.kind_4;
  if (!he.HasSkill(kNumbers.skill_33) && !he.HasSkill(kNumbers.skill_34)) return kind;
  if (he.IsTheBallComing() && kNumbers.angle_small > aim_off) kind = kNumbers.plain;
  return kind;
}

template <class Man>
int ShotInRange(Man& he, float body, float to_target, bool keeper_busy, bool front_free, bool just_turned) {
  he.MarkAsked();
  const float off = std::fabs(TheShortWay(body - WithinATurn(to_target)));
  if (off > OpenAngle(he)) return kNumbers.no_shot;
  if (!he.IsTheBallComing() && keeper_busy) {
    he.MarkAsked();
    return kNumbers.no_shot;
  }
  bool hurried = he.KeeperDistanceSquared() > kNumbers.keeper_far_squared;
  he.LookAtTheLastEvent();
  // Only a ball that is not coming to him is judged by the last event.
  if (!he.IsTheBallComing()) {
    if (he.HasSkillByNumber(kNumbers.skill_11) && std::fabs(he.BallsWayOffTheGoal()) > kNumbers.far_post_off) hurried = true;
    const int event = he.EventKind();
    if (uint32_t(event - 1) <= 2 || event == 16) {
      if (uint32_t(he.EventHow() - 3) <= 1) {
        hurried = true;
      } else {
        he.MeasureTheWayToTheBall();
        const float speed = he.BallSpeed();
        const float from = std::fabs(TheShortWay(he.EventAngle() - he.WayToTheBall()));
        if (!(kNumbers.slow_ball > speed)) {
          if (kNumbers.pass_off_low > from) return kNumbers.no_shot;
          if (kNumbers.pass_off_high > from) hurried = true;
        }
      }
    }
  }
  if (!he.IsTheBallComing() && front_free && just_turned && he.Distance() > kNumbers.close_m && he.EventKind() == kNumbers.event_7) {
    he.MarkAsked();
    return kNumbers.no_shot;
  }
  he.AskAboutTheCone();
  if (!hurried && front_free && he.Distance() > kNumbers.close_m && he.IsTheBlockThere()) {
    he.MarkAsked();
    return kNumbers.no_shot;
  }
  return IsTheLineThere(he, 0.5f, 1.f) ? -1 : kNumbers.no_shot;
}

template <class Man>
int ShotSecond(Man& he, float body, float to_target, bool keeper_busy, bool front_free, bool just_turned) {
  if (just_turned) return kNumbers.no_shot;
  if (front_free) {
    if (!he.IsTheBallComing() && !keeper_busy && !he.HasPlaystyle(kNumbers.playstyle_5) && !he.HasSkillByNumber(kNumbers.skill_11))
      return kNumbers.no_shot;
    if (!he.HasPlaystyle(kNumbers.playstyle_5) && kNumbers.keeper_near_squared > he.KeeperDistanceSquared()) return kNumbers.no_shot;
  } else if (!he.SeesRoom(to_target)) {
    return kNumbers.no_shot;
  }
  if (!he.IsBallDeep() && !he.HasSkill(kNumbers.skill_8) && !he.HasSkill(kNumbers.skill_34) && !he.HasSkill(kNumbers.skill_33) &&
      !he.HasPlaystyle(kNumbers.playstyle_5))
    return kNumbers.no_shot;
  if (kNumbers.ball_by_him_squared > he.BallFromHimSquared()) return kNumbers.no_shot;
  const float off = std::fabs(TheShortWay(WithinATurn(he.AnalysisAngle()) - body));
  if (off > kNumbers.angle_narrow - he.ViewB40()) return kNumbers.no_shot;
  if (IsTheLineThere(he, 2.f, 3.f)) return -1;
  he.MarkAsked();
  return kNumbers.no_shot;
}

template <class Man>
int ShotKind(Man& he) {
  if (!he.IsSomebody()) return kNumbers.no_shot;
  he.LookAround();
  const float to_target = he.AngleToTheTarget();
  const float aim_off = std::fabs(he.Turn(he.SensedAngle(), to_target));
  const bool keeper_busy = he.IsTheKeeperBusy();
  if (he.IsBarred()) return kNumbers.no_shot;
  he.SetFrontFree(true);
  const bool front_free = IsTheFrontFree(he);
  he.SetFrontFree(front_free);
  const bool just_turned = he.HasJustTurned();
  const bool other_side = he.ShootingSide() != 0;
  const float body = BodyAngle(he, other_side);
  int kind;
  if (he.IsInRange()) {
    kind = ShotInRange(he, body, to_target, keeper_busy, front_free, just_turned);
  } else if (he.IsSecondChance()) {
    kind = ShotSecond(he, body, to_target, keeper_busy, front_free, just_turned);
  } else {
    if (!IsTheLineThere(he, 1.f, 3.f)) return kNumbers.no_shot;
    if (kNumbers.ball_by_him_squared_b > he.BallFromHimSquared()) return kNumbers.no_shot;
    if (kNumbers.keeper_off_line_squared > he.KeeperDistanceSquared()) return kNumbers.no_shot;
    kind = -1;
  }
  return kind < 0 ? Granted(he, aim_off) : kind;
}

}  // namespace pes::shot_kind
