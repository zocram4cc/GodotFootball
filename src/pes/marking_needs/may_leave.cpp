#include "may_leave.hpp"

#include <cmath>

namespace pes::marking_needs {

namespace {

constexpr uint32_t kTeam = 11, kMen = 22;
constexpr int32_t kOpenPlay = 0, kRestartWithMenUp = 5;

// Whether a team mate near the opponent he has can have that one instead: one without a man, or one whose own man is less far on than the new one.
bool AMateCanHaveHim(LeaveQuestions& q, const Numbers& n, uint32_t cur, uint32_t man, uint32_t him, bool wider, int32_t restart) {
  const float radius = wider ? n.cover_radius_wide_m : n.cover_radius_m;
  for (int rank = 0; rank < int(kTeam); ++rank) {
    const Near near = q.NearestToCurrent(rank);
    const uint32_t mate = near.man;
    if (mate >= kMen) break;
    const uint32_t place = mate % kTeam;
    if (q.PlaceKind(place) == 0 || mate == man) continue;
    if (q.BodyBusy(mate)) continue;
    if (restart == kRestartWithMenUp && q.StaysUpAtRestart(mate)) continue;
    if (q.NearestToCurrent(rank).squared_m2 > radius * radius) break;
    const Body mates = q.Of(mate), current = q.Of(cur);
    if (q.Forward() * mates.x > q.Forward() * current.x + n.cover_ahead_m) continue;
    if (q.HeldElsewhere(place)) continue;
    if (q.Marks(place) == int32_t(kNobody)) return true;
    const uint32_t mates_man = q.Opponent(place);
    int32_t frames = q.FramesIn(n.ahead_s);
    Body body = q.Of(mates_man);
    const float theirs = float(uint32_t(frames)) * body.run_x + body.x;
    frames = q.FramesIn(n.ahead_s);
    body = q.Of(him);
    const float his = float(uint32_t(frames)) * body.run_x + body.x;
    if (his * q.Forward() > theirs * q.Forward()) continue;
    if (q.Threat(mates_man)) continue;
    return true;
  }
  return false;
}

// The new opponent is a threat: is that enough to go for him although no mate takes the other over.
bool ThreatIsWorthIt(LeaveQuestions& q, const Numbers& n, uint32_t cur, Body his_ahead, bool wider, bool eager) {
  const float way = q.Forward(), his_x = his_ahead.x * way;
  bool worth = n.before_box_m - q.BoxLine() > his_x && q.BoxHalfWidth() > std::fabs(his_ahead.z);
  const Body current = q.Of(cur);
  if (!q.PlaceHeldBack() && way * current.x > q.SideLineOfCurrent()) worth = true;
  // PES turns the line by the way the side plays but not the other way round: the two ends are not mirrored.
  if (q.BallFreshlyChanged(n.fresh_seconds) && his_x > way * q.BoxLine()) worth = true;
  return eager || wider || worth;
}

// The new opponent is no threat: is he a better one to stand by than the one he has.
bool BetterThanHisOwn(LeaveQuestions& q, const Numbers& n, uint32_t cur, Body his_ahead) {
  if (q.Threat(cur)) return false;
  const int32_t frames = q.FramesIn(n.ahead_s);
  const Body current = q.Of(cur);
  const float way = q.Forward(), his_x = his_ahead.x * way;
  const float cur_z = float(uint32_t(frames)) * current.run_z + current.z;
  const float cur_x = float(uint32_t(frames)) * current.run_x + current.x;
  if (!(his_x > way * q.SideLineOfNew() - n.behind_line_m)) return false;

  const float cur_on = cur_x * way;
  bool better = cur_on - n.farther_up_m > his_x;
  const bool same_side = (0.0f > his_ahead.z) == (0.0f > cur_z);
  if (same_side && cur_on > his_x && std::fabs(cur_z) > std::fabs(his_ahead.z) + n.wider_m) better = true;
  const float ball = q.BallAcross();
  if (std::fabs(ball - cur_z) > std::fabs(ball - his_ahead.z)) return true;  // the new one is on the ball's side of him
  return better;
}

}  // namespace

bool MayLeaveHisMan(LeaveQuestions& q, const Numbers& n, uint32_t cur, uint32_t man, uint32_t him) {
  const bool may = q.MayGo();
  const bool wider = q.TeamGoesWider();
  const int32_t level = q.Level();
  const bool asked = q.Asks13();
  const bool eager = uint8_t(level) >= 3 || asked;
  if (!may) return false;
  const int32_t restart = q.RestartKind();

  if (!AMateCanHaveHim(q, n, cur, man, him, wider, restart)) {
    const int32_t frames = q.FramesIn(n.ahead_s);
    const Body his = q.Of(him);
    const Body ahead{float(uint32_t(frames)) * his.run_x + his.x, float(uint32_t(frames)) * his.run_z + his.z, his.run_x, his.run_z};
    if (q.Threat(him)) {
      if (!ThreatIsWorthIt(q, n, cur, ahead, wider, eager)) return false;
    } else if (!BetterThanHisOwn(q, n, cur, ahead)) {
      return false;
    }
  }

  uint32_t waiting;
  if (!q.SomebodyWaits(waiting)) return true;
  q.Asks14();
  if (!q.ComesBefore(waiting)) return false;
  if (cur == him) return true;
  return !q.RunsCross(waiting);
}

}  // namespace pes::marking_needs
