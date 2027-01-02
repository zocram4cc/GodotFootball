// Between PES's match and rules.hpp: searches the defenders ask for (defender_cover, defender_press, defender_tackle, match_up).
#include <cmath>
#include <cstddef>

#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_names.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"
#include "face_numbers.hpp"
#include "slide_numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                       \
  X(140A48A10) X(140A48A30) X(140A627E0) X(141E532D0) X(141E532E0) X(140A57720) X(140639100) X(140697050) X(140A41190)          \
  X(140A8F7C0) X(140A3E190) X(140A6CF70) X(140A74EC0) X(140439E50)          \
  X(140A50E00) X(140A48910) X(140A6E150) X(140A6E5E0) X(140A6E320) X(140A57710) X(140A57800) X(140A92D40) X(141E5CA20)          \
  X(140A6C6D0) X(140A8FF10)          \
  X(140A489F0) X(140A62FE0) X(140A3E7D0) X(140A60300) X(140A3E840) X(140A4C7A0) X(140A6E340) X(14124DAD0) X(1408CAF60)          \
  X(140A55D40) X(140A53F90) X(140A63950) X(140529430) X(140A4DB20) X(140529D30) X(140A53D30) X(140479470) X(140A4FBC0)          \
  X(1404583B0) X(140A6E3C0) X(140439EF0) X(14043A0A0) X(14043B8B0) X(140A4DD60) X(140581CE0) X(140591A10) X(140A4F160)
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
  int32_t& angle_out = At<int32_t>(s.gpr[RSP] + kBelow + 0x28);  // PES lends the kind argument's place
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

// Whether `man` slides now at `carrier`, the slide ending at `point`. The more daring, the further off the point may lie and the less the ball
// has to have left the carrier.
bool SlidesNow(PesState& s, uint64_t self, uint64_t point, uint32_t carrier, int32_t daring) {
  const uint32_t man = At<uint32_t>(self + 4);
  const uint32_t side = int32_t(man) >= 11 && int32_t(man) < 22;
  const auto teams = [&] { return At<uint64_t>(self + 0x38); };
  const uint64_t teams_at_first = teams();
  const uint64_t main = At<uint64_t>(kMatchMain);
  const uint64_t events = At<uint64_t>(teams_at_first + kTeamsEvents), analysis = At<uint64_t>(teams_at_first + kTeamsAnalysis);
  const uint64_t ball = At<uint64_t>(main + kMainBall), match = At<uint64_t>(main + kMainMatch), field = At<uint64_t>(main + kMainField);
  const auto now_main = [] { return At<uint64_t>(kMatchMain); };
  const uint64_t player = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, main, At<uint32_t>(self + 4));
  const uint64_t me = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, now_main(), At<uint32_t>(self + 4));
  const uint64_t him = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, now_main(), carrier);
  const uint64_t move = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, now_main(), carrier);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, now_main(), side);
  const int8_t forward = At<int8_t>(team + kTeamForward);
  uint64_t key = CallFromPesFrame<uint64_t>(s, pes_fn_140A62FE0, teams(), At<uint32_t>(self + 4));
  uint8_t room[32];
  const uint64_t found = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E7D0, events, AddressOf(room), 1);
  if (CallFromPesFrame<bool>(s, pes_fn_140A60300, found, AddressOf(key))) {
    // PES compares the record's address with the frame rate, not anything in it.
    const uint32_t record = uint32_t(CallFromPesFrame<uint64_t>(s, pes_fn_140A3E840, events, 0));
    if (record < CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0)) return false;
  }
  if (CallFromPesFrame<bool>(s, pes_fn_140A4C7A0, teams_at_first, point, side)) return false;

  const auto kind = [&] { return int32_t(At<int8_t>(move + kMoveKind)); };
  if (daring < 2) {
    const float towards = float(forward) * At<float>(point);
    if (towards > At<float>(field) / kSlide.own_part_of_half_length) return false;
    if (daring < 1 && (CallFromPesFrame<bool>(s, pes_fn_140A6E5E0, kind()) || CallFromPesFrame<bool>(s, pes_fn_140A6E340, kind()))) return false;
  }

  if (daring < 3) {
    // The wait after an event, the longer the less able the man.
    const uint64_t event = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0);
    CallFromPesFrame(s, pes_fn_14124DAD0, player);
    uint64_t full = 0, none = 0;
    CallFromPesFrame(s, pes_fn_1408CAF60, AddressOf(full), AddressOf(none), kSlide.stat_of_the_wait);
    const uint64_t ability = CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, player);
    const float lo = float(uint8_t(full)), hi = float(uint8_t(none)), stat = float(At<uint8_t>(ability + 0x15));
    float part = 1.0f;
    if (lo < stat) part = stat < hi ? (stat - hi) / (lo - hi) : 0.0f;
    const uint32_t least = uint32_t(int64_t(float(CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0)) * kSlide.wait_s));
    const float more = float(CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0)) * part * kSlide.wait_s;
    const uint32_t wait = least + uint32_t(int64_t(more));
    if (At<uint32_t>(match + kMatchFrame) - At<uint32_t>(event + 0x10) < wait) return false;

    if (CallFromPesFrame<bool>(s, pes_fn_140A6E150, kind()) || CallFromPesFrame<bool>(s, pes_fn_140A6E5E0, kind())) {
      const uint16_t total = At<uint16_t>(move + kMoveFrames);
      if (total != 0 && float(At<uint16_t>(move + kMoveFramesDone)) > float(total) * kSlide.move_part_done &&
          CallFromPesFrame<float>(s, pes_fn_1404583B0, him + kMotionFacing, move + kMoveOtherAngle) >= kSlide.move_turned_deg)
        return false;
    }
  }
  if (CallFromPesFrame<bool>(s, pes_fn_140A6E3C0, move)) return false;
  if (At<int8_t>(move + kMoveKind) == kSlide.move_kind_never) return false;

  const uint64_t his_place = him + kMotionPosition, my_place = me + kMotionPosition;
  const float to_point = CallFromPesFrame<float>(s, pes_fn_140439EF0, his_place, point);
  const float to_me = CallFromPesFrame<float>(s, pes_fn_140439EF0, his_place, my_place);
  const float off = std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, to_point, to_me));
  if (off > kSlide.reach_deg[daring >= 3 ? 3 : daring >= 2 ? 2 : daring >= 1 ? 1 : 0]) return false;
  if (kSlide.least_43b8b0 > CallFromPesFrame<float>(s, pes_fn_14043B8B0, analysis, At<uint32_t>(self + 4), carrier)) return false;
  const float least_time = kSlide.time_base - float(daring) * kSlide.time_per_daring;
  if (least_time >= CallFromPesFrame<float>(s, pes_fn_140A4DD60, teams_at_first, carrier, point)) return false;

  CallFromPesFrame(s, pes_fn_140A6CF70, ball, 0);
  const float x = At<float>(him + kMotionVelocity) * kSlide.ahead_ticks + At<float>(his_place);
  const float z = At<float>(him + kMotionVelocity + 8) * kSlide.ahead_ticks + At<float>(his_place + 8);
  const Vec3& later = At<const Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, int(kSlide.ahead_ticks)));
  const float dz = z - later.z, dx = x - later.x;
  if (kSlide.ball_left_m[daring >= 3 ? 3 : daring >= 2 ? 2 : daring >= 1 ? 1 : 0] >= std::sqrt(dz * dz + dx * dx)) return false;

  float direction;
  const uint64_t to_him = CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, AddressOf(direction), my_place, his_place);
  const float turned = CallFromPesFrame<float>(s, pes_fn_1404583B0, me + kMotionFacing, to_him);
  const auto ball_next = [&] { return At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, 1)); };
  const Vec3 first = ball_next();
  const float my_x = At<float>(my_place) - first.x, my_z = At<float>(my_place + 8) - first.z;
  const Vec3 second = ball_next();
  const float his_x = At<float>(his_place) - second.x, his_z = At<float>(his_place + 8) - second.z;
  const uint64_t third = CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, 1);
  CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, AddressOf(direction), my_place, third);
  if (turned > kSlide.behind_him_deg) return false;

  // Where I am as he faces.
  Vec3 from_him;
  from_him.x = At<float>(my_place) - At<float>(his_place);
  from_him.y = At<float>(my_place + 4) - At<float>(his_place + 4);
  from_him.z = At<float>(my_place + 8) - At<float>(his_place + 8);
  const uint64_t facing = CallFromPesFrame<uint64_t>(s, pes_fn_140581CE0, him + kMotionFacing, AddressOf(direction), -1.0f);
  CallFromPesFrame(s, pes_fn_140591A10, AddressOf(from_him), facing);
  if (kSlide.line_half_width_m > std::fabs(from_him.x) &&
      std::sqrt(his_z * his_z + his_x * his_x) > std::sqrt(my_z * my_z + my_x * my_x))
    return false;

  if (!(std::fabs(At<float>(point + 8)) < At<float>(field + kFieldBoxHalfWidth)))
    return std::fabs(At<float>(him + kMotionPosition + 8)) > std::fabs(At<float>(me + kMotionPosition + 8));
  if (daring >= 2) return true;
  // Else only if the man of the ball's road to the point is one of ours.
  const float px = At<float>(my_place) - At<float>(point), pz = At<float>(my_place + 8) - At<float>(point + 8);
  const uint32_t who = CallFromPesFrame<uint32_t>(s, pes_fn_140A4F160, teams_at_first, side, point, std::sqrt(pz * pz + px * px),
                                                  kSlide.free_man_reach_deg, float(daring) * kSlide.free_man_per_daring + kSlide.free_man_base);
  return who <= 21 && side == uint32_t(who >= 11);
}
// (self, point, carrier, daring) -> whether he slides
void AskSlidesNow(PesState& s) {
  constexpr uint64_t kBelow = 0x148;  // seven registers and 0x110 bytes
  const uint64_t self = s.gpr[RCX], point = s.gpr[RDX];
  const uint32_t carrier = uint32_t(s.gpr[R8]);
  const int32_t daring = int32_t(s.gpr[R9]);
  s.gpr[RSP] -= kBelow;
  const bool slides = SlidesNow(s, self, point, carrier, daring);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = slides;
}

// What the side's choice of a facing man is kept in.
constexpr uint64_t kFacerOfCarrier = 0x84, kCarrierOfFacer = 0xB0, kFacerWeight = 0x1D34, kFacer = 0x1B4C;
constexpr uint64_t kAnalysisForwardness = 0x2470C;  // INF: both sides' men, 11 entries of 8 bytes each

float Distance(uint64_t ball, uint64_t body) {
  const float dz = At<float>(ball + 8) - At<float>(body + kMotionPosition + 8), dx = At<float>(ball) - At<float>(body + kMotionPosition);
  return std::sqrt(dz * dz + dx * dx);
}

// Which man of `side` is to face the other side's man with the ball. The one before stays unless he has dropped out; any man who fails the test
// also drops him from being the fall-back.
void ChooseFacingMan(PesState& s, uint64_t self, uint64_t context) {
  uint32_t before = At<uint32_t>(self + kFacer);
  const int32_t side = At<int32_t>(context + 0x10);
  At<uint32_t>(self + kFacer) = kNobody;
  const uint64_t pads = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainPads);
  const auto teams = [&] { return At<uint64_t>(context); };
  const auto main = [] { return At<uint64_t>(kMatchMain); };
  if (!CallFromPesFrame<bool>(s, pes_fn_140A55D40, pads, side, 3)) return;
  const uint64_t match = At<uint64_t>(main() + kMainMatch);
  if (At<int32_t>(match + kMatchPlay) != kInPlay) return;
  uint32_t nobody = kNobody;
  if (CallFromPesFrame<bool>(s, pes_fn_140A53F90, teams(), AddressOf(nobody))) return;
  if (CallFromPesFrame<bool>(s, pes_fn_140A63950, teams(), side, kFace.gegenpress, kNobody)) return;
  if (CallFromPesFrame<int32_t>(s, pes_fn_140529430, teams(), side) >= kFace.none_from_level) return;

  uint32_t carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams(), 0);
  if (carrier > 21) {
    const uint32_t other = uint32_t(side) <= 1 ? side == 0 : 0;
    carrier = At<uint32_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, main(), other) + kTeamGoesForTheBall);
  }
  if (carrier > 21 || int32_t(int32_t(carrier) >= 11) == side) return;

  const uint64_t analysis = At<uint64_t>(teams() + kTeamsAnalysis);
  const uint64_t ball = analysis + kAnalysisBall, list = analysis + kAnalysisForwardness;
  const uint8_t forward = At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, main(), side) + kTeamForward);
  float way[4] = {};  // degrees
  CallFromPesFrame(s, pes_fn_140A4DB20, AddressOf(way), uint32_t(forward));

  Vec3 goal{};
  goal.x = At<float>(At<uint64_t>(main() + kMainField));
  if (forward != 255) goal.x = -goal.x;
  {
    const float dz = 0.0f - At<float>(ball + 8), dx = goal.x - At<float>(ball);
    if (kFace.goal_way_within_m2 > dx * dx + dz * dz) {
      float room[4];
      way[0] = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, AddressOf(room), ball, AddressOf(goal)));
    }
  }

  if (before <= 21) {
    float range = kFace.keep_range;
    const uint64_t move = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, main(), before);
    if (CallFromPesFrame<bool>(s, pes_fn_140529D30, move) ||
        !CallFromPesFrame<bool>(s, pes_fn_140A53D30, teams(), before, ball, AddressOf(way), AddressOf(range), kFace.keep_reach, 0.0f) ||
        At<int32_t>(match + kMatchPlay) != kInPlay || !CallFromPesFrame<bool>(s, pes_fn_140479470, pads, before))
      before = kNobody;
  }

  const int8_t ahead = int8_t(forward);
  const float fwd = float(ahead);
  Vec3 spot = At<const Vec3>(ball);
  spot.x = spot.x + fwd * kFace.spot_ahead_m;
  float range = kFace.search_range;
  CallFromPesFrame(s, pes_fn_140A4FBC0, teams(), side, AddressOf(spot), AddressOf(way), AddressOf(range), kFace.search_reach,
                   kFace.search_slack, 1, 0);

  // The further the ball is beyond the side's offside line, the wider the search.
  const float line = fwd * At<float>(At<uint64_t>(teams() + kTeamsAnalysis) + uint64_t(int64_t(side)) * kOffsideLineBytes + 0x44);
  const float along = fwd * At<float>(ball);
  const float near = line + kFace.line_near_m, far = line + kFace.line_far_m;
  float part = 0.0f;
  if (!(near >= along)) part = !(along >= far) ? (along - near) / (far - near) : 1.0f;
  range = range + part * kFace.range_more;
  const float reach = part * kFace.reach_more + kFace.reach_base;

  uint32_t kept = before;
  uint32_t chosen = kNobody;
  bool found = false;
  for (uint32_t k = 0; k < 11; ++k) {
    const uint64_t entry = side < 2 ? list + uint64_t(int64_t(side) * 11 + k) * 8 : list;
    const int32_t man = At<int32_t>(entry);
    if (uint32_t(man) > 21 || At<uint8_t>(match + kMatchOnThePitch + man) == 0) continue;
    if (!CallFromPesFrame<bool>(s, pes_fn_140479470, pads, man)) continue;
    if (CallFromPesFrame<bool>(s, pes_fn_140529D30, CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, main(), man))) continue;
    const uint64_t me = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), man);
    float worth = Distance(ball, me);
    float direction = CallFromPesFrame<float>(s, pes_fn_140439EF0, ball, me + kMotionPosition);

    float guard[4] = {way[0]};
    Vec3 other_goal{};
    const float dz = At<float>(ball + 8) - 0.0f;
    other_goal.x = float(-int32_t(ahead)) * At<float>(At<uint64_t>(main() + kMainField));
    const float dx = At<float>(ball) - other_goal.x;
    if (kFace.aside_goal_m2 > dz * dz + dx * dx) {
      float room[4];
      guard[0] = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, AddressOf(room), ball, AddressOf(other_goal)));
    }
    if (0.0f <= direction) {
      if (!(direction < 360.0f)) direction -= 360.0f;
    } else {
      direction += 360.0f;
    }
    const float off = Between(guard[0] - direction);
    float on_the_way = 1.0f;
    if (!(kFace.full_deg >= off)) on_the_way = !(off >= kFace.none_deg) ? (off - kFace.none_deg) / kFace.per_deg : 0.0f;
    worth -= on_the_way * kFace.worth_m;

    if (!CallFromPesFrame<bool>(s, pes_fn_140A53D30, teams(), man, AddressOf(spot), AddressOf(guard), AddressOf(range), reach, kFace.loop_slack)) {
      kept = kNobody;
      continue;
    }
    if (before <= 21 && before != kept) {
      const uint64_t him = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), before);
      if (worth + kFace.keeps_by_m > Distance(ball, him)) return;
    }
    chosen = uint32_t(man);
    found = true;
    break;
  }
  if (!found) chosen = kept;
  if (chosen > 21) return;

  const uint32_t mine = chosen % 11, his = carrier % 11;
  At<uint32_t>(self + kFacerOfCarrier + his * 4) = mine;
  if (mine <= 10) At<uint32_t>(self + kCarrierOfFacer + mine * 4) = his;
  At<float>(self + kFacerWeight + mine * 4) = 1.0f;
  At<uint32_t>(self + kFacer) = chosen;
}
// (self, context)
void AskFacingMan(PesState& s) {
  constexpr uint64_t kBelow = 0x198;  // five registers and 0x170 bytes
  const uint64_t self = s.gpr[RCX], context = s.gpr[RDX];
  s.gpr[RSP] -= kBelow;
  ChooseFacingMan(s, self, context);
  s.gpr[RSP] += kBelow;
}

// Where the play is: the ball where it is or will be met, except for five frames after an event of kind 1 to 3 or 16, when it is where the
// match has it at +0x27A0; and in the later part of the carrier's kick the ball carried 10 m along it (30 m for a short pass).
Vec3 WhereThePlayIs(PesState& s, uint64_t teams) {
  uint32_t man = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
  if (man > 21) man = At<uint32_t>(At<uint64_t>(teams + kTeamsAnalysis) + 0x2483C);
  uint64_t move = 0;
  bool carried = false;
  if (man <= 21) {
    move = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, At<uint64_t>(kMatchMain), man);
    const int32_t kind = At<int8_t>(move + kMoveKind);
    if (CallFromPesFrame<bool>(s, pes_fn_140A6E340, kind)) {
      const uint32_t tenth_of_a_second = CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0) / 10;
      carried = At<uint16_t>(move + kMoveFramesDone) > tenth_of_a_second;
    }
    if (carried) {
      const uint64_t ball = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainBall);
      Vec3 at = At<const Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, ball));
      CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(at), move + kMoveAngle, kind != 9 ? 10.0f : 30.0f);
      return at;
    }
  }
  const uint64_t events = At<uint64_t>(teams + kTeamsEvents), analysis = At<uint64_t>(teams + kTeamsAnalysis);
  const uint64_t event = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0);
  const uint32_t kind = At<uint32_t>(event);
  if (kind - 1 <= 2 || kind == 16) {
    const uint64_t main = At<uint64_t>(kMatchMain);
    const uint32_t since = At<uint32_t>(At<uint64_t>(main + kMainMatch) + kMatchFrame) - At<uint32_t>(event + 0x10);
    const float frames = std::fabs(float(int32_t(since)));
    if (!(int32_t(uint32_t(int64_t(frames))) > 5)) return At<const Vec3>(At<uint64_t>(main + kMainBall) + 0x27A0);
  }
  return At<const Vec3>(analysis + kAnalysisBall);
}
// (out, teams) -> out
void AskWhereThePlayIs(PesState& s) {
  constexpr uint64_t kBelow = 0x38;  // one register and 0x30 bytes
  const uint64_t out = s.gpr[RCX], teams = s.gpr[RDX];
  s.gpr[RSP] -= kBelow;
  At<Vec3>(out) = WhereThePlayIs(s, teams);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(140697560, FindPointToCover, 8, {s.gpr[RCX], sizeof(PointToCover)}, {s.gpr[4] + 0x28, 4})
PES_REPLACE_ANSWERS(140A51D50, AskWayIsOpen, 1)
PES_REPLACE_ANSWERS(140A50E00, AskManToGoFor, 4)
PES_REPLACE_ANSWERS(140972870, AskSlidesNow, 1)
PES_REPLACE_ANSWERS(14063FDC0, AskWhereThePlayIs, 8, {s.gpr[RCX], sizeof(Vec3)})
PES_REPLACE(140531E00, AskFacingMan, {s.gpr[RCX] + kFacer, 4}, {s.gpr[RCX] + kFacerOfCarrier, 44}, {s.gpr[RCX] + kCarrierOfFacer, 44},
            {s.gpr[RCX] + kFacerWeight, 44})
PES_REPLACE(1405BEBD0, AskBallToMeet, {s.gpr[R9], sizeof(Vec3)}, {s.rd(s.gpr[RSP] + 0x30, 8), 1})
