// Between PES's match and rules.hpp: searches the defenders ask for (defender_cover, defender_press, defender_tackle, match_up).
#include <cmath>
#include <cstddef>

#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_names.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                       \
  X(140A48A10) X(140A48A30) X(140A627E0) X(141E532D0) X(141E532E0) X(140A57720) X(140639100) X(140697050) X(140A41190)          \
  X(140A8F7C0) X(140A3E190) X(140A6CF70) X(140A74EC0) X(140439E50)          \
  X(140A50E00) X(140A48910) X(140A6E150) X(140A6E5E0) X(140A6E320) X(140A57710) X(140A57800) X(140A92D40) X(141E5CA20)          \
  X(140A6C6D0) X(140A8FF10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using namespace pes::defence;
using namespace pes::defender_search;
using pes::At;
using pes::CallFromPesFrame;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// Of the teams' object, a man and a team.
constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsEvents = 0xE0;
constexpr uint64_t kMotionVelocity = 0x574;  // metres a frame
constexpr uint64_t kTeamHeadingOfMan = 0xA55C;  // OPEN: an angle a man, what the team points him at
constexpr uint64_t kTeamStepSwitches[] = {0xF1, 0xB712, 0xB715};  // OPEN

constexpr float kTurn = 6.2831854820251465f, kDegreesPerRadian = 57.2957763671875f;

// Of a man's record of the move he is making (0x140A48910).
constexpr uint64_t kMoveKind = 0x01, kMoveFramesDone = 0x1A, kMoveFrames = 0x1C, kMoveAngle = 0x11C, kMoveOtherAngle = 0x124;
constexpr int kMoveKindThatCanFollowTheBall = 5;  // OPEN
constexpr uint64_t kMoveParameters = 0x1437F4808, kParameterPartDone = 0x80;

template <typename T>
uint64_t AddressOf(T& object) {
  return reinterpret_cast<uint64_t>(&object);
}

// What 0x140697560 fills.
struct PointToCover {
  Vec3 at, before;  // the point, and where it was before it was moved along the angle
  int32_t angle;    // degrees, a float; 0x140697050 says it
  uint8_t not_kind_3;
  uint8_t rest[3];  // PES leaves these alone
};
static_assert(sizeof(PointToCover) == 0x20);

// (out, teams, man, receiver, kind, shift) -> out: where a man goes to cover the receiver.
void FindPointToCover(PesState& s) {
  constexpr uint64_t kBelow = 0xD8;  // five registers and 0xB0 bytes
  PointToCover& out = At<PointToCover>(s.gpr[RCX]);
  const uint64_t teams = s.gpr[RDX];
  int32_t man = int32_t(s.gpr[R8]);
  const uint32_t receiver = uint32_t(s.gpr[R9]);
  const int32_t kind = int32_t(s.rd(s.gpr[RSP] + 0x28, 4));
  const float asked = s.rdf(s.gpr[RSP] + 0x30);
  s.gpr[RSP] -= kBelow;

  const uint64_t match_main = At<uint64_t>(kMatchMain);
  const uint64_t ball = At<uint64_t>(match_main + kMainBall);
  const uint32_t side = man >= 11 && man < 22;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, match_main, side);
  out.at = {};
  out.before = {};
  out.angle = 0;
  out.not_kind_3 = 0;
  const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
  CallFromPesFrame(s, pes_fn_140A57720, ball);
  CallFromPesFrame<float>(s, pes_fn_141E532D0);  // PES asks the frame rate here and does not use it

  Vec3 point{}, found{};
  const uint32_t carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
  const Vec3& from = At<const Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140639100, AddressOf(found), teams, AddressOf(man), uint32_t(carrier > 21), 1));
  if (&from != &point) point = from;
  int32_t angle_out = kind;
  const int32_t& angle = At<const int32_t>(
      CallFromPesFrame<uint64_t>(s, pes_fn_140697050, AddressOf(angle_out), teams, man, receiver, AddressOf(point), kind));
  if (&out.angle != &angle) out.angle = angle;

  float shift = ShiftOfThePoint(kind, asked);
  const int32_t number = CallFromPesFrame<int32_t>(s, pes_fn_140A41190, team, AddressOf(man));
  if (number > 0 && (At<uint8_t>(team + kTeamStepSwitches[0]) || At<uint8_t>(team + kTeamStepSwitches[1]) || At<uint8_t>(team + kTeamStepSwitches[2]))) {
    if (CallFromPesFrame<int32_t>(s, pes_fn_140A41190, team, AddressOf(man)) > 0)
      CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(point), team + kTeamHeadingOfMan + uint64_t(int64_t(number)) * 4, kPes.team_step_m);
    shift = kPes.shift_after_the_step_m;
  }

  out.not_kind_3 = kind != 3;
  out.before = point;
  out.at = out.before;
  CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(out.at), AddressOf(out.angle), shift);

  if (receiver <= 21) {
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), receiver);
    const uint32_t frames = FramesAhead(CallFromPesFrame<float>(s, pes_fn_141E532D0));
    const float ahead = float(frames) * At<float>(body + kMotionVelocity + 8) + At<float>(body + kMotionPosition + 8);
    if (IsWiderThan(out.at.z, ahead)) {
      const float ball_z = At<float>(analysis + kAnalysisBall + 8);
      const uint64_t events = At<uint64_t>(teams + kTeamsEvents);
      const uint64_t match = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainMatch);
      const uint32_t now = At<uint32_t>(match + kMatchFrame);
      // Not in the frame in which the last event came, if that was of kind 1 to 3 or 16 (OPEN: which these are).
      bool just = At<uint32_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0) + 0x10) == now;
      if (just) {
        const uint32_t what = At<uint32_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0));
        just = what - 1 <= 2 || what == 16;
      }
      if (!just && IsWiderThan(out.at.z, ball_z)) out.at.z = DrawnIn(out.at.z, ahead, ball_z);
    }
  }
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = AddressOf(out);
}

// Whether the man of `side` with the ball, or next at it, has a free way: he faces the way his team attacks and no defender who is there to
// meet him stands in it.
bool WayIsOpen(PesState& s, uint64_t teams, uint32_t side) {
  const uint32_t carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
  const uint64_t theirs = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side);
  const uint32_t other = side <= 1 ? side == 0 : 0;
  const uint64_t ours = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), other);
  const uint32_t man = carrier <= 21 ? carrier : At<uint32_t>(theirs + kTeamGoesForTheBall);
  if (man > 21) return false;

  uint32_t frames = FramesAhead(CallFromPesFrame<float>(s, pes_fn_141E532D0));
  uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), man);
  Vec3 ahead;
  ahead.x = float(frames) * At<float>(body + kMotionVelocity) + At<float>(body + kMotionPosition);
  ahead.y = float(frames) * At<float>(body + kMotionVelocity + 4) + At<float>(body + kMotionPosition + 4);
  ahead.z = float(frames) * At<float>(body + kMotionVelocity + 8) + At<float>(body + kMotionPosition + 8);
  if (carrier > 21) {
    const uint32_t later = FramesAhead(CallFromPesFrame<float>(s, pes_fn_141E532D0));
    const Vec3& ball = At<const Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, At<uint64_t>(At<uint64_t>(kMatchMain) + kMainBall), later));
    const float dz = ahead.z - ball.z, dx = ahead.x - ball.x;
    if (dz * dz + dx * dx > kPes.loose_ball_within_m2) return false;
  }

  const bool eager = At<int32_t>(ours + kTeamAttackLevel) >= kPes.eager_attack_level;
  if (eager) {
    const uint64_t match_main = At<uint64_t>(kMatchMain);
    const uint32_t since =
        CallFromPesFrame<uint32_t>(s, pes_fn_140A74EC0, At<uint64_t>(teams + kTeamsEvents), At<uint64_t>(match_main + kMainMatch));
    if (since < CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0) * kPes.settled_seconds) return false;
  }

  const float facing = WrappedOnce(At<float>(theirs + kTeamAttackHeading));
  body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), man);
  if (Between(facing - At<float>(body + kMotionFacing)) > kPes.faces_goal_deg && (carrier <= 21 || At<int32_t>(ours + kTeamAttackLevel) >= kPes.eager_attack_level))
    return false;

  const uint64_t nearest = At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisNearest + uint64_t(man) * kNearestBytes;
  const int32_t level = At<int32_t>(ours + kTeamAttackLevel);
  const uint64_t match = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainMatch);
  const float radius = CountsWithin(level);
  const auto entry = [&](uint32_t k) -> const Nearest& { return At<const Nearest>(nearest + (uint64_t(other) * 11 + k) * sizeof(Nearest)); };

  for (uint32_t k = 0; k < 11; ++k) {  // the defending team, from the nearest on
    const uint32_t defender = entry(k).player;
    if (defender > 21 || !At<uint8_t>(match + kMatchOnThePitch + defender)) continue;
    if (entry(k).distance_squared > radius * radius) break;
    const uint32_t order = At<uint32_t>(ours + kTeamOrders + uint64_t(defender % 11) * 4);
    if (order != kPassGet && order != kSandwich && order != kMatchUp) continue;

    frames = FramesAhead(CallFromPesFrame<float>(s, pes_fn_141E532D0));
    const uint64_t his = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), defender);
    Vec3 him;
    him.x = float(frames) * At<float>(his + kMotionVelocity) + At<float>(his + kMotionPosition);
    him.y = float(frames) * At<float>(his + kMotionVelocity + 4) + At<float>(his + kMotionPosition + 4);
    him.z = float(frames) * At<float>(his + kMotionVelocity + 8) + At<float>(his + kMotionPosition + 8);
    float direction;
    CallFromPesFrame(s, pes_fn_140439E50, AddressOf(direction), AddressOf(ahead), AddressOf(him));
    const float off = Between(facing - direction);
    if (kPes.straight_ahead_deg > off) return false;
    if (kPes.beside_deg > off && kPes.close_m2 > entry(k).distance_squared) return false;
  }
  return true;
}
// (teams, side) -> whether the way is open
void AskWayIsOpen(PesState& s) {
  constexpr uint64_t kBelow = 0x118;  // six registers and 0xE8 bytes
  const uint64_t teams = s.gpr[RCX];
  const uint32_t side = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const bool open = WayIsOpen(s, teams, side);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = open;
}

// The man with the ball, or next at it, whom `man` may go for; nobody if his own side has it, or if the ball has got away from that man and
// `man` is the nearer to it.
uint32_t ManToGoFor(PesState& s, uint64_t teams, int32_t man) {
  const uint64_t theirs = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), uint32_t(man >= 11 && man < 22 ? 0 : 1));
  uint32_t carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
  if (carrier > 21) {
    carrier = At<uint32_t>(theirs + kTeamGoesForTheBall);
    if (carrier > 21) return kNobody;
  } else if ((int32_t(carrier) >= 11) == (man >= 11 && man < 22)) {
    return kNobody;
  }

  const int32_t frames = int32_t(CallFromPesFrame<float>(s, pes_fn_141E532D0) * kPes.carry_ahead_ticks60 / kPes.ticks_per_second + kPes.rounding);
  const uint64_t mine = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), man);
  const uint64_t his = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), carrier);
  Vec3 at = At<const Vec3>(his + kMotionPosition);
  const uint64_t ball = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainBall);

  Vec3 room{};
  const auto velocity = [&]() -> const Vec3& {
    const float limit = kPes.carry_speed_m2s / CallFromPesFrame<float>(s, pes_fn_141E532D0);
    return At<const Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, his, AddressOf(room), limit));
  };
  float heading = 0.0f;  // degrees
  {
    const Vec3& v = velocity();
    const float x = v.x, z = v.z;
    if (!(z == 0.0f && x == 0.0f)) {
      heading = CallFromPesFrame<float>(s, pes_fn_140A92D40, x, z);
      if (0.0f > heading) heading += kTurn;
      heading *= kDegreesPerRadian;
      if (0.0f <= heading) {
        if (!(heading < 360.0f)) heading -= 360.0f;
      } else {
        heading += 360.0f;
      }
    }
  }
  const Vec3& v = velocity();
  const float x = v.x, z = v.z;
  Vec3 there = At<const Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, frames));
  const float reach = std::sqrt(z * z + x * x) * float(frames);
  if (!CallFromPesFrame<bool>(s, pes_fn_140A8FF10, AddressOf(there), AddressOf(at), heading, kPes.reach_part, reach, 0.0f)) {
    const bool presses = At<int32_t>(mine + kMotionAction) == kPress;
    const float hx = there.x - at.x, hz = there.z - at.z;
    const float mx = there.x - At<float>(mine + kMotionPosition), mz = there.z - At<float>(mine + kMotionPosition + 8);
    const float from_him = hz * hz + hx * hx;
    float from_me = mz * mz + mx * mx;
    if (!presses || !(kPes.pressed_ball_left_m2 > from_him)) {
      from_me += kPes.nearer_by_m2;
      if (!(from_me > from_him) && from_him >= kPes.ball_left_behind_m2) carrier = kNobody;
    }
  }
  return carrier;
}
// (teams, man) -> the man to go for
void AskManToGoFor(PesState& s) {
  constexpr uint64_t kBelow = 0xB8;  // three registers and 0xA0 bytes
  const uint64_t teams = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const uint32_t carrier = ManToGoFor(s, teams, man);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = carrier;
}

// Where the ball is to be met by `man`, `frames` frames from now: PES's forecast of the ball, except that a carrier of the other side who is
// in a move that takes the ball elsewhere moves the point. `by_the_move` says whether he did.
Vec3 BallToMeet(PesState& s, uint64_t teams, int32_t man, int32_t frames, bool may_follow_the_turn, uint8_t& by_the_move) {
  const uint64_t match_main = At<uint64_t>(kMatchMain);
  const uint64_t ball = At<uint64_t>(match_main + kMainBall);
  const uint32_t others = man >= 11 && man < 22 ? 0 : 1;
  CallFromPesFrame(s, pes_fn_140A48A30, match_main, others);
  const uint32_t carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
  uint32_t from = kNobody;
  if (carrier <= 21) {
    if ((int32_t(carrier) >= 11) != (man >= 11 && man < 22)) from = carrier;
  } else {
    from = CallFromPesFrame<uint32_t>(s, pes_fn_140A50E00, teams, man);
  }
  by_the_move = 0;

  Vec3 at{};
  const auto forecast = [&](int32_t ahead) {
    const Vec3& there = At<const Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, ahead));
    if (&there != &at) at = there;
  };
  const auto plain = [&] {
    forecast(frames + 1);
    return at;
  };
  if (from > 21) return plain();
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), from);
  const uint64_t move = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, At<uint64_t>(kMatchMain), from);
  if (body == 0) return plain();
  const Vec3& speed = At<const Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57720, ball));
  if (std::sqrt(speed.y * speed.y + speed.x * speed.x + speed.z * speed.z) == 0.0f) return plain();
  forecast(frames + 1);

  const auto kind = [&] { return int32_t(At<int8_t>(move + kMoveKind)); };
  if (!CallFromPesFrame<bool>(s, pes_fn_140A6E150, kind()) && !CallFromPesFrame<bool>(s, pes_fn_140A6E5E0, kind())) return at;
  const uint16_t total = At<uint16_t>(move + kMoveFrames);
  if (total == 0) return at;
  const int32_t left = int32_t(total) - int32_t(At<uint16_t>(move + kMoveFramesDone));
  const bool first = CallFromPesFrame<bool>(s, pes_fn_140A6E320, kind()) || CallFromPesFrame<bool>(s, pes_fn_140A6E150, kind());
  float angle = At<float>(move + (first ? kMoveAngle : kMoveOtherAngle));

  const auto ball_turn = [&] { return Between(At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57710, ball)) - angle); };
  bool along = false;
  if (At<uint8_t>(move + kMoveKind) == kMoveKindThatCanFollowTheBall) along = kPes.along_carrier_deg >= ball_turn();

  const Vec3& now = At<const Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, ball));
  if (!(at.z == now.z && at.x == now.x)) CallFromPesFrame(s, pes_fn_140A92D40, at.x - now.x, at.z - now.z);  // PES does not use the answer

  if (left > 0 && left <= frames && ball_turn() > kPes.turns_away_deg) {
    const uint64_t parameter = CallFromPesFrame<uint64_t>(s, pes_fn_141E5CA20, At<uint64_t>(kMoveParameters), kPes.move_parameter);
    if (parameter != 0 && !along &&
        At<float>(parameter + kParameterPartDone) >= float(At<uint16_t>(move + kMoveFramesDone)) / float(At<uint16_t>(move + kMoveFrames)))
      return at;
    if (!may_follow_the_turn) return at;
    forecast(left + 1);
    const float lead = (1.0f - float(left) / float(frames)) * kPes.lead_for_the_turn_m;
    angle = WrappedOnce(angle);
    CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(at), AddressOf(angle), lead);
    by_the_move = 1;
    return at;
  }
  if (!along) return at;
  angle = WrappedOnce(angle);
  CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(at), AddressOf(angle), kPes.lead_along_m);
  by_the_move = 1;
  return at;
}
// (teams, man, frames, place, may follow the turn, by the move)
void AskBallToMeet(PesState& s) {
  constexpr uint64_t kBelow = 0xB8;  // two registers and 0xA8 bytes
  const uint64_t teams = s.gpr[RCX], place = s.gpr[R9];
  const int32_t man = int32_t(s.gpr[RDX]), frames = int32_t(s.gpr[R8]);
  const bool may = uint8_t(s.rd(s.gpr[RSP] + 0x28, 1)) != 0;
  uint8_t& by_the_move = At<uint8_t>(s.rd(s.gpr[RSP] + 0x30, 8));
  s.gpr[RSP] -= kBelow;
  const Vec3 at = BallToMeet(s, teams, man, frames, may, by_the_move);
  At<Vec3>(place) = at;
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE_ANSWERS(140697560, FindPointToCover, 8, {s.gpr[RCX], sizeof(PointToCover)})
PES_REPLACE_ANSWERS(140A51D50, AskWayIsOpen, 1)
PES_REPLACE_ANSWERS(140A50E00, AskManToGoFor, 4)
PES_REPLACE(1405BEBD0, AskBallToMeet, {s.gpr[R9], sizeof(Vec3)}, {s.rd(s.gpr[RSP] + 0x30, 8), 1})
