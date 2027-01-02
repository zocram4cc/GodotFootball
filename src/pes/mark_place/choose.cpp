// 0x140623750: the place against the man he marks. From the point so far from where that man will be, toward our goal (or, at a set piece, a
// step goal side of him), then blended with his place in the formation by 0x140625E00 and 0x1406276B0 (both still translated). The numbers are
// in numbers.hpp. The arithmetic keeps PES's order of operations, so the results are the same bit for bit.
#include <algorithm>
#include <cmath>

#include "numbers.hpp"
#include "place.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(14124DAD0) X(140A63950) X(141E5D4C0) X(141E532D0) X(141E532E0) X(140625A70)        \
  X(140A6C990) X(140A63880) X(140A57800) X(140A533A0) X(140622490) X(1406216A0) X(1423E7FD0) X(140A43180) X(14234E8E0) X(140A62780)       \
  X(14046F230) X(140A92C80) X(140A92D40) X(140A627E0) X(140A6E320) X(140A58320) X(140481B00) X(1405A4830) X(1406228E0) X(14062C400)       \
  X(140625B60) X(140A74EC0) X(140A71500) X(14043A0A0) X(140A62180) X(140A40BD0) X(140A603C0) X(140510B50) X(140510A70) X(140A4DB20)       \
  X(140A90D30) X(140625E00) X(1406276B0) X(140A62690) X(140A3E190) X(140A907C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::mark_place {

using namespace pes::carrier;
using namespace pes::defence;
using marking::Marking;
using marking::Side;

namespace {

// Of the analysis (teams +0x18).
constexpr uint64_t kOwnLine = 0x44, kOwnLineBytes = 0x14, kBallAhead = 0x2482C;  // our line's x a side; where the ball will be
// Of a side's list of its men by depth (0x140A71500): where a side's list starts, and its deepest and second deepest man.
constexpr uint64_t kDepthListBytes = 0x58, kDeepest = 8, kSecondDeepest = 0x10;
// Of the shape (match's team +0xC48).
constexpr uint64_t kShapeLines = 0x7B88, kShapeDeepLine = 0x7B14, kShapeDeepSpare = 0x7B28;  // a man's line; two of the back line's numbers
// Of the team as ordered.
constexpr uint64_t kTeamHeld = 0x613, kTeamCushion = 0xB8C4, kTeamRates = 0xB834, kTeamSpecial = 0xB8D0;
constexpr uint64_t kTeamPressTimerOn = 0xA53C, kTeamPressTimer = 0xA544, kTeamAttackLevel = 0xB8A4, kTeamNoRetreat = 0xC12A;
constexpr uint64_t kTeamHeadingDeg = 0x250, kTeamMainMan = 0x78;
// Of the match.
constexpr uint64_t kMatchSpot = 0x155C, kMatchTaker = 0x173C, kMatchGoalKickStep = 0x14C4, kMatchPossessionWon = 0x14C8;
constexpr uint64_t kMainMode = 0x3B0;
// Of the field.
constexpr uint64_t kHalfLength = 0x00, kHalfWidth = 0x04, kGoalAreaLine = 0x10, kGoalAreaHalf = 0x14, kBoxLine = 0x18, kBoxHalf = 0x1C,
                   kSpotLine = 0x20;
constexpr uint64_t kGiftSpeed = 0x27;
constexpr uint64_t kMotionVelocity = 0x574;  // metres a tick
constexpr uint64_t kMotionFlags = 0x08, kMotionGoesAt = 0x124, kMotionKindAt = 0x40;  // of what the body does
constexpr uint64_t kPlayerAim = 0x12B0;  // of the player: a point he is after (x, -, z)
constexpr uint64_t kEventRestart = 0x1C;

constexpr int kInstructionOwnLine = 11, kInstructionMarkTight = 12, kInstructionHold = 13, kInstructionMan = 14;  // 0x140A63950
constexpr int kTeamPressuring = 6;                          // 0x140A62180
constexpr int kLevelRoom = 0xB;                             // 0x140A603C0: the level's addition to the room
constexpr int kMarkingTable = 0xBC;                         // 0x141E5D4C0
constexpr int kThrowIn = 2, kGoalKick = 3, kCorner = 4, kFreeKick = 5;  // what the match restarts with
constexpr int kEventOfARestart = 3;                         // the ball's last event; its restart says which
constexpr int kRunUpOfKick = 0x20, kRunUpOfThrow = 0x26;    // motions of a man by the ball (INF)
constexpr int kModeNamingHim = 2;                           // what a mode at main +0x3B0 answers when it holds him to his man (OPEN)
constexpr uint32_t kNoMan = 255;

constexpr float kDegrees = 57.2957763671875f, kTurn = 6.2831854820251465f;
const Numbers& n = kPes;

float Sign(float x) { return 0.0f > x ? -1.0f : 1.0f; }
float Ramp(float x, float at_zero, float at_one) {  // 0 up to at_zero, 1 from at_one on
  if (at_zero >= x) return 0;
  return x >= at_one ? 1.0f : (x - at_zero) / (at_one - at_zero);
}
float Wrap360(float a) {
  if (0.0f > a) return a + 360.0f;
  return a >= 360.0f ? a - 360.0f : a;
}

// PES's questions, asked of the running match.
struct Pes {
  PesState& s;
  uint64_t teams;
  int ours;

  uint64_t Team(int which) const { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), which); }
  uint64_t Body(uint32_t m) const { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), m); }
  uint64_t Player(uint32_t m) const { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), m); }
  uint64_t Motion(uint32_t m) const { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), m); }
  uint64_t Gifts(uint32_t m) const { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, Player(m)); }
  bool Told(int instruction, uint32_t m) const { return pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, teams, ours, instruction, m); }
  float Fps() const { return pes::CallFromPesFrame<float>(s, pes_fn_141E532D0); }
  int FramesASecond() const { return pes::CallFromPesFrame<int>(s, pes_fn_141E532E0); }
  float Frames(float seconds) const { return float(uint32_t(int64_t(Fps() * seconds + 0.5f))); }
  bool SetPiece() const { return pes::CallFromPesFrame<bool>(s, pes_fn_140A533A0, teams, 0); }
  uint32_t Carrier() const { return pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0); }
  int SpeedLevel(uint32_t m) const { return pes::CallFromPesFrame<int>(s, pes_fn_140A58320, Player(m)); }
  // The x part of a step of `length` at `degrees`; 90 more gives the z part.
  float Along(float degrees, float length) const { return pes::CallFromPesFrame<float>(s, pes_fn_140A92C80, degrees, length); }
  // The bearing from one point to another in degrees, not yet brought into 0 to 360.
  float Bearing(float from_x, float from_z, float to_x, float to_z) const {
    if (to_z == from_z && to_x == from_x) return 0.0f;
    float a = pes::CallFromPesFrame<float>(s, pes_fn_140A92D40, to_x - from_x, to_z - from_z);
    if (0.0f > a) a += kTurn;
    return a * kDegrees;
  }
  float Apart(float a, float b) const { return std::fabs(pes::CallFromPesFrame<float>(s, pes_fn_14043A0A0, a, b)); }
  uint32_t SinceTheBallChanged() const {
    return pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A74EC0, At<uint64_t>(teams + kTeamsBallEvents), At<uint64_t>(Main() + kMainMatch));
  }
};

// What the place is worked out from: the man, his opponent and where that one will be, and what the side was told.
struct Marker {
  Pes pes;
  const Side& side;
  uint64_t team, record, who;
  uint32_t man, target;
  int k, opponents;
  uint8_t forward;
  float dir;  // toward their goal along x
  uint64_t match, field, analysis, shape, mine, his, doing, their_team;

  Vec3 ahead;               // where his man will be
  float run_x, run_z;       // and his run, metres a frame
  float goal_x, goal_z;     // our goal
  int restart;              // 0 in play
  uint32_t ball_man;
  bool tight, own_line, hold, danger, kick_coming, free_to_drop;
};

struct Point {
  float x, z;
};

// Where his man will be: a fifth of a second on, or where he stands if he does not run the way his body goes.
void TakeHimWhereHeStandsIfTurned(Marker& m, float (&run)[4], float goes) {
  float turned[4] = {};
  const float heading = At<float>(pes::CallFromPesFrame<uint64_t>(m.pes.s, pes_fn_14046F230, AddressOf(run), AddressOf(turned)));
  float off = heading - goes;
  if (std::fabs(off) > 180.0f) off -= Sign(off) * 360.0f;
  if (std::fabs(off) > n.turned_away) {
    m.ahead = At<Vec3>(m.his + kMotionPosition);
    m.run_x = m.pes.Along(goes, n.turned_step);
  }
}

// A man at full speed is taken to go on a little toward our goal, and sideways if the ball is about to be played to him.
void GiveAFullSpeedManARun(Marker& m, float run_across, float goes) {
  if (m.pes.SpeedLevel(m.target) != n.full_speed_level || At<uint8_t>(m.pes.Motion(m.target) + kMotionFlags) >> 3 & 1) return;
  const float heading = At<float>(m.pes.Team(m.opponents) + kTeamHeadingDeg);
  const Vec3& here = At<Vec3>(m.mine + kMotionPosition);
  if (n.facing_our_way > pes::CallFromPesFrame<float>(m.pes.s, pes_fn_140481B00, m.doing + kMotionGoesAt, heading)) {
    if (m.dir * m.run_x > n.least_run_forward && n.least_run_near > m.dir * m.ahead.x - m.dir * here.x && !(n.least_run < std::fabs(m.run_x)))
      m.run_x = m.dir * -n.least_run;
    if (n.slow_across > std::fabs(m.run_z) && std::fabs(m.ahead.z - here.z) > n.across_apart) m.run_z += run_across;
  }
  if ((m.tight || m.kick_coming) && n.slow_across > std::fabs(m.run_z)) m.run_z = m.pes.Along(goes + n.square, n.turned_step);
}

// The share of his run added at the end, in frames: half a second's, less near the corner of our box or behind the back line.
float RunShare(Marker& m, const Marking& marking, float rate) {
  const float per_frame = float(uint32_t(m.pes.FramesASecond())) / n.less_per_second;
  const float share = float(uint32_t(m.pes.FramesASecond())) * n.run_share_of_a_second;
  m.mine = m.pes.Body(m.man);
  const Vec3& here = At<Vec3>(m.mine + kMotionPosition);
  float less;
  {
    const float box = At<float>(At<uint64_t>(Main() + kMainField) + kBoxLine), x = m.dir * here.x;
    const float near = -box - n.less_full, far = n.less_none - box;
    less = near >= x ? 1.0f : x >= far ? 0.0f : (x - far) / (near - far);
  }
  if (m.pes.Told(kInstructionMan, m.target)) less = 1;
  less *= per_frame;
  if (At<int32_t>(m.shape + kShapeLines + 8 * m.k) == 0) {
    const float rated = rate / n.rate_percent * per_frame;
    less = rated > less ? rated : less;  // not std::max: a NaN goes PES's way
  }
  const float behind = Ramp(m.dir * marking.back_line_x - m.dir * here.x, 0, n.less_behind) * per_frame;
  return share - (behind > less ? behind : less);
}

// At their corner nobody stands within ten metres of the spot.
void KeepOffTheCorner(const Marker& m, Point& p) {
  if (m.restart != kCorner) return;
  const float kick_z = At<float>(m.match + kMatchSpot + 8), dx = At<float>(m.match + kMatchSpot) - p.x, dz = kick_z - p.z;
  const float room = n.corner_room * n.corner_room;
  if (room > dz * dz + dx * dx) p.z = kick_z - Sign(kick_z) * std::sqrt(room - std::fabs(dx) * std::fabs(dx));
}

// At a set piece: a step goal side of him, longer the nearer our box he is.
Point PlaceAtSetPiece(Marker& m) {
  const float spot_side = Sign(At<float>(m.match + kMatchSpot + 8)), his_side = Sign(m.ahead.z);
  float degrees;
  if (spot_side == his_side && n.in_front_of_goal > std::fabs(m.ahead.z)) {  // in front of goal on the kick's side
    float buffer[4] = {};
    degrees = At<float>(pes::CallFromPesFrame<uint64_t>(m.pes.s, pes_fn_140A4DB20, AddressOf(buffer), int(m.forward)));
    degrees = Wrap360(degrees + m.dir * (At<float>(m.match + kMatchSpot + 8) > 0.0f ? n.toward_kick : -n.toward_kick));
  } else {
    degrees = Wrap360(m.pes.Bearing(m.ahead.x, m.ahead.z, m.goal_x, m.goal_z));
  }
  const uint64_t pitch = At<uint64_t>(Main() + kMainField);
  const float box = At<float>(pitch + kBoxLine);
  float step = Ramp(m.dir * m.ahead.x, n.step_ramp_from - At<float>(pitch + kHalfLength), -box) * n.step_more + n.step_least;
  if (m.pes.SpeedLevel(m.target) >= n.fast_level) {
    const uint64_t him = m.pes.Player(m.target);
    const float to_aim = m.pes.Bearing(m.ahead.x, m.ahead.z, At<float>(him + kPlayerAim), At<float>(him + kPlayerAim + 8));
    if (n.making_for_goal > m.pes.Apart(to_aim, At<float>(m.their_team + kTeamHeadingDeg)))
      step = step > n.fast_at_goal ? step : n.fast_at_goal;
  }
  Point p;
  p.x = m.pes.Along(degrees, step) + m.ahead.x;
  degrees += n.square;
  p.z = m.pes.Along(degrees, step) + m.ahead.z;
  const uint64_t now = At<uint64_t>(Main() + kMainField);
  if (std::fabs(p.x) > At<float>(now + kHalfLength)) p.x = Sign(p.x) * At<float>(now + kHalfLength);
  if (std::fabs(p.z) > At<float>(now + kHalfWidth)) p.z = Sign(p.z) * At<float>(now + kHalfWidth);
  KeepOffTheCorner(m, p);
  return p;
}

// Near our goal, or while the team presses, or just after the ball changed: 1, and the room shrinks.
float HowTightByWhereHeIs(Marker& m, float his_x, uint8_t& attack) {
  float near_goal;
  {
    const float low = n.near_goal_from - At<float>(At<uint64_t>(Main() + kMainField) + kBoxLine);
    near_goal = low >= his_x ? 1.0f : his_x >= n.near_goal_from ? 0.0f : (his_x - n.near_goal_from) / (low - n.near_goal_from);
  }
  if (At<uint8_t>(m.team + kTeamPressTimerOn) != 0) {
    const uint32_t timer = At<uint32_t>(m.team + kTeamPressTimer);
    const float full = m.pes.Frames(n.press_full), from = m.pes.Frames(n.press_from), now = float(timer);
    const float pressed = !(from < now) ? 0.0f : !(now < full) ? 1.0f : (now - from) / (full - from);
    near_goal = pressed > near_goal ? pressed : near_goal;
  }
  attack = At<uint8_t>(m.team + kTeamAttackLevel);
  if (m.pes.SinceTheBallChanged() < uint32_t(m.pes.FramesASecond() * n.just_changed) &&
      At<int32_t>(m.match + kMatchPossessionWon + 4 * m.opponents) == 1)
    near_goal = 1;
  return near_goal;
}

// Our last man on the line keeps less room, by how far the next man is off the line.
void LessRoomForTheLastMan(Marker& m, float line, float& room) {
  const uint64_t lines = At<uint64_t>(m.pes.teams + kTeamsAnalysis);
  const auto nth_deepest = [&](uint64_t at) {  // of our men, as the analysis lists them
    const uint64_t list = pes::CallFromPesFrame<uint64_t>(m.pes.s, pes_fn_140A71500, lines, int(m.forward));
    return At<uint32_t>(list + (m.side.side < 2 ? kDepthListBytes * uint64_t(m.side.side) + at : 0));
  };
  const uint32_t last = nth_deepest(kDeepest);
  if (!IsPlayer(last)) return;
  const Vec3 place = At<Vec3>(m.pes.Body(last) + kMotionPosition);
  if (last != m.man || !(m.dir * line >= m.dir * place.x)) return;  // PES leaves at a place that is no number
  const uint32_t next = nth_deepest(kSecondDeepest);
  if (!IsPlayer(next)) return;
  const float gap = std::fabs(line - At<Vec3>(m.pes.Body(next) + kMotionPosition).x);
  const float share = n.next_man_near >= gap ? 0.0f : gap >= n.next_man_far ? 1.0f : (gap - n.next_man_near) / (n.next_man_far - n.next_man_near);
  if (!m.pes.Told(kInstructionMarkTight, kNoMan)) room += (n.last_man_room - room) * (share * n.percent) / n.percent;
}

// How far the man on the ball is turned from our man's opponent, and the squared distance between them.
float TurnedFromHim(Marker& m, uint32_t with_ball, float& squared) {
  const Vec3 from = At<Vec3>(m.pes.Body(with_ball) + kMotionPosition);
  const float facing = At<float>(m.pes.Body(with_ball) + kMotionFacing);
  const float to_him = m.pes.Bearing(from.x, from.z, m.ahead.x, m.ahead.z);
  const float off = m.pes.Apart(facing, to_him);
  squared = (m.ahead.x - from.x) * (m.ahead.x - from.x) + (m.ahead.z - from.z) * (m.ahead.z - from.z);
  return off;
}

// What the side was told, and how the man on the ball stands, changes the room.
void RoomByTheInstructions(Marker& m, uint32_t carrier, float& room) {
  const uint64_t lines = At<uint64_t>(m.pes.teams + kTeamsAnalysis);
  if (m.pes.Told(kInstructionOwnLine, kNoMan) && !m.kick_coming) {  // turned to him: 1 m
    if (IsPlayer(carrier)) {
      float unused;
      const float off = TurnedFromHim(m, carrier, unused);
      const float share = n.turned_full >= off ? 1.0f : off >= n.turned_none ? 0.0f : (off - n.turned_none) / -(n.turned_none - n.turned_full);
      room += share * n.percent * (n.held_room - room) / n.percent;
    }
  } else if (m.pes.Told(kInstructionMarkTight, kNoMan) && m.danger) {  // turned to him from far off: more
    uint32_t with_ball = m.pes.Carrier();
    if (!IsPlayer(with_ball)) with_ball = At<uint32_t>(m.pes.Team(m.opponents) + kTeamMainMan);
    if (!IsPlayer(with_ball)) return;
    float squared;
    const float off = TurnedFromHim(m, with_ball, squared);
    const float open = n.watched_full >= off ? 1.0f
                       : off >= n.watched_none ? 0.0f
                                               : (off - n.watched_none) / -(n.watched_none - n.watched_full);
    const float distance = std::sqrt(squared);
    const float far = n.watched_near >= distance ? 0.0f
                      : distance >= n.watched_far ? 1.0f
                                                  : (distance - n.watched_near) / (n.watched_far - n.watched_near);
    const float box = At<float>(m.field + kBoxLine), ball_x = m.dir * At<float>(lines + kBallAhead), low = -box - n.ball_low,
                high = n.ball_high - box;
    const float upfield = low >= ball_x ? 0.0f : ball_x >= high ? 1.0f : (ball_x - low) / (high - low);
    room += upfield * far * open * n.watched_room;
  } else if (m.hold) {
    room = n.held_room;
  } else if (pes::CallFromPesFrame<int>(m.pes.s, pes_fn_140A62180, m.pes.teams, int(m.man >= uint32_t(kTeamSize) && m.man < 22),
                                        kTeamPressuring) != 0) {
    room += n.pressing_room;
  }
}

// A fast man making for our goal is given room; so is a man faster than his marker, near our goal.
void RoomForAFasterMan(Marker& m, float his_x, float& room) {
  if (m.pes.SpeedLevel(m.target) >= n.fast_level) {
    const uint64_t him = m.pes.Player(m.target);
    const float to_aim = m.pes.Bearing(m.ahead.x, m.ahead.z, At<float>(him + kPlayerAim), At<float>(him + kPlayerAim + 8));
    if (n.making_for_goal > m.pes.Apart(to_aim, At<float>(m.their_team + kTeamHeadingDeg))) {
      const float box = -At<float>(m.field + kBoxLine);
      const float fast = Ramp(his_x, box - n.fast_ramp, box) * n.fast_room_more + n.fast_room_least;
      room = fast > room ? fast : room;
    }
  }
  const uint8_t mine_speed = At<uint8_t>(m.pes.Gifts(m.man) + kGiftSpeed);
  const float faster = float(int(At<uint8_t>(m.pes.Gifts(m.target) + kGiftSpeed)) - int(mine_speed));
  const float share = 0.0f >= faster ? 0.0f : faster >= float(n.slower_by) ? 1.0f : faster / float(n.slower_by);
  const float depth = Ramp(m.dir * At<Vec3>(m.his + kMotionPosition).x, -At<float>(m.field + kBoxLine), -At<float>(m.field + kSpotLine));
  if (m.danger) room += depth * share * n.slower_room;
}

// At a free kick near our box he stays close; closer still, no more, while a man by the ball runs up.
void RoomAtAFreeKick(Marker& m, float line, float his_x, float& room) {
  if (m.restart != kFreeKick || !(pes::CallFromPesFrame<bool>(m.pes.s, pes_fn_140510B50, m.pes.teams) || m.pes.SetPiece())) return;
  if (n.free_kick_near - At<float>(m.field + kBoxLine) > his_x && n.free_kick_wide > std::fabs(line - m.ahead.x))
    room = room < n.free_kick_room ? room : n.free_kick_room;
  for (int i = 0; i < 2; ++i) {
    const uint32_t taker = At<uint32_t>(m.match + kMatchTaker + 4 * i);
    if (!IsPlayer(taker)) continue;
    const int kind = At<int8_t>(m.pes.Motion(taker) + 1);
    if (kind != kRunUpOfKick && kind != kRunUpOfThrow) continue;
    if (pes::CallFromPesFrame<bool>(m.pes.s, pes_fn_140510A70, m.pes.teams, uint32_t(int64_t(m.pes.Fps() * n.taker_seconds + 0.5f))))
      room += n.taker_room;
    break;
  }
}

// The room goal side of him, metres: 6 upfield down to 2 near our goal, then by the line, the man on the ball, the level and his speed.
float RoomGoalSide(Marker& m, uint32_t carrier, float line, float his_x, uint8_t& attack) {
  float room = n.room_upfield - HowTightByWhereHeIs(m, his_x, attack) * n.room_less_near_goal;
  LessRoomForTheLastMan(m, line, room);
  RoomByTheInstructions(m, carrier, room);
  float level_cell[4] = {};
  const uint64_t of_level = pes::CallFromPesFrame<uint64_t>(m.pes.s, pes_fn_140A40BD0, m.pes.Team(m.side.side), AddressOf(level_cell));
  room += pes::CallFromPesFrame<float>(m.pes.s, pes_fn_140A603C0, of_level, kLevelRoom);
  const uint64_t lines = At<uint64_t>(m.pes.teams + kTeamsAnalysis);
  if (m.tight && (!m.danger || m.dir * At<float>(lines + kBallAhead) > his_x + n.ball_far_upfield || !m.free_to_drop)) room = n.stuck_to;
  if (At<int32_t>(m.match + kMatchRestart) == kGoalKick && At<int32_t>(m.match + kMatchGoalKickStep) == 1) room = n.stuck_to;
  RoomForAFasterMan(m, his_x, room);
  RoomAtAFreeKick(m, line, his_x, room);
  return room;
}

// A man in a line does not drop behind it: the place is where the way from the ball to his man crosses the line.
void HoldTheLine(Marker& m, int his_line, float his_x, uint8_t attack, Point& p) {
  const uint64_t lines = At<uint64_t>(m.pes.teams + kTeamsAnalysis);
  const float spare = At<float>(m.shape + kShapeDeepSpare);
  float depth = At<float>(m.shape + kShapeDeepLine) - pes::CallFromPesFrame<float>(m.pes.s, pes_fn_140625A70, m.who) * m.dir;
  float ball_depth = m.dir * At<float>(lines + kBallAhead) - spare;
  if (depth > 0.0f && (attack >= n.attack_level_high || m.hold)) {  // the ball just won: the line is pushed on
    const uint32_t since = m.pes.SinceTheBallChanged();
    const float late = m.pes.Frames(n.line_pressed), early = m.pes.Frames(n.line_just_won), now = float(since);
    const float just_won = !(early < now) ? 1.0f : !(now < late) ? 0.0f : (now - late) / (early - late);
    ball_depth += just_won * n.won_ball_depth;
    depth = std::max(0.0f, depth - just_won * n.won_depth_less);
  }
  const Vec3 place = At<Vec3>(m.shape + marking::kShapePlaces + 12 * m.k);
  float line_x = place.x - m.dir * depth;
  const bool drop = attack >= n.attack_level_high ||
                    At<uint32_t>(m.team + kTeamMarks + 4 * m.k) == At<uint32_t>(m.team + kTeamSpecial) || m.hold;
  if (drop && m.dir * line_x + n.past_his_man > his_x) line_x = m.dir * n.step_past + m.ahead.x;
  const float half_width = At<float>(At<uint64_t>(Main() + kMainField) + kHalfWidth);
  float left[4] = {line_x, 0, half_width, 0};
  float right[4] = {line_x, 0, -At<float>(At<uint64_t>(Main() + kMainField) + kHalfWidth), 0};
  float from[4], to[4] = {m.ahead.x, m.ahead.y, m.ahead.z, 0}, hit[4] = {};
  const Vec3 at = At<Vec3>(lines + kBallAhead);
  from[0] = at.x, from[1] = at.y, from[2] = at.z, from[3] = 0;
  pes::CallFromPesFrame(m.pes.s, pes_fn_140A90D30, AddressOf(hit), AddressOf(left), AddressOf(right), AddressOf(from), AddressOf(to));
  const float margin = n.margin_from >= ball_depth ? 0.0f
                       : ball_depth >= n.margin_full ? 1.0f
                                                     : (ball_depth - n.margin_from) / (n.margin_full - n.margin_from);
  if (m.dir * line_x > his_x && hit[1] != -1.0f && !(margin == 0.0f && his_line != n.middle_line) &&
      n.line_near_place > std::fabs(hit[2] - place.z) && m.dir * At<float>(lines + kBallAhead) + n.past_his_man > his_x) {
    p.z = hit[2];
    p.x = hit[0];
    At<uint8_t>(m.team + kTeamHeld + m.k) = 1;
  }
}

// In open play: the point so far from his man toward our goal, held on the line if he stands in one.
Point PlaceAgainstTheBall(Marker& m, uint32_t carrier) {
  const float to_goal = Wrap360(m.pes.Bearing(m.ahead.x, m.ahead.z, m.goal_x, m.goal_z));
  const float his_x = m.dir * m.ahead.x;
  const float line = At<float>(At<uint64_t>(m.pes.teams + kTeamsAnalysis) + kOwnLine + kOwnLineBytes * m.side.side);
  uint8_t attack;
  const float room = RoomGoalSide(m, carrier, line, his_x, attack);
  Point p;
  p.x = m.pes.Along(to_goal, room) + m.ahead.x;
  p.z = m.pes.Along(to_goal + n.square, room) + m.ahead.z;
  const int his_line = At<int32_t>(m.shape + kShapeLines + 8 * m.k);
  if ((his_line != 0 || m.hold) && !m.danger && !m.own_line && !m.tight) HoldTheLine(m, his_line, his_x, attack, p);
  KeepOffTheCorner(m, p);
  return p;
}

// His man's run added along the pitch, unless the line holds him.
void AddHisRun(Marker& m, float share, float ahead_frames, Point& p) {
  if (At<uint8_t>(m.doing + kMotionKindAt) == 1 || At<uint8_t>(m.team + kTeamHeld + m.k) != 0 || !m.free_to_drop) return;
  const Vec3& here = At<Vec3>(m.mine + kMotionPosition);
  bool add = 0.0f > m.dir * m.run_x;
  if (!add) {
    const float after = float(uint32_t(int64_t(ahead_frames))) * At<float>(m.mine + kMotionVelocity) + here.x;
    add = m.dir * m.ahead.x - after * m.dir > n.across_apart;
  }
  if (!add) return;
  const float depth = Ramp(m.dir * At<Vec3>(m.his + kMotionPosition).x, -At<float>(m.field + kHalfLength), -At<float>(m.field + kBoxLine));
  p.x += m.run_x * share * depth;
}

// The point blended with his place in the formation: both blends are still PES's.
Point BlendWithTheFormation(Marker& m, uint32_t& target_word, float rate, uint8_t flag, Point p, float share) {
  PesState& s = m.pes.s;
  const Vec3 place = At<Vec3>(m.shape + marking::kShapePlaces + 12 * m.k);
  float ahead_cell[4] = {m.ahead.x, m.ahead.y, m.ahead.z, 0};
  float x_cell = pes::CallFromPesFrame<float>(s, pes_fn_140625E00, m.record, m.who, m.team, m.man, AddressOf(ahead_cell), rate, int(flag), p.x,
                                              place.x, place.z, m.danger ? 1.0f : 0.0f);
  float z_cell = At<float>(m.shape + marking::kShapePlaces + 12 * m.k + 8);
  float spare[4] = {};
  pes::CallFromPesFrame(s, pes_fn_1406276B0, m.record, m.who, m.team, m.man, AddressOf(target_word), rate, p.z + m.run_z * share * n.run_across_share,
                        AddressOf(x_cell), AddressOf(z_cell), At<float>(m.shape + marking::kShapePlaces + 12 * m.k), AddressOf(spare),
                        m.danger ? 1.0f : 0.0f);
  return {x_cell, z_cell};
}

void InsideThePitch(int8_t forward, Point& p) {
  const uint64_t pitch = At<uint64_t>(Main() + kMainField);
  const float back = float(-forward), deepest = At<float>(pitch + kHalfLength) + n.past_goal_line,
              widest = At<float>(pitch + kHalfWidth) - n.past_goal_line;
  if (back * p.x > deepest) p.x = back * deepest;
  if (std::fabs(p.z) > widest) p.z = Sign(p.z) * widest;
}

// In his own area our keeper is given room: the place moves out to the edge of a circle round him, toward midfield.
void OffOurKeeper(Marker& m, Point& p) {
  PesState& s = m.pes.s;
  const uint32_t keeper = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A62690, m.pes.teams, m.side.side);
  if (!IsPlayer(keeper)) return;
  float at[4] = {};
  *reinterpret_cast<Vec3*>(at) = At<Vec3>(m.pes.Body(keeper) + kMotionPosition);
  float point[4] = {p.x, 0, p.z, 0};
  const uint64_t events = At<uint64_t>(m.pes.teams + kTeamsBallEvents);
  const auto event = [&] { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0); };
  bool set_kick = false;
  if (At<int32_t>(event()) == kEventOfARestart)
    set_kick = At<int32_t>(event() + kEventRestart) == kCorner || At<int32_t>(event() + kEventRestart) == kFreeKick;
  const float room = n.keeper_room;
  if (!(At<int32_t>(m.match + kMatchPlay) == kInPlay && !set_kick && -At<float>(m.field + kGoalAreaLine) > at[0] * m.dir &&
        At<float>(m.field + kGoalAreaHalf) > std::fabs(at[2]) &&
        room * room > (at[2] - p.z) * (at[2] - p.z) + (at[0] - p.x) * (at[0] - p.x)))
    return;
  float t0 = 0, t1 = 0, inward[4] = {0, 0, p.z, 0};
  const int crossings = pes::CallFromPesFrame<int>(s, pes_fn_140A907C0, AddressOf(t0), AddressOf(t1), AddressOf(point), AddressOf(inward),
                                                   AddressOf(at), room);
  p.x = point[0];
  p.z = point[2];
  if (crossings < 1) return;
  const float dx = inward[0] - p.x, dz = inward[2] - p.z;
  Point edge = {t0 * dx + p.x, t0 * dz + p.z};
  if (crossings >= 2) {  // of two, the one farther toward their goal
    const Point other = {t1 * dx + p.x, t1 * dz + p.z};
    if (other.x * m.dir > edge.x * m.dir) edge = other;
  }
  p = edge;
}

}  // namespace

void Choose(PesState& s, Marking& marking, const Side& side, uint64_t team, uint32_t man, Vec3& out) {
  const int ours = side.side;
  Marker m{.pes = {s, side.teams, ours}, .side = side, .team = team, .record = AddressOf(marking), .who = AddressOf(side), .man = man};
  m.opponents = ours <= 1 ? ours == 0 : 0;
  m.k = IsPlayer(man) ? int(man % kTeamSize) : 0;
  m.target = IsPlayer(man) ? At<uint32_t>(team + kTeamMarks + 4 * m.k) : kNoMan;
  m.forward = At<uint8_t>(team + kTeamForward);
  m.dir = float(int8_t(m.forward));
  m.analysis = At<uint64_t>(side.teams + kTeamsAnalysis);
  m.shape = m.pes.Team(ours) + marking::kTeamShape;

  const float deep_line = At<float>(m.shape + kShapeDeepLine);
  pes::CallFromPesFrame(s, pes_fn_141E5D4C0, side.constants, kMarkingTable);  // PES fetches the marking table and reads nothing of it
  const float ahead_frames = m.pes.Frames(n.look_ahead);
  bool ball_past_line = m.dir * At<float>(m.analysis + kBallAhead) > deep_line;
  if (pes::CallFromPesFrame<float>(s, pes_fn_140625A70, m.who) * m.dir > m.dir * At<float>(m.analysis + kBallAhead)) ball_past_line = false;

  m.his = m.pes.Body(m.target);
  const Vec3& stands = At<Vec3>(m.his + kMotionPosition);
  float run[4] = {};
  pes::CallFromPesFrame(s, pes_fn_140A6C990, m.his, AddressOf(run), n.slow_run / m.pes.Fps());
  m.ahead = {run[0] * ahead_frames + stands.x, run[1] * ahead_frames + stands.y, run[2] * ahead_frames + stands.z};

  m.match = At<uint64_t>(Main() + kMainMatch);
  m.restart = At<int32_t>(m.match + kMatchPlay) == kInPlay ? 0 : At<int32_t>(m.match + kMatchRestart);
  if (pes::CallFromPesFrame<bool>(s, pes_fn_140A63880, side.teams)) m.restart = 0;
  const Vec3& ball = At<Vec3>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall)));
  uint8_t flag;  // handed to the blend: the ball is past the line (at a throw-in, past his man)
  if (m.restart == kThrowIn)
    flag = !(m.dir * m.ahead.x > m.dir * ball.x);
  else
    flag = m.pes.SetPiece() ? 0 : ball_past_line;

  m.danger = pes::CallFromPesFrame<bool>(s, pes_fn_140622490, m.who, man, m.target);
  uint32_t man_word = man, target_word = m.target;
  float rate_spare[4] = {};
  float rate = pes::CallFromPesFrame<float>(s, pes_fn_1406216A0, m.record, m.who, team, AddressOf(man_word), AddressOf(target_word),
                                            ahead_frames, AddressOf(rate_spare), int(m.danger));
  if (const uint64_t mode = At<uint64_t>(Main() + kMainMode);
      mode != 0 && pes::CallFromPesFrame<bool>(s, pes_fn_1423E7FD0, mode) && pes::CallFromPesFrame<bool>(s, pes_fn_140A43180, mode, man) &&
      pes::CallFromPesFrame<int>(s, pes_fn_14234E8E0, mode) == kModeNamingHim) {
    rate = n.rate_percent;
    flag = 0;
  }

  const float run_share = RunShare(m, marking, rate);

  float goal[4] = {};
  pes::CallFromPesFrame(s, pes_fn_140A62780, AddressOf(goal), side.teams, ours);
  m.goal_x = goal[0];
  m.goal_z = goal[2];
  m.field = At<uint64_t>(Main() + kMainField);
  At<uint8_t>(team + kTeamHeld + m.k) = 0;
  At<uint8_t>(team + kTeamCushion + m.k) = 0;
  m.run_x = run[0];
  m.run_z = run[2];

  m.tight = m.pes.Told(kInstructionMan, m.target);
  m.own_line = m.pes.Told(kInstructionOwnLine, kNoMan);
  m.hold = m.pes.Told(kInstructionHold, kNoMan);
  if (m.target == At<uint32_t>(team + kTeamSpecial) && !m.danger) m.tight = true;  // the man singled out is stuck to

  m.doing = m.pes.Motion(m.target);
  const float goes = At<float>(m.doing + kMotionGoesAt);
  TakeHimWhereHeStandsIfTurned(m, run, goes);
  uint32_t carrier = m.pes.Carrier();
  m.ball_man = carrier;
  if (!IsPlayer(carrier)) carrier = At<uint32_t>(m.pes.Team(m.opponents) + kTeamMainMan);
  const uint64_t our_match_team = m.pes.Team(ours);
  m.kick_coming = false;
  if (IsPlayer(carrier) && At<uint8_t>(our_match_team + kTeamNoRetreat) == 0)
    m.kick_coming = pes::CallFromPesFrame<bool>(s, pes_fn_140A6E320, int(At<int8_t>(m.pes.Motion(carrier) + 1)));
  GiveAFullSpeedManARun(m, run[2], goes);
  m.their_team = m.pes.Team(m.opponents);
  m.free_to_drop = pes::CallFromPesFrame<bool>(s, pes_fn_1405A4830, side.teams, m.target, 0, 1);

  Point p;
  float rate_kept = rate;
  if (m.restart == kCorner && m.ball_man == m.target) {  // a corner, his man has the ball: PES's place for it
    float z = 0;
    uint32_t x_cell = m.target;
    pes::CallFromPesFrame(s, pes_fn_1406228E0, m.who, man, AddressOf(x_cell), AddressOf(z));
    p = {std::bit_cast<float>(x_cell), z};
    rate_kept = n.rate_percent;
  } else if (pes::CallFromPesFrame<bool>(s, pes_fn_14062C400, side.teams, m.target)) {  // who the restart goes to, wide: this place, unblended
    const uint64_t pitch = At<uint64_t>(Main() + kMainField);
    float x = m.dir * n.restart_ahead + m.ahead.x, z = m.ahead.z;
    if (At<float>(pitch + kSpotLine) > std::fabs(x)) x = Sign(m.ahead.x) * At<float>(pitch + kSpotLine);
    if (std::fabs(z) > At<float>(pitch + kBoxHalf) + n.restart_wide) z = (At<float>(pitch + kBoxHalf) + n.restart_wide) * Sign(z);
    At<float>(team + kTeamRates + 4 * m.k) = rate;
    At<uint8_t>(team + kTeamCushion + m.k) = m.danger;
    out = {x, 0, z};
    return;
  } else if (m.pes.SetPiece() || pes::CallFromPesFrame<bool>(s, pes_fn_140625B60, m.who)) {
    p = PlaceAtSetPiece(m);
  } else {
    p = PlaceAgainstTheBall(m, carrier);
  }

  AddHisRun(m, run_share, ahead_frames, p);
  p = BlendWithTheFormation(m, target_word, rate_kept, flag, p, run_share);
  InsideThePitch(int8_t(m.forward), p);
  OffOurKeeper(m, p);
  At<float>(team + kTeamRates + 4 * m.k) = rate_kept;
  At<uint8_t>(team + kTeamCushion + m.k) = m.danger;
  out = {p.x, 0, p.z};
}

}  // namespace pes::mark_place
