// UNPROVEN: not built, not compared. The arithmetic keeps PES's order of operations.
#include "claim.hpp"

#include <cmath>

#include "../carrier_memory.hpp"
#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A6CF70) X(140A48A10) X(140A48A30) X(140A92D40) X(140A57720) X(1406B4580) X(141E532E0) X(140477130) X(140A57650) X(14042D470)       \
  X(140481B00) X(140A4DCC0) X(140A489F0) X(14124DAD0) X(140A6D400) X(140439FE0) X(14043A0A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::keeper_claim {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

constexpr uint64_t kAskerMan = 0x04, kAskerTeams = 0x38, kAskerMotions = 0x40;
constexpr uint64_t kTeamForward = 0x254, kTeamFramesOfMan = 0x6A4;  // int[11]: the latest a man may start (INF)
constexpr uint64_t kFieldHalfLength = 0x00, kFieldGoalHalfWidth = 0x08;
constexpr uint64_t kMotionFacingAt = 0x554, kMotionVelocity = 0x574;
constexpr uint64_t kQueryPoint = 0x44, kQueryFrom = 0x50, kQueryRuns = 0x5C, kQueryFacing = 0x68, kQueryLead = 0x6C, kQueryFrame = 0x6E,
                   kQueryZero = 0x70, kQueryZeroByte = 0x79;
constexpr uint64_t kResultFirst = 0x00, kResultFrames = 0x04, kResultAngle = 0x14;
constexpr uint64_t kNearestOfMan = 0x22E4C, kNearestBytesOfMan = 200, kSideBytes = 0x58;
constexpr uint64_t kGiftsHeight = 0x31;
constexpr int kClaimMotion = 0x39;  // the motion group asked of 0x1406B4580
constexpr float kDegrees = 57.2957763671875f, kTurn = 6.2831854820251465f;

const Numbers& n = kPes;

}  // namespace

bool Gets(PesState& s, const Asked& ask) {
  const uint64_t teams = At<uint64_t>(ask.asker + kAskerTeams);
  const uint64_t ball = At<uint64_t>(Main() + kMainBall);
  const auto ball_at = [&](uint32_t frame) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, frame); };
  const uint32_t frame = At<uint32_t>(ask.at);
  const uint64_t point = ball_at(frame);
  const int32_t man = At<int32_t>(ask.asker + kAskerMan);
  const uint64_t body = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), uint32_t(man));

  At<Vec3>(ask.query + kQueryPoint) = At<Vec3>(point);
  At<uint16_t>(ask.query + kQueryFrame) = At<uint16_t>(ask.at);
  At<Vec3>(ask.query + kQueryFrom) = At<Vec3>(ask.from);
  float facing = At<float>(ask.facing);
  if (0.0f > facing)
    facing += 360.0f;
  else if (facing >= 360.0f)
    facing -= 360.0f;
  At<float>(ask.query + kQueryFacing) = facing;
  At<Vec3>(ask.query + kQueryRuns) = At<Vec3>(body + kMotionVelocity);
  At<uint16_t>(ask.query + kQueryLead) = uint16_t(ask.lead);
  At<uint16_t>(ask.query + kQueryZero) = 0;
  At<uint8_t>(ask.query + kQueryZeroByte) = 0;

  const int side = man >= 11 && man < 22;
  const uint64_t team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const int slot = uint32_t(man) <= 21 ? man % 11 : 0;
  const int32_t limit = At<int32_t>(team + kTeamFramesOfMan + 4 * uint64_t(slot));
  At<int32_t>(ask.asker_slot) = limit;

  // The ball must be between the two posts, seen from him.
  {
    const uint64_t field = At<uint64_t>(Main() + kMainField);
    const float length = At<float>(field + kFieldHalfLength);
    const float goal_x = At<uint8_t>(team + kTeamForward) == 0xFF ? length : -length;
    const float width = At<float>(field + kFieldGoalHalfWidth);
    const Vec3& me = At<Vec3>(body + kMotionPosition);
    const auto bearing = [&](float tx, float tz) {
      if (tz == me.z && tx == me.x) return 0.0f;
      float a = pes::CallFromPesFrame<float>(s, pes_fn_140A92D40, tx - me.x, tz - me.z);
      if (0.0f > a) a += kTurn;
      return a * kDegrees;
    };
    const float to_a = bearing(goal_x, width), to_b = bearing(goal_x, -width);
    const float to_ball = bearing(At<Vec3>(point).x, At<Vec3>(point).z);
    if (0.0f > me.x ? to_ball > to_b && to_a > to_ball : to_ball > to_a && to_b > to_ball) return false;

    const Vec3& speed = At<Vec3>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A57720, ball));
    if (std::sqrt(speed.y * speed.y + speed.x * speed.x + speed.z * speed.z) * n.kmh > n.hard_shot) return false;

    if (!pes::CallFromPesFrame<bool>(s, pes_fn_1406B4580, At<uint64_t>(ask.asker + kAskerMotions), kClaimMotion, ball, ask.query,
                                     ask.result)) {
      const int32_t motion_frames = At<int32_t>(ask.result + kResultFrames);
      const int32_t first = At<int32_t>(ask.result + kResultFirst);
      if (motion_frames < 0) return false;
      if (first == 8) {
        const auto later = [&] { return At<Vec3>(ball_at(At<uint32_t>(ask.at) + 1)).y; };
        if (later() > n.very_high || (n.level > std::fabs(later() - At<float>(ask.query + kQueryPoint + 4)) && later() > n.high))
          At<int32_t>(ask.high) = 2;
      }
      if (motion_frames + ask.lead > limit && uint32_t(first) <= 1) {
        At<int32_t>(ask.frames) = At<int32_t>(ask.at) - ask.lead;
        At<uint8_t>(ask.runs) = 1;
        At<uint8_t>(ask.called) = 1;
        return false;
      }
      if (uint32_t(first) - 4 > 1 && uint32_t(first) - 10 > 1) return false;
      if (At<int32_t>(ask.at) <= int32_t(uint32_t(pes::CallFromPesFrame<int>(s, pes_fn_141E532E0)) >> 1)) return false;
      // A ball faster than he runs, drawing away from his run.
      const float mine = pes::CallFromPesFrame<float>(s, pes_fn_140477130, body);
      const float its = pes::CallFromPesFrame<float>(s, pes_fn_140A57650, ball, At<uint32_t>(ask.at));
      if (pes::CallFromPesFrame<float>(s, pes_fn_14042D470, its) > mine) {
        const uint32_t now = At<uint32_t>(ask.at);
        const Vec3& runs = At<Vec3>(body + kMotionVelocity);
        const auto apart = [&](uint32_t when, float more) {
          const float t = float(when);
          const float x = t * runs.x + me.x, z = t * runs.z + me.z;
          const Vec3 there = At<Vec3>(ball_at(when));
          const float dx = x - there.x, dz = z - there.z;
          return (dz * dz + dx * dx) + more;
        };
        const float at_frame = apart(now, n.apart_more);
        if (apart(now + 1, 0.0f) >= at_frame) {
          At<uint8_t>(ask.called) = 1;
          return false;
        }
      }
      if (first != 5 && first != 11) return false;
      if (pes::CallFromPesFrame<float>(s, pes_fn_140481B00, body + kMotionFacingAt, to_ball) > n.turned_from_ball)
        At<uint8_t>(ask.called) = 1;
      return false;
    }
  }

  if (At<int32_t>(ask.result + kResultFrames) < 0 || limit > 0) return false;
  At<uint8_t>(ask.runs) = 0;
  {
    const uint32_t frames = At<uint32_t>(ask.frames);
    bool move = frames > 0xF9;
    if (!move) {
      const float was = At<Vec3>(ball_at(frames)).z;
      const float would = At<Vec3>(ball_at(At<uint32_t>(ask.at) - uint32_t(ask.lead))).z;
      move = std::fabs(would) > std::fabs(was);
    }
    if (move) At<int32_t>(ask.frames) = At<int32_t>(ask.at) - ask.lead;
  }
  const float angle = At<float>(ask.result + kResultAngle);
  const float rival = pes::CallFromPesFrame<float>(s, pes_fn_140A4DCC0, teams, side ^ 1, man);
  const Vec3& from = At<Vec3>(ask.from);
  if (rival > n.far_man) {
    if (0.0f > from.z ? 90.0f > angle || angle > 270.0f : angle > 90.0f && 270.0f > angle) return false;
    if (0.0f > from.x ? angle > 180.0f : 180.0f > angle) return false;
  }
  const Vec3& ball_point = At<Vec3>(point);
  if (rival > n.very_far_man) {
    const Vec3& me = At<Vec3>(body + kMotionPosition);
    const float dx = me.x - ball_point.x, dz = me.z - ball_point.z;
    if (dz * dz + dx * dx > n.near_squared) return false;
  }
  const uint64_t gifts = pes::CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0,
                                                         pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), uint32_t(man)));
  const float height = float(At<uint8_t>(gifts + kGiftsHeight)) / n.height_scale;
  const float reach = pes::CallFromPesFrame<float>(s, pes_fn_140A6D400, 6, height);
  if (reach >= ball_point.y) {
    // He can head it: not when the nearest of theirs stands in the way he would go.
    const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
    const int opponents = side ^ 1;
    const uint64_t list = analysis + kNearestOfMan + (man < 22 ? kNearestBytesOfMan * int64_t(man) : 0);
    const int32_t nearest = At<int32_t>(list + kSideBytes * uint64_t(opponents));
    const float to_nearest = pes::CallFromPesFrame<float>(s, pes_fn_140439FE0, analysis, man, nearest);
    if (n.nearest_in_line > std::fabs(pes::CallFromPesFrame<float>(s, pes_fn_14043A0A0, to_nearest, angle))) return false;
  }
  At<int32_t>(ask.frames) = At<int32_t>(ask.at) - ask.lead;
  At<uint8_t>(ask.called) = 1;
  return true;
}

}  // namespace pes::keeper_claim
