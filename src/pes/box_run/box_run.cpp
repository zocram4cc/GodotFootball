// 0x140615AC0: may a man run in the box, off another man.
#include <cmath>

#include "box_run.hpp"
#include "numbers.hpp"

namespace pes::box_run {
namespace {

float Sign(float v) { return 0.0f > v ? -1.0f : 1.0f; }

// Degrees 0..360 from one spot to another, 0 for the same spot.
float Way(Match& match, const Vec3& from, const Vec3& to) {
  if (to.z == from.z && to.x == from.x) return 0;
  float way = match.Atan2(to.x - from.x, to.z - from.z);
  if (0.0f > way) way += 6.2831854820251465f;
  return way * 57.2957763671875f;
}

float WithinATurn(float deg) {
  if (0.0f > deg) return deg + 360.0f;
  return deg >= 360.0f ? deg - 360.0f : deg;
}

// A team-mate further on who is near on the side of him where the ball is takes the run.
bool AMateHasIt(Match& match, const Vec3& his, float to_ball, bool flag, uint32_t off) {
  for (int at = 0; at < int(kTeamSize); ++at) {
    const uint32_t mate = match.Mate(at);
    if (mate >= kPlayers) break;
    if (mate == match.Man() || (flag && mate == off)) continue;
    if (!match.IsBeyond(mate, kNumbers.mate_beyond_margin_m)) break;
    const Vec3 it = match.Position(mate);
    if (std::fabs(his.z - it.z) > kNumbers.mate_near_across_m) continue;
    if (Sign(it.z - his.z) == to_ball) return true;
  }
  return false;
}

// PES ends the run's permission when he reaches one of the points of it before the nearest opponent (0x140655660).
bool HeIsThereFirst(Match& match, const Vec3& his, uint32_t opponent, float speed) {
  for (int k = 1; k <= kNumbers.looks_ahead; ++k) {
    const int second = int(int64_t(match.FramesPerSecond() + 0.5f));
    const int half = int(int64_t(match.FramesPerSecond() * 0.5f + 0.5f));
    const Vec3 ahead = match.Ahead(half * k + second, speed);
    const Vec3 it = match.Position(opponent);
    if (!match.IsPast(it.x, ahead.x, kNumbers.opponent_margin_m)) continue;
    const float x = his.x - ahead.x, z = his.z - ahead.z;
    if (kNumbers.there_already_squared > z * z + x * x) break;
    Vec3 its = ahead;
    its.y = 0;
    its.z = it.z;
    if (!(std::fabs(ahead.z - it.z) <= kNumbers.opponent_lane_m))
      its.z = Sign(it.z - ahead.z) * kNumbers.opponent_lane_m + ahead.z;
    const uint32_t mine = match.TicksTo(match.Man(), ahead);
    if (mine < match.TicksTo(opponent, its)) return true;
  }
  return false;
}

// The other man's course and his speed: whether they let this run happen at all.
bool TheOtherLetsHim(Match& match, const Vec3& his, uint32_t off, bool flag) {
  const uint32_t man = match.Man();
  const Vec3 aim = match.Aim(off), other = match.Position(off);
  const float to_aim = Way(match, other, aim);
  const float to_him = Way(match, other, his);
  const float off_deg = flag ? kNumbers.aim_off_flagged_deg : kNumbers.aim_off_deg;
  float turn = WithinATurn(to_him) - WithinATurn(to_aim);
  if (!(std::fabs(turn) <= 180.0f)) turn -= Sign(turn) * 360.0f;
  if (std::fabs(turn) > off_deg) return false;
  const Vec3 v = match.Velocity(off);
  float course = 0;
  if (!(v.z == 0 && v.x == 0)) {
    course = match.Atan2(v.x, v.z);
    if (0.0f > course) course += 6.2831854820251465f;
    course *= 57.2957763671875f;
  }
  if (std::fabs(match.Turn(course, to_him)) > off_deg) return false;

  bool beside_asked = match.GaitOf(off) >= 2;
  if (beside_asked && match.RankOfHisState(off) < int(kNumbers.standing_rank)) {
    const Vec3 now = match.Velocity(off);
    const float slow = kNumbers.slow_m_per_hour / (match.FramesPerSecond() * 3600.0f);
    if (slow * slow > now.z * now.z + now.x * now.x) beside_asked = false;
  }
  if (beside_asked) {
    const Vec3 it = match.Position(off);
    if (!(std::fabs(it.x - his.x) > kNumbers.behind_along_m) && !(std::fabs(it.z - his.z) > kNumbers.beside_across_m)) {
      // Beside him he may only be on the outside of him, not between him and the middle of the pitch.
      const float of_other = 0.0f > it.z ? -1.0f : 1.0f;
      const float of_gap = 0.0f > his.z - it.z ? -1.0f : 1.0f;
      if (of_other != of_gap) return false;
    }
  }

  const float heading = match.Heading();
  if (std::fabs(match.Turn(heading, to_him)) > kNumbers.heading_to_him_deg &&
      kNumbers.heading_of_his_aim_deg > std::fabs(match.Turn(heading, to_aim)) &&
      kNumbers.too_close_squared > match.DistanceSquared(man, off))
    return false;
  return true;
}

}  // namespace

bool MayRunInTheBox(Match& match) {
  const uint32_t man = match.Man();
  const Vec3 his = match.Position(man);
  const bool flag = match.Flag();
  const float forward = match.Forward(), box_line = match.BoxLine();
  if (!(forward * his.x <= box_line)) {
    if (!flag) return false;
    if (std::fabs(match.Ball().z) > match.BoxHalfWidth()) return false;
  }
  if (!(std::fabs(his.z) <= match.BoxHalfWidth() + kNumbers.wider_than_box_m)) return false;
  const float to_ball = Sign(match.Ball().z - his.z);
  const uint32_t off = match.RunsOff();
  if (off >= kPlayers) return false;
  if (match.HeldToHisPlace() && !(std::fabs(match.PlannedZ() - his.z) <= kNumbers.off_planned_place_m)) return false;
  if (AMateHasIt(match, his, to_ball, flag, off)) return false;
  if (!match.IsToldNotToAsk() && match.FarPointIsTaken()) return false;

  const uint32_t opponent = match.NearestOpponent();
  const float speed = match.HisSpeed();
  match.Ahead(int(int64_t(match.FramesPerSecond() + 0.5f)), speed);  // PES asks and never reads it
  const bool can = match.CanTakePart();
  if ((!flag || can) && HeIsThereFirst(match, his, opponent, speed)) return false;

  if (!TheOtherLetsHim(match, his, off, flag)) return false;
  if (!match.LastA(man)) return false;
  return match.LastB(man) || match.LastC(man);
}

}  // namespace pes::box_run
