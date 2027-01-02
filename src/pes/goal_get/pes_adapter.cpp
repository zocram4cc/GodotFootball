// The goal-get run (action 0x2A): a man getting on the end of the ball in front of goal. Who sets off and when (0x14061F110, the man who may go
// early 0x14061EF90, the tests on a man 0x14061E690, 0x14061E980 and 0x14061ECE0) and when he stops (0x14061E810). See README.md.
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../player_skills/on_the_pitch.hpp"
#include "../runs/memory.hpp"
#include "../runs/runs.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(14124DAD0) X(140A627E0) X(140A62EA0) X(140A62D90) X(140A62780) X(140A3E190) X(140A714A0)   \
  X(140A71460) X(140A40110) X(140A40050) X(140A4C9A0) X(140A57800) X(140A57720) X(140439E50) X(140A4F210) X(140470D00) X(140439F90) X(140A92D40)   \
  X(14043A0A0) X(140A53DA0) X(140A90D80) X(140A907C0) X(141E532D0) X(141E532E0) X(140A401C0) X(140A42940)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::StackRoom;
using pes::defence::kStopped;
using pes::defence::kTeamForward;
using pes::defence::kTeamHasTheBall;
using pes::defence::NumberOf;
using pes::runs::Context;
using pes::runs::kBodyX;
using pes::runs::kGiftsReaction;
using pes::runs::kHistoryBytes;
using pes::runs::kHistoryNow;
using pes::runs::kHistorySince;
using pes::runs::kRounding;
using pes::runs::kTeamBytes;
using pes::runs::kTeamHistory;
using pes::runs::kTeamStates;
using pes::runs::MeasureOf;
using pes::runs::Ranked;
using pes::runs::Slowness;
using pes::shape::AddressOf;
using pes::shape::kMatchFrame;
using pes::shape::kMatchOnPitch;
using pes::shape::kMatchPlay;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

constexpr int kGoalGet = 0x2A, kState21 = 0x21;
constexpr uint64_t kSince = 0x08;  // of the object the manager keeps for this kind: the frame somebody has been wanted since, or 0
// The match, its analysis, the team.
constexpr uint64_t kMainMatch = 0x270, kMainBall = 0x40, kMainPitch = 0x2AA8, kAnalysisOfMatchAi = 0x18, kEventsOfMatchAi = 0xE0,
                   kAnalysisManOnTheBall = 0x2483C, kTeamHeading = 0x250, kTeamManForTheBall = 0x78;
constexpr uint64_t kTeamUnknown8828 = 0x8828;  // eight bytes a man, by his number (OPEN what): 2 lets a Lurker go early, and keeps the test of the ball's way off him
constexpr uint64_t kTeamUnknown8828Bytes = 8;
constexpr int kUnknown8828 = 2;
constexpr uint32_t kInzaghi = 972;  // the player PES made the early start for; the skill Lurker counts like him
// The latest ball event (0x140A3E190).
constexpr uint64_t kEventKind = 0x00, kEventWho = 0x04, kEventFrame = 0x10, kEventUnknown1C = 0x1C, kEventUnknown2C = 0x2C;
constexpr int kEvent5 = 5;
// The man's motion record (0x140A48910): a byte that says what his body is doing (OPEN the numbers), two frames of it.
constexpr uint64_t kMotionCode = 0x01, kMotionFrom = 0x1A, kMotionTo = 0x1C;
constexpr int kMotion10 = 0x0A, kMotion33 = 0x21, kMotion54 = 0x36;
// The pitch (0x140A48A30's lines) and the ball.
constexpr uint64_t kPitchHalfLength = 0x00, kPitchGoalHalfWidth = 0x08, kPitchGoalLine = 0x10, kBallFuture = 0x27A0;
// Squares of distances to the nearest opponent (the analysis' measure, 0x140A714A0): 7 m, 28 m and 38 m.
constexpr float kMarked = 49.0f, kAlone = 784.0f, kFarFromAll = 1444.0f;
constexpr float kShadow = 1.8f;
constexpr float kTurn_deg = 360.0f, kHalfTurn_deg = 180.0f, kTurn_rad = 6.2831854820251465f, kDegreesPerRadian = 57.2957763671875f;
constexpr float kShortOfGoalLine_m = 3.0f, kOffTheAim_deg = 35.0f, kBestAim = 500.0f;
constexpr float kInsideGoalMouth_m = 8.0f, kShotCone_deg = 90.0f, kShotCone_m = 6.5f;
constexpr float kRun_m = 12.9f, kRunOver = 100.0f, kLate_s = 0.5f, kBallBeside_m = 3.0f;
constexpr int kQuickFrom_fps = 12, kQuickTo_fps = 6, kCandidates = 3, kMostAtOnce = 2;
constexpr float kMotionLasts_s = 0.4f;

class GoalGet {
 public:
  GoalGet(PesState& s, uint64_t ctx_at) : s_(s), ctx_at_(ctx_at), c_(At<Context>(ctx_at)) {}

  void Choose(uint64_t self, uint64_t orders) {
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    if (At<int32_t>(match + kMatchPlay) == kStopped || At<uint8_t>(c_.team + kTeamHasTheBall) == 0) return Forget(self);
    const uint64_t team = Team();
    uint32_t carrier = CallFromPesFrame<uint32_t>(s_, pes_fn_140A627E0, c_.match_ai, 0);
    if (carrier >= kPlayers) carrier = At<uint32_t>(Analysis() + kAnalysisManOnTheBall);
    const uint64_t event = Event();
    if (carrier >= kPlayers) {
      const uint32_t named = CallFromPesFrame<uint32_t>(s_, pes_fn_140A62EA0, c_.match_ai, At<uint64_t>(event + kEventWho));
      if (named < kPlayers && int(named >= kTeamSize) == c_.side) carrier = named;
      if (carrier >= kPlayers) return Forget(self);
    }
    const int motion = At<int8_t>(Motion(carrier) + kMotionCode);
    if (motion != kMotion10 && motion != kMotion33 && motion != kMotion54 && At<int32_t>(event + kEventKind) != kEvent5) return Forget(self);
    Early(orders, carrier);

    // Nobody more while one of ours is at it.
    for (int man = 0; man < kTeamSize; ++man) {
      const uint32_t player = uint32_t(c_.side * kTeamSize + man);
      if (OnThePitch(match, player) && At<int32_t>(team + kTeamStates + 4 * man) == kGoalGet) return Forget(self);
    }
    if (At<uint32_t>(self + kSince) == 0) At<uint32_t>(self + kSince) = At<uint32_t>(match + kMatchFrame);
    const uint32_t now = At<uint32_t>(match + kMatchFrame), since = At<uint32_t>(self + kSince);

    const uint8_t forward = At<uint8_t>(team + kTeamForward);
    const float goal_line = At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchGoalLine);
    std::array<Ranked, kPlayers> ranked;
    std::memcpy(ranked.data(), reinterpret_cast<const void*>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A714A0, Analysis(), forward)), sizeof ranked);
    const Ranked* ours = ranked.data() + c_.side * kTeamSize;

    // A man who has just touched or taken it: at once, within a short time of the event.
    if (motion == kMotion33 || motion == kMotion54) {
      const uint32_t kind = At<uint32_t>(event + kEventUnknown1C);
      if (kind != 5 && kind != 6) return;
      const auto since_event = [&](uint32_t at) { return int(std::fabs(float(int32_t(at - At<uint32_t>(event + kEventFrame))))); };
      const int elapsed = since_event(now);
      if (elapsed < CallFromPesFrame<int>(s_, pes_fn_141E532E0) / kQuickFrom_fps) return;
      if (since_event(now) > CallFromPesFrame<int>(s_, pes_fn_141E532E0) / kQuickTo_fps) return;
      int set = 0;
      for (int i = 0; i < kCandidates; ++i) {
        const uint32_t player = ours[i].player;
        if (!May(orders, player, carrier) || BallFirst(player)) continue;
        SetOff(orders, NumberOf(player));
        if (++set >= kMostAtOnce) break;
      }
      return;
    }

    // Else the first of the three best placed who stands off the way from the ball to their goal in the direction wanted.
    float aim = 0.0f;
    {
      Vec3 goal{};
      CallFromPesFrame(s_, pes_fn_140A62780, AddressOf(goal), c_.match_ai, Other());
      const uint64_t ball = CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall));
      float to_goal = 0.0f, scratch = 0.0f;
      CallFromPesFrame(s_, pes_fn_140439E50, AddressOf(to_goal), ball, AddressOf(goal));
      float heading = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A4F210, AddressOf(scratch), forward));
      const float off = Shortest(Wrap(to_goal) - heading);
      CallFromPesFrame(s_, pes_fn_140470D00, AddressOf(heading), AddressOf(to_goal), off);
      aim = Wrap(to_goal + kHalfTurn_deg);
    }
    for (int i = 0; i < kCandidates; ++i) {
      const uint32_t player = ours[i].player;
      if (!May(orders, player, carrier)) continue;
      // Not so soon after a man was first wanted, the slower he is.
      const float ability = At<uint8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_14124DAD0, CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), player)) + kGiftsReaction);
      const float slowness = Slowness(ability);
      if (int(int64_t(CallFromPesFrame<float>(s_, pes_fn_141E532D0) * slowness)) > int(std::fabs(float(int32_t(now - since))))) continue;
      const uint64_t body = Body(player);
      if (float(int8_t(forward)) * At<float>(body + kBodyX) > goal_line - kShortOfGoalLine_m) continue;
      const float way = Wrap(Wrap(CallFromPesFrame<float>(s_, pes_fn_140439F90, Analysis(), int32_t(int8_t(forward)), player)) + kHalfTurn_deg);
      const float off = std::fabs(Shortest(way - aim));
      if (off > kOffTheAim_deg) continue;
      if (Shadowed(player) || BallFirst(player)) continue;
      // PES keeps a best aim, from 500: the first that passes is under it, unless its aim is no number, which ends the search with nobody.
      if (off < kBestAim) SetOff(orders, NumberOf(player));
      return;
    }
  }

  bool Stops(uint32_t player) {
    if (At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchPlay) == kStopped) return true;
    const uint64_t team = Team();
    if (At<uint8_t>(team + kTeamHasTheBall) == 0) return true;
    const uint64_t measures = CallFromPesFrame<uint64_t>(s_, pes_fn_140A714A0, Analysis(), At<uint8_t>(team + kTeamForward));
    if (player >= kPlayers || kMarked > MeasureOf(measures, player) || BallFirst(player)) return true;
    const uint64_t latest = CallFromPesFrame<uint64_t>(s_, pes_fn_140A401C0, team + kTeamHistory + kHistoryBytes * NumberOf(player), 0);
    const uint32_t age = At<uint32_t>(latest + kHistoryNow) - At<uint32_t>(latest + kHistorySince);
    if (age < uint32_t(CallFromPesFrame<int>(s_, pes_fn_141E532E0)) >> 1) return false;  // half a second at least
    const uint32_t carrier = CallFromPesFrame<uint32_t>(s_, pes_fn_140A627E0, c_.match_ai, 0);
    if (carrier < kPlayers) {
      if (At<uint8_t>(Motion(carrier) + kMotionCode) != kMotion10) return true;
    } else {
      const uint64_t event = Event();
      if (At<int32_t>(event + kEventKind) != kEvent5 || At<uint8_t>(event + kEventUnknown2C) == 0) return true;
    }
    if (age <= uint32_t(CallFromPesFrame<int>(s_, pes_fn_141E532E0)) * 2) return false;  // then, to two seconds
    return At<uint32_t>(team + kTeamManForTheBall) != player;
  }

 private:
  uint64_t Team() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side); }
  uint64_t Analysis() const { return At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi); }
  uint64_t Event() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(c_.match_ai + kEventsOfMatchAi), 0); }
  uint64_t Motion(uint32_t player) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), player); }
  uint64_t Body(uint32_t player) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  int Other() const { return uint32_t(c_.side) <= 1 ? c_.side == 0 : 0; }
  static bool OnThePitch(uint64_t match, uint32_t player) { return player < kPlayers && At<uint8_t>(match + kMatchOnPitch + player) != 0; }
  static void Forget(uint64_t self) { At<uint32_t>(self + kSince) = 0; }
  void SetOff(uint64_t orders, uint32_t man) { CallFromPesFrame(s_, pes_fn_140A42940, orders, man, kGoalGet); }
  bool IsALurker(uint32_t player) {  // PES asks the man's number
    return CallFromPesFrame<uint32_t>(s_, pes_fn_140A62D90, c_.match_ai, player, 0) == kInzaghi ||
           pes::player_skills::HasOnThePitch(s_, player, pes::player_skills::Skill::kLurker);
  }
  bool LeftToHimself(uint32_t man) { return At<int32_t>(Team() + kTeamUnknown8828 + kTeamUnknown8828Bytes * man) == kUnknown8828; }

  static float Wrap(float deg) { return 0.0f > deg ? deg + kTurn_deg : deg >= kTurn_deg ? deg - kTurn_deg : deg; }
  static float Shortest(float deg) {
    if (!(std::fabs(deg) > kHalfTurn_deg)) return deg;
    return deg - (0.0f > deg ? -1.0f : 1.0f) * kTurn_deg;
  }
  float Bearing(float x, float z, float from_x, float from_z) {
    if (x == from_x && z == from_z) return 0.0f;  // asked before the difference: two like infinities are the same place to PES
    float way = CallFromPesFrame<float>(s_, pes_fn_140A92D40, x - from_x, z - from_z);
    if (0.0f > way) way += kTurn_rad;
    return way * kDegreesPerRadian;
  }

  // Inzaghi, or a Lurker, may go before the others are asked, if his side's setting for him is 2.
  void Early(uint64_t orders, uint32_t carrier) {
    const int motion = At<int8_t>(Motion(carrier) + kMotionCode);
    int man = 0;
    uint32_t player = 0;
    for (;; ++man) {
      if (man >= kTeamSize) return;
      player = uint32_t(c_.side * kTeamSize + man);
      if (IsALurker(player)) break;
    }
    if (!LeftToHimself(NumberOf(player))) return;
    if (At<int32_t>(c_.team + kTeamStates + 4 * man) == kGoalGet) return;
    if (!May(orders, player, carrier) || BallFirst(player)) return;
    if (motion == kMotion33) {
      const int length = int(At<uint16_t>(Motion(carrier) + kMotionTo)) - int(At<uint16_t>(Motion(carrier) + kMotionFrom));
      if (length > int(int64_t(CallFromPesFrame<float>(s_, pes_fn_141E532D0) * kMotionLasts_s + kRounding))) return;
    } else if (Shadowed(player)) {
      return;
    }
    SetOff(orders, uint32_t(man));
  }

  // On the pitch, not the carrier, not busy with something that counts for more, and with room: neither marked nor far from everybody.
  bool May(uint64_t orders, uint32_t player, uint32_t carrier) {
    if (!OnThePitch(At<uint64_t>(Main() + kMainMatch), player) || player == carrier) return false;
    const int32_t state = At<int32_t>(c_.team + kTeamStates + 4 * NumberOf(player));
    const int priority = CallFromPesFrame<int>(s_, pes_fn_140A40110, state, player, orders);
    if (priority < CallFromPesFrame<int>(s_, pes_fn_140A40050, kGoalGet)) return false;
    if (state == kState21) return false;
    const float room = MeasureOf(CallFromPesFrame<uint64_t>(s_, pes_fn_140A714A0, Analysis(), At<uint8_t>(c_.team + kTeamForward)), player);
    if (room > kAlone || kMarked > room) return false;
    Body(player);  // asked and not used
    return !CallFromPesFrame<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, player, kShadow);
  }

  // Inside the wedge from the ball to the two posts, or, near the middle, in the way of a shot.
  bool Shadowed(uint32_t player) {
    const uint64_t team = Team();
    const uint8_t forward = At<uint8_t>(team + kTeamForward);
    const float bar = CallFromPesFrame<float>(s_, pes_fn_140A71460, Analysis(), forward);
    if (bar > kFarFromAll) return false;
    if (MeasureOf(CallFromPesFrame<uint64_t>(s_, pes_fn_140A714A0, Analysis(), forward), player) > bar) return false;
    const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
    const float f = float(int8_t(forward));
    const float goal_half = f * At<float>(pitch + kPitchGoalHalfWidth), goal_x = f * At<float>(pitch + kPitchHalfLength);
    Vec3 ball = At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall)));
    ball = {ball.x * f, ball.y * f, ball.z * f};
    const Vec3 he = At<Vec3>(Body(player) + kBodyX);
    const float his = Bearing(he.x * f, he.z * f, ball.x, ball.z);
    const float one = Bearing(goal_x, -goal_half, ball.x, ball.z);
    const float other = Bearing(goal_x, goal_half, ball.x, ball.z);
    if (CallFromPesFrame<float>(s_, pes_fn_14043A0A0, one, his) > 0.0f && 0.0f > CallFromPesFrame<float>(s_, pes_fn_14043A0A0, other, his)) return true;
    if (!(kInsideGoalMouth_m > std::fabs(ball.z))) return false;
    return CallFromPesFrame<bool>(s_, pes_fn_140A53DA0, c_.match_ai, player, AddressOf(ball), At<float>(team + kTeamHeading), kShotCone_deg, kShotCone_m, 0.0f);
  }

  // He would be where his way to their goal crosses the ball's way well before the ball, or the ball passes right by him.
  bool BallFirst(uint32_t player) {
    if (IsALurker(player) && LeftToHimself(NumberOf(player))) return false;
    if (At<int32_t>(Event() + kEventKind) != kEvent5) return false;
    const uint64_t ball = At<uint64_t>(Main() + kMainBall);
    const uint64_t now = CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, ball);
    const uint64_t he = Body(player) + kBodyX;
    Vec3 goal{};
    CallFromPesFrame(s_, pes_fn_140A62780, AddressOf(goal), c_.match_ai, Other());
    Vec3 cross{};
    if (CallFromPesFrame<bool>(s_, pes_fn_140A90D80, AddressOf(cross), now, ball + kBallFuture, he, AddressOf(goal))) {
      const float his_x = At<float>(he) - cross.x, his_z = At<float>(he + 8) - cross.z;
      const float his_way = std::sqrt(his_z * his_z + his_x * his_x);
      const float his_frames = his_way / (kRunOver / (CallFromPesFrame<float>(s_, pes_fn_141E532D0) * kRun_m));
      const Vec3 moves = At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57720, ball));
      const float speed = std::sqrt(moves.y * moves.y + moves.x * moves.x + moves.z * moves.z);
      const float per_frame = speed / CallFromPesFrame<float>(s_, pes_fn_141E532D0);
      const float ball_x = At<float>(now) - cross.x, ball_z = At<float>(now + 8) - cross.z;
      const float late = float(uint32_t(int64_t(CallFromPesFrame<float>(s_, pes_fn_141E532D0) * kLate_s + kRounding)));
      if (late + std::sqrt(ball_z * ball_z + ball_x * ball_x) / per_frame > his_frames) return true;
    }
    Vec3 touches[4]{};
    uint32_t unused = 0;
    return CallFromPesFrame<int>(s_, pes_fn_140A907C0, AddressOf(touches), AddressOf(unused), now, ball + kBallFuture, he, kBallBeside_m) > 0;
  }

  PesState& s_;
  const uint64_t ctx_at_;
  const Context& c_;
};

// (the kind's object, the team's orders, what the manager handed out): sets men off by itself, answers nothing
void GoalGetChoose(PesState& s) {
  const StackRoom room(s, 0x218);
  const uint64_t self = s.gpr[RCX], orders = s.gpr[RDX];
  GoalGet(s, s.gpr[R8]).Choose(self, orders);
}

// (the kind's object, what the manager handed out, the man) -> true: he stops
void GoalGetStops(PesState& s) {
  const StackRoom room(s, 0x28);
  const uint32_t player = uint32_t(s.gpr[R8]);
  GoalGet run(s, s.gpr[RDX]);
  s.gpr[RAX] = run.Stops(player);
}

}  // namespace

PES_REPLACE(14061F110, GoalGetChoose, {s.gpr[RCX] + kSince, 4}, {s.gpr[RDX], kTeamBytes})
PES_REPLACE_ANSWERS(14061E810, GoalGetStops, 1)
