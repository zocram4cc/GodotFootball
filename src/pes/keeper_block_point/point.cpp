// UNPROVEN: not built, not compared. The arithmetic keeps PES's order of operations.
#include "point.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(140A489F0) X(14124DAD0) X(141E532D0) X(141E532E0) X(140A6CF70) X(140A90FD0) X(140A6C6D0) X(140A92D40)       \
  X(14043A0A0) X(140A627E0) X(140A48910) X(140A6E340) X(140A92C80) X(140A92950) X(140A8F7C0) X(140A90C20) X(140477130) X(140A6D400)       \
  X(140481B00) X(140470EB0) X(140A57450) X(14046F230) X(140439EF0) X(1406B3C50) X(140581B70) X(1406B4580) X(140A3E190)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::keeper_block_point {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

constexpr uint64_t kAskerMan = 0x04, kAskerTeams = 0x38, kAskerMotions = 0x40;
constexpr uint64_t kCardHasFrame = 0x1329, kCardFrame = 0x132C;  // of his card (0x140A489F0), not of the asker: PES holds both in one register in turn
constexpr uint64_t kTeamForward = 0x254;
constexpr uint64_t kBallManOfAnalysis = 0x2483C, kListOfAnalysis = 0x24840, kListBytes = 0x58;  // of the analysis (OPEN)
constexpr uint64_t kTeamsEvents = 0xE0;
constexpr uint64_t kFieldHalfLength = 0x00, kFieldGoalHalfWidth = 0x08, kFieldBarHeight = 0x0C;
constexpr uint64_t kMotionFacingAt = 0x554, kMotionVelocity = 0x574, kMotionFramesIn = 0x1A, kMotionContactFrame = 0x1C;
constexpr uint64_t kGiftsBlock = 0x16, kGiftsHeight = 0x31;  // abilities of the man in the match
constexpr uint64_t kQueryPoint = 0x44, kQueryFrom = 0x50, kQueryRuns = 0x5C, kQueryFacing = 0x68, kQueryZero = 0x6C, kQueryFrames = 0x6E,
                   kQueryToTheBall = 0x70;  // of the record 0x140581B70 sets up
constexpr uint64_t kResultWhy = 0x00, kResultZero = 0x04, kResultKind = 0x18, kResultWay = 0x1C;
constexpr int kBlockMotion = 0x3D;   // the motion group asked of 0x1406B4580
constexpr int kShoots4 = 4;          // motion kind 4 (INF: a shot)
constexpr float kDegrees = 57.2957763671875f, kTurn = 6.2831854820251465f;

const Numbers& n = kPes;

float Wrap360(float a) {
  if (0.0f > a) return a + 360.0f;
  return a >= 360.0f ? a - 360.0f : a;
}
float Wrap180(float a) {
  if (std::fabs(a) > 180.0f) a -= (0.0f > a ? -1.0f : 1.0f) * 360.0f;
  return a;
}
float Distance(float ax, float az, float bx, float bz) { return std::sqrt((az - bz) * (az - bz) + (ax - bx) * (ax - bx)); }

struct Ask {
  PesState& s;
  uint64_t teams, ball;

  uint64_t Body(uint32_t man) const { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man); }
  uint64_t Motion(uint32_t man) const { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), man); }
  uint64_t Gifts(uint32_t man) const {
    return pes::CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), man));
  }
  int FramesASecond() const { return pes::CallFromPesFrame<int>(s, pes_fn_141E532E0); }
  const Vec3& BallAt(uint32_t frame) const { return At<Vec3>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, frame)); }
  // The angle of the way from (fx, fz) to (tx, tz) in degrees, 0 to 360; 0 for the same point.
  float Bearing(float fx, float fz, float tx, float tz) const {
    if (tz == fz && tx == fx) return 0.0f;
    float a = pes::CallFromPesFrame<float>(s, pes_fn_140A92D40, tx - fx, tz - fz);
    if (0.0f > a) a += kTurn;
    return a * kDegrees;
  }
  float Turned(float a, float b) const { return pes::CallFromPesFrame<float>(s, pes_fn_14043A0A0, a, b); }
  float Reach(int which, float height) const { return pes::CallFromPesFrame<float>(s, pes_fn_140A6D400, which, height); }
  void Move(float (&point)[4], float degrees, float length) const {
    float angle[4] = {degrees};
    pes::CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(point), AddressOf(angle), length);
  }
  void Move(Vec3& point, float degrees, float length) const {
    float at[4] = {point.x, point.y, point.z, 0};
    Move(at, degrees, length);
    point = {at[0], at[1], at[2]};
  }
  void Aim(Vec3& point, float degrees, float length) const {  // 0x140470EB0: the point moved so far at that angle
    float at[4] = {point.x, point.y, point.z, 0};
    pes::CallFromPesFrame(s, pes_fn_140470EB0, AddressOf(at), degrees, length);
    point = {at[0], at[1], at[2]};
  }
};

// PES's question whether a motion of his does it, with what the block needs. Returns PES's answer; `why` and the rest of the result are left.
bool AskTheMotions(Ask& a, uint64_t asker, uint64_t body, int32_t frames, const Vec3& point, uint8_t to_the_ball, uint8_t (&result)[0x160]) {
  alignas(16) uint8_t query[0x150] = {};
  pes::CallFromPesFrame(a.s, pes_fn_1406B3C50, AddressOf(result));
  pes::CallFromPesFrame(a.s, pes_fn_140581B70, AddressOf(query));
  const uint64_t q = AddressOf(query);
  At<Vec3>(q + kQueryPoint) = point;
  At<uint16_t>(q + kQueryFrames) = uint16_t(frames);
  At<uint8_t>(q + kQueryToTheBall) = to_the_ball;
  At<Vec3>(q + kQueryFrom) = At<Vec3>(body + kMotionPosition);
  At<uint32_t>(q + kQueryFacing) = At<uint32_t>(body + kMotionFacingAt);
  At<Vec3>(q + kQueryRuns) = At<Vec3>(body + kMotionVelocity);
  At<uint16_t>(q + kQueryZero) = 0;
  At<uint32_t>(AddressOf(result) + kResultZero) = 0;
  return pes::CallFromPesFrame<bool>(a.s, pes_fn_1406B4580, At<uint64_t>(asker + kAskerMotions), kBlockMotion, a.ball, q, AddressOf(result));
}

}  // namespace

bool Find(PesState& s, int32_t& frames, uint64_t asker, Vec3& point, uint8_t& to_the_ball, uint8_t& to_a_spot) {
  const int32_t man = At<int32_t>(asker + kAskerMan);
  const int side = man >= 11 && man < 22;
  Ask a{s, At<uint64_t>(asker + kAskerTeams), 0};
  const uint64_t analysis = At<uint64_t>(a.teams + kTeamsAnalysis);
  const uint64_t team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  const uint64_t body = a.Body(uint32_t(man));
  const Vec3& me = At<Vec3>(body + kMotionPosition);
  point = me;

  const float ability = float(At<uint8_t>(a.Gifts(uint32_t(man)) + kGiftsBlock));
  const float skill = n.skill_from >= ability ? 0.0f : ability >= n.skill_full ? 1.0f : (ability - n.skill_from) / 59.0f;
  const uint64_t card = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), man);
  const float height = float(At<uint8_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, card) + kGiftsHeight)) / n.height_scale;
  to_the_ball = 0;
  to_a_spot = 0;

  a.ball = At<uint64_t>(Main() + kMainBall);
  uint32_t look = uint32_t(int64_t(pes::CallFromPesFrame<float>(s, pes_fn_141E532D0) / n.ball_look));
  if (look > uint32_t(a.FramesASecond()) / 6) look = uint32_t(a.FramesASecond()) / 6;
  float soon[4] = {};
  *reinterpret_cast<Vec3*>(soon) = a.BallAt(look);
  float goal[4] = {-(float(At<int8_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamForward)) *
                     (At<float>(field + kFieldHalfLength) + n.goal_behind)),
                   0, 0, 0};
  float crossing[4] = {};
  pes::CallFromPesFrame(s, pes_fn_140A90FD0, AddressOf(crossing), AddressOf(soon), AddressOf(goal), body + kMotionPosition);
  const float line_x = crossing[1] > 0.0f ? crossing[0] : soon[0];
  const float line_z = crossing[1] > 0.0f ? crossing[2] : soon[2];
  const uint32_t eighth = uint32_t(a.FramesASecond()) >> 3;
  point.y = At<float>(field + kFieldBarHeight) * 0.5f;

  float run[4] = {};
  const Vec3& velocity = At<Vec3>(pes::CallFromPesFrame<uint64_t>(
      s, pes_fn_140A6C6D0, body, AddressOf(run), n.slow_run / pes::CallFromPesFrame<float>(s, pes_fn_141E532D0)));
  float run_way = 0;
  if (velocity.x != 0 || velocity.z != 0) {
    run_way = pes::CallFromPesFrame<float>(s, pes_fn_140A92D40, velocity.x, velocity.z);
    if (0.0f > run_way) run_way += kTurn;
    run_way = Wrap360(run_way * kDegrees);
  }

  uint32_t carrier = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, a.teams, 0);
  if (!IsPlayer(carrier)) carrier = At<uint32_t>(analysis + kBallManOfAnalysis);

  // Whose motion says when the ball is played, and whether the ball comes at him from behind.
  uint32_t idx = eighth;
  bool from_behind = false, shot_coming = false;
  if (IsPlayer(carrier)) {
    const int carrier_side = carrier >= 11;
    if (carrier_side != side) {
      if (At<int8_t>(a.Motion(carrier) + 1) == kShoots4 && At<uint16_t>(a.Motion(carrier) + kMotionContactFrame) > 0) {
        const uint64_t first = a.Motion(carrier);
        if (At<uint16_t>(first + kMotionFramesIn) < At<uint16_t>(a.Motion(carrier) + kMotionContactFrame)) {
          const uint64_t does = a.Motion(carrier);
          idx = uint8_t(At<uint8_t>(does + kMotionContactFrame) - At<uint8_t>(does + kMotionFramesIn));
          shot_coming = true;
        }
      }
    }
    if (!shot_coming) from_behind = carrier_side == side || At<uint8_t>(card + kCardHasFrame) != 0;
  } else {
    carrier = At<uint32_t>(analysis + kListOfAnalysis + kListBytes * uint64_t(side ^ 1));
  }

  const Vec3 runs = At<Vec3>(body + kMotionVelocity);
  if (from_behind) {
    const float facing = At<float>(body + kMotionFacingAt);
    float buffer[4] = {}, polar[4] = {};
    const uint64_t way = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A57450, a.ball, AddressOf(buffer), 0);
    const float ball_way = At<float>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_14046F230, way, AddressOf(polar)));
    const float turned = a.Turned(facing, ball_way);
    if (std::fabs(turned) > 120.0f) {
      uint32_t at = eighth;
      if (At<uint8_t>(card + kCardHasFrame) != 0) {
        at = At<uint8_t>(card + kCardFrame);
        const float to_ball = pes::CallFromPesFrame<float>(s, pes_fn_140439EF0, body + kMotionPosition,
                                                           pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, a.ball, at));
        if (0.0f > a.Turned(facing, to_ball) * turned && uint8_t(at) < 0xFA) {  // the first frame the ball is on his side
          for (uint8_t i = uint8_t(at); i < 0xFA; ++i) {
            const Vec3 ball = a.BallAt(i);
            const float off = a.Turned(facing, a.Bearing(me.x, me.z, ball.x, ball.z));
            if (off * turned > 0.0f) {
              at = i;
              if (!(1.0f > std::fabs(off))) break;
            } else if (i > uint32_t(a.FramesASecond())) {
              break;
            }
          }
        }
      }
      const uint32_t when = uint8_t(at) == 0 ? 1 : uint8_t(at);
      point = a.BallAt(when);
      frames = int32_t(when);
      to_the_ball = 1;
      const float of_me = a.Bearing(point.x, point.z, me.x, me.z);
      const uint64_t him = a.Body(carrier);
      const Vec3& other = At<Vec3>(him + kMotionPosition);
      const float of_him = a.Bearing(point.x, point.z, other.x, other.z);
      if (n.carrier_in_line > std::fabs(a.Turned(of_me, of_him))) {
        const float mx = point.x - me.x, mz = point.z - me.z;
        const Vec3& again = At<Vec3>(a.Body(carrier) + kMotionPosition);
        const float hx = point.x - again.x, hz = point.z - again.z;
        if (mz * mz + mx * mx > hz * hz + hx * hx) to_the_ball = 0;
      }
      to_a_spot = 1;
      alignas(16) uint8_t result[0x160] = {};
      if (AskTheMotions(a, asker, body, frames, point, to_the_ball, result)) return true;
      return At<int32_t>(AddressOf(result) + kResultWhy) == 0;
    }
    idx = eighth;
  }

  // The ball is played from in front of him.
  if (IsPlayer(carrier)) {
    const uint64_t does = a.Motion(carrier);
    if (pes::CallFromPesFrame<bool>(s, pes_fn_140A6E340, int(At<int8_t>(does + 1))) &&
        At<uint16_t>(does + kMotionContactFrame) > At<uint16_t>(does + kMotionFramesIn))
      idx = uint8_t(uint8_t(At<uint16_t>(does + kMotionContactFrame)) - uint8_t(At<uint16_t>(does + kMotionFramesIn)));
  }
  const uint32_t when = uint8_t(idx);
  const uint64_t ball_then = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, a.ball, when);
  const Vec3& ball = At<Vec3>(ball_then);
  const float from_ball = Distance(ball.x, ball.z, me.x, me.z);
  frames = int32_t(when + uint8_t(int64_t(from_ball * n.reach_per_metre)));
  const float ahead = float(when);
  point = {ahead * runs.x + me.x, ahead * runs.y + me.y, ahead * runs.z + me.z};
  const float f = float(At<int8_t>(team + kTeamForward));
  const float half_length = At<float>(field + kFieldHalfLength), goal_half = At<float>(field + kFieldGoalHalfWidth);
  float post_a[4] = {-(half_length * f), 0, f * goal_half, 0}, post_b[4] = {-(half_length * f), 0, f * goal_half * -1.0f, 0};
  const float behind_x = -((half_length + 1.0f) * f);
  const float to_a = a.Bearing(ball.x, ball.z, post_a[0], post_a[2]);
  const float to_b = a.Bearing(ball.x, ball.z, post_b[0], post_b[2]);
  const float to_me = a.Bearing(ball.x, ball.z, ahead * runs.x + me.x, ahead * runs.z + me.z);
  const float off_a = std::fabs(a.Turned(to_a, to_me)), off_b = std::fabs(a.Turned(to_b, to_me));
  uint8_t nearer_b = off_a > off_b;
  if (n.on_the_post_side > std::fabs(a.Turned(off_a, off_b))) nearer_b = f * me.z > 0.0f;

  const float ball_to_me = Distance(ball.x, ball.z, me.x, me.z);
  const float to_behind = a.Bearing(ball.x, ball.z, behind_x, 0.0f);
  const float ball_sees_me = a.Bearing(ball.x, ball.z, me.x, me.z);
  const float off = a.Turned(to_behind, ball_sees_me);
  const float aside = std::fabs(pes::CallFromPesFrame<float>(s, pes_fn_140A92C80, off, ball_to_me));
  const bool off_line = std::fabs(off) > n.in_line;
  {
    float spot[4] = {me.x, me.y, me.z, 0};
    const float square = to_behind - (0.0f > off ? -1.0f : 1.0f) * n.square;
    const float back = ball_sees_me + n.back;
    const float by = std::fabs(a.Turned(square, back)) / n.turn_share;
    const float way = pes::CallFromPesFrame<float>(s, pes_fn_140A92950, square, back, by);
    a.Move(spot, Wrap360(way), aside);
    a.Move(spot, Wrap360(way), aside * n.half);
    point = {spot[0], spot[1], spot[2]};
  }
  if (std::fabs(point.x) > half_length + 0.0f) point.x = (0.0f > point.x ? -1.0f : 1.0f) * (half_length + 0.0f);
  {
    float t0[4] = {}, t1[4] = {}, post[4];
    std::memcpy(post, nearer_b ? post_a : post_b, sizeof post);
    if (pes::CallFromPesFrame<bool>(s, pes_fn_140A90C20, AddressOf(t0), AddressOf(t1), body + kMotionPosition, AddressOf(point), ball_then,
                                    AddressOf(post)) &&
        t0[0] >= 0.0f && 1.0f >= t0[0] && t1[0] >= 0.0f && 1.0f >= t1[0]) {
      const float x = (point.x - me.x) * t0[0] + me.x - point.x, z = (point.z - me.z) * t0[0] + me.z - point.z;
      const float past = std::sqrt(z * z + x * x);
      if (past > n.past_the_run) a.Move(point, run_way, -past);
    }
  }

  const float to_ball = a.Bearing(me.x, me.z, ball.x, ball.z);
  const float run_off = std::fabs(Wrap180(Wrap360(to_ball) - run_way));
  const float facing = At<float>(body + kMotionFacingAt);
  const float facing_off = std::fabs(Wrap180(facing - Wrap360(to_ball)));
  const float speed = pes::CallFromPesFrame<float>(s, pes_fn_140477130, body);
  const float fast = n.speed_low >= speed ? 0.0f : speed >= n.speed_full ? 1.0f : (speed - n.speed_low) / n.speed_low;
  const float cone = n.run_cone - fast * n.run_cone_less;
  const float to_point = a.Bearing(me.x, me.z, point.x, point.z);
  const float jump = a.Reach(4, height);
  const bool shot = IsPlayer(carrier) && At<int8_t>(a.Motion(carrier) + 1) == kShoots4;
  const float reach = jump > point.y && !shot ? n.reach_high : n.reach;

  if (!off_line && from_ball > n.near_least && cone >= run_off && from_ball > reach && n.facing_most > facing_off) {
    to_the_ball = 1;
    point = me;
    float length = std::max(n.length_least, std::min(n.length_most, from_ball * skill));
    const bool aside_of_post = nearer_b != 0;
    if (ball.y > n.ball_off_ground) {
      const float r7 = a.Reach(7, height), r6 = a.Reach(6, height), r5 = a.Reach(5, height);
      const float high = (r6 + r7) * 0.5f;
      point.y = ball.y;
      if (ball.y > n.high_most) point.y = n.high_most;
      if (length > n.long_block && high > point.y && point.y > r5) point.y = r5;
      const float by = f * n.turn_by;
      a.Aim(point, aside_of_post ? facing + by : facing - by, length * 0.5f);
    } else {
      float run_cell[4] = {run_way};
      if (uint8_t(idx) != 0 && 2.0f > from_ball &&
          n.facing_aim > pes::CallFromPesFrame<float>(s, pes_fn_140481B00, AddressOf(run_cell), facing) && n.facing_to_aim > facing_off) {
        to_the_ball = 0;
        a.Aim(point, pes::CallFromPesFrame<float>(s, pes_fn_140A92950, facing, to_point, n.aim_step), length);
      } else {
        a.Aim(point, to_ball, length);
      }
    }
    // PES asks who has the ball again, and for the last event when nobody does; it reads neither.
    if (!IsPlayer(pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, a.teams, 0)))
      pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(a.teams + kTeamsEvents), 0);
  } else {
    point.y = from_ball / n.low_divisor;
    if (ball.y > n.ball_off_ground) point.y = ball.y;
    const float of_point = a.Bearing(me.x, me.z, point.x, point.z);
    const float turn = pes::CallFromPesFrame<float>(s, pes_fn_140481B00, body + kMotionFacingAt, of_point);
    const float off_spot = Distance(me.x, me.z, line_x, line_z);
    if (n.on_the_spot > off_spot) {
      point.x = me.x;
      point.z = me.z;
      a.Move(point, Wrap360(to_ball), std::min(from_ball * n.spot_share, n.spot_most));  // in this order a NaN stays, as PES
    } else if (!(turn > n.turn_most) && !(off_spot > n.off_spot_most)) {
      point.x = me.x;
      point.z = me.z;
      a.Aim(point, to_ball, std::min(from_ball, n.spot_most));
    }
    to_a_spot = 1;
  }

  if (to_the_ball != 0) {
    const float stand = a.Reach(2, height);
    if (frames <= int32_t(uint32_t(a.FramesASecond()) >> 1) && stand > point.y && n.stand_within > from_ball) point.y = stand;
  }
  if (std::fabs(point.x) > half_length + 0.0f) point.x = (0.0f > point.x ? -1.0f : 1.0f) * (half_length + 0.0f);

  alignas(16) uint8_t result[0x160] = {};
  if (AskTheMotions(a, asker, body, frames, point, to_the_ball, result)) return true;
  const uint64_t r = AddressOf(result);
  if (At<int32_t>(r + kResultWhy) != 0) return false;
  if (At<uint16_t>(r + kResultKind) != 0) return true;
  if (At<uint16_t>(r + kResultWay) == 2) return true;
  return !(from_ball > n.give_up_beyond);
}

}  // namespace pes::keeper_block_point
