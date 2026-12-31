// The two men PES names for a counter run before it looks at anybody else: one to get into the corner nobody covers (0x14060BDD0), and one to run
// down the side the ball is being taken to (0x14060B590). Both are asked by the counter run's mask (../counter_run/). See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../role.hpp"
#include "../runs/memory.hpp"
#include "../runs/runs.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(141E532D0) X(140A62180) X(140A53F90) X(140A57800) X(140A4C720) X(140A48A30) X(140A489D0) X(140A48A10) X(140A714E0) X(140A64030) X(140596470)  \
  X(140593430) X(140A4C9A0) X(140593BD0) X(140A40000) X(140A63020) X(1404C8E60) X(14043A0A0) X(140A8F7C0) X(1405A4830) X(140596C30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
using pes::Role;
using pes::runs::Context;
using pes::runs::kBodyX;
using pes::runs::kRounding;
using pes::runs::kTeamStates;
using enum pes::runs::Run;
using pes::shape::AddressOf;
using pes::shape::kMatchOnPitch;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr uint64_t kNamed = 0x288, kNamedSecond = 0x28C;  // of the run's object
constexpr uint32_t kNobody = 0xFF;
// The team.
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamRoles = 0x4C00, kTeamPlaces = 0x4B4C, kTeamPlaceBytes = 12,
                   kTeamManRuns = 0x28C, kTeamManStride = 0x40, kTeamRoleOfTheCoach = 0xB748;
constexpr uint32_t kNoRole = 0x30;
constexpr int kRecordKindNamed = 7, kRecordKindSecond = 0x13;  // what counter_run records for them
// The match and its analysis.
constexpr uint64_t kMainMatch = 0x270, kMainPitch = 0x2AA8, kMainBall = 0x40, kMatchSinceBall = 0x11A0, kAnalysisOfMatchAi = 0x18, kAnalysisLines = 0x44,
                   kAnalysisLineBytes = 0x14, kAnalysisBall = 0x2482C, kBodyFacing = 0x554;
constexpr uint64_t kPitchHalfWidth = 0x04, kPitchFar = 0x18, kPitchWingLine = 0x1C;
constexpr int kFoxInTheBox = 2;  // playing style by its bit

// --- the man for the free corner (0x14060BDD0)
constexpr float kSoSoonAfterTheBall_s = 3.0f;
constexpr float kNearTheirLine_m = 22.0f;                               // the ball to their back line
constexpr float kCornerDeep_m = 12.0f, kCornerWide_m = 16.5f;           // the corner counts as covered with an opponent in this box about it
constexpr float kNoneFound = 1000000.0f;
constexpr float kDeepInOurHalf_m = -20.0f;  // the ball at least so far back, and the runner so free
// --- the man down the side (0x14060B590)
constexpr float kAtOnce_s = 3.2f, kLate_s = 5.0f, kLateOnlyDeep_m = 15.0f;  // later than the first, only from deep in the own half, up to the second
constexpr float kBeyondGoalLine_m = 1.0f, kBallInAir_m = 1.0f, kBallDeep_m = -14.0f, kTheirLineHigh_m = 15.0f, kBallToTheirLine_m = -15.0f;
constexpr float kCarrierUnder = 16.0f;  // 0x1404C8E60 of him; OPEN what it measures
constexpr float kCarrierFacing_deg = 100.0f, kCarriedAhead_m = 5.0f, kTurn_deg = 360.0f;
constexpr float kAlreadyOut_m = 15.0f, kNoSpot = 100000.0f;
constexpr float kBehindOpponent = -12.0f, kAcrossFromBall_m = 32.0f, kAheadOfBall_m = 12.0f;
constexpr float kMateOut_m = 18.0f, kMateAtLine_m = 8.0f, kMateAhead_m = -14.0f;

class Search {
 public:
  Search(PesState& s, uint64_t run, uint64_t ctx_at, uint64_t team_arg, uint64_t mask)
      : s_(s), run_(run), c_(At<Context>(ctx_at)), team_arg_(team_arg), mask_(mask) {}

 protected:
  void Start() {
    match_ = At<uint64_t>(Main() + kMainMatch);
    since_ball_ = At<uint32_t>(match_ + kMatchSinceBall);
  }
  uint64_t Analysis() const { return At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi); }
  uint64_t Pitch(uint64_t line) const { return At<uint64_t>(Main() + kMainPitch) + line; }
  uint64_t Body(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  uint32_t Frames(float seconds) { return uint32_t(int64_t(Call<float>(s_, pes_fn_141E532D0) * seconds + kRounding)); }
  float TheirLine() const {
    const int other = uint32_t(c_.side) <= 1 ? c_.side == 0 : 0;
    return At<float>(Analysis() + kAnalysisLines + kAnalysisLineBytes * other);
  }
  bool IsOnThePitch(uint32_t player) const { return player < kPlayers && At<uint8_t>(match_ + kMatchOnPitch + player) != 0; }
  float Forward() const { return float(int8_t(forward_)); }
  Role RoleOf(int man) const { return At<Role>(c_.team + kTeamRoles + 4 * man); }
  // Whether what he is doing gives way to a counter run.
  bool MayRunOn(uint32_t player, int man) {
    const int32_t state = At<int32_t>(c_.team + kTeamStates + 4 * man);
    return Call<bool>(s_, pes_fn_140A40000, state, int(kCounter), player, team_arg_);
  }
  bool Free(uint32_t player, float margin) { return Call<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, player, margin); }
  void Name(uint64_t note, uint32_t player) {
    At<uint32_t>(run_ + note) = player;
    At<uint32_t>(mask_) |= 1u << (player % kTeamSize);
  }

  PesState& s_;
  const uint64_t run_;
  const Context& c_;
  const uint64_t team_arg_, mask_;
  uint64_t match_ = 0;
  uint32_t since_ball_ = 0;
  uint8_t forward_ = 0;
};

// Just after winning the ball in our half, with the ball not far behind their line: whoever of the strikers and wingers is nearest to the corner on
// the ball's side, if no opponent is there.
class FreeCorner : public Search {
 public:
  using Search::Search;

  void Look() {
    if (At<uint32_t>(run_ + kNamed) < kPlayers) return;
    Start();
    if (since_ball_ > Frames(kSoSoonAfterTheBall_s)) return;
    if (Call<int>(s_, pes_fn_140A62180, c_.match_ai, c_.side, 1) != 0) return;
    forward_ = At<uint8_t>(c_.team + kTeamForward);
    Vec3 ball = At<Vec3>(Analysis() + kAnalysisBall);
    const uint32_t anybody = kNobody;
    if (Call<bool>(s_, pes_fn_140A53F90, c_.match_ai, AddressOf(anybody))) {
      const uint64_t now = Call<uint64_t>(s_, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall));
      ball.x = At<float>(now);
      ball.z = At<float>(now + 8);
    }
    const float line = TheirLine();
    if (!Call<bool>(s_, pes_fn_140A4C720, ball.x, line, forward_, kNearTheirLine_m)) return;
    if (Forward() * ball.x > kDeepInOurHalf_m) return;
    const float side = 0.0f > ball.z ? -1.0f : 1.0f;
    const Vec3 corner{line, 0.0f, side * At<float>(Pitch(kPitchHalfWidth))};
    if (Covered(corner)) return;
    const uint32_t best = Nearest(corner);
    if (best < kPlayers) Name(kNamed, best);
  }

 private:
  // An opponent stands there already. A centre-back who keeps to the middle does not count.
  bool Covered(const Vec3& corner) {
    const float wing = At<float>(Pitch(kPitchWingLine));
    const int other = uint32_t(c_.side) <= 1 ? c_.side == 0 : 0;
    for (int man = 0; man < kTeamSize; ++man) {
      const uint32_t player = uint32_t(other * kTeamSize + man);
      if (!IsOnThePitch(player)) continue;
      const uint64_t theirs = Call<uint64_t>(s_, pes_fn_140A48A30, Main(), other);
      if (At<Role>(theirs + kTeamRoles + 4 * man) == Role::kCentreBack) {
        const uint64_t again = Call<uint64_t>(s_, pes_fn_140A48A30, Main(), other);
        if (wing > std::fabs(At<float>(again + kTeamPlaces + kTeamPlaceBytes * man + 8))) continue;
      }
      const Vec3 he = At<Vec3>(Body(player) + kBodyX);
      if (he.x > corner.x - kCornerDeep_m && corner.x + kCornerDeep_m > he.x && he.z > corner.z - kCornerWide_m && corner.z + kCornerWide_m > he.z)
        return true;
    }
    return false;
  }

  uint32_t Nearest(const Vec3& corner) {
    const uint64_t list = Call<uint64_t>(s_, pes_fn_140A714E0, Analysis(), forward_);
    uint32_t best = kNobody;
    float best_distance = kNoneFound;
    for (uint8_t nth = 0; nth < kTeamSize; ++nth) {
      const uint32_t player = At<uint32_t>(list + 8 * (c_.side < 2 ? c_.side * kTeamSize + nth : 0));
      if (player >= kPlayers) continue;
      const int man = int(player % kTeamSize);
      if (RoleOf(man) < Role::kSecondStriker) continue;
      const uint64_t object = Call<uint64_t>(s_, pes_fn_140A489D0, Main(), c_.side);
      if (Call<bool>(s_, pes_fn_140A64030, player, kFoxInTheBox, object, c_.team)) continue;
      if (!Call<bool>(s_, pes_fn_140596470, c_.match_ai, player, AddressOf(corner))) continue;
      if (!Call<bool>(s_, pes_fn_140593430, c_.match_ai, c_.team, player, int(kCounter))) continue;
      if (!Free(player, kDeepInOurHalf_m)) continue;
      if (!Call<bool>(s_, pes_fn_140593BD0, c_.match_ai, player)) continue;
      if (!MayRunOn(player, man)) continue;
      if (At<uint32_t>(c_.team + kTeamRoleOfTheCoach + 4 * man) != kNoRole) continue;
      const uint64_t body = Body(player);
      const float x = At<float>(body + kBodyX);
      if (Forward() * x > At<float>(Pitch(kPitchFar))) continue;
      const float z = At<float>(body + kBodyX + 8) - corner.z, along = x - corner.x;
      const float distance = std::sqrt(z * z + along * along);
      if (best_distance > distance) best = player, best_distance = distance;
    }
    return best;
  }
};

// Just after winning the ball deep, with our man carrying it forward: a striker or winger ahead of the ball on the side he is heading for.
class DownTheSide : public Search {
 public:
  using Search::Search;

  void Look() {
    At<uint32_t>(run_ + kNamedSecond) = kNobody;
    Start();
    forward_ = At<uint8_t>(c_.team + kTeamForward);
    const uint64_t analysed_ball = Analysis() + kAnalysisBall;
    const float far = At<float>(Pitch(kPitchFar));
    if (since_ball_ > Frames(kAtOnce_s)) {
      if (Forward() * At<float>(analysed_ball) > kLateOnlyDeep_m - far) return;
      if (since_ball_ > Frames(kLate_s)) return;
    }
    if (Call<int>(s_, pes_fn_140A62180, c_.match_ai, c_.side, 0) != 0) return;
    const uint32_t anybody = kNobody;
    if (Call<bool>(s_, pes_fn_140A53F90, c_.match_ai, AddressOf(anybody))) return;
    const uint64_t now = Call<uint64_t>(s_, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall));
    if (-far - kBeyondGoalLine_m > Forward() * At<float>(now)) return;
    if (At<float>(now + 4) > kBallInAir_m) return;
    const float ball_x = At<float>(analysed_ball);
    if (ball_x * Forward() > kBallDeep_m) return;
    const float line = TheirLine();
    if (Forward() * line > kTheirLineHigh_m) return;
    if (Call<bool>(s_, pes_fn_140A4C720, line, ball_x, forward_, kBallToTheirLine_m)) return;

    // Our man on the ball: facing forward, not pressed by whatever PES measures.
    const uint32_t carrier = Call<uint32_t>(s_, pes_fn_140A63020, c_.match_ai, c_.side);
    if (carrier >= kPlayers) return;
    if (Call<float>(s_, pes_fn_1404C8E60, Analysis(), carrier) > kCarrierUnder) return;
    float facing = At<float>(Body(carrier) + kBodyFacing);
    if (std::fabs(Call<float>(s_, pes_fn_14043A0A0, At<float>(c_.team + kTeamHeading), facing)) > kCarrierFacing_deg) return;
    Vec3 ahead = At<Vec3>(now);
    if (0.0f > facing) facing += kTurn_deg;
    else if (facing >= kTurn_deg) facing -= kTurn_deg;
    Call(s_, pes_fn_140A8F7C0, AddressOf(ahead), AddressOf(facing), kCarriedAhead_m);
    const float side = 0.0f > ahead.z ? -1.0f : 1.0f;

    if (SomebodyIsThere(side)) return;
    const uint32_t best = Pick(line, side, analysed_ball);
    if (best < kPlayers) Name(kNamedSecond, best);
  }

 private:
  // A named runner is under way already, or a man who is about to set off makes for that side.
  bool SomebodyIsThere(float side) {
    for (int man = 0; man < kTeamSize; ++man) {
      const uint32_t player = uint32_t(c_.side * kTeamSize + man);
      if (!IsOnThePitch(player)) continue;
      if (At<int32_t>(c_.team + kTeamStates + 4 * man) == kCounter) {
        const int kind = At<int32_t>(c_.team + kTeamManRuns + kTeamManStride * man);
        if (kind == kRecordKindSecond || kind == kRecordKindNamed) return true;
      }
      if (!Call<bool>(s_, pes_fn_1405A4830, c_.match_ai, player, 0, 1)) continue;
      Vec3 where{};
      Call(s_, pes_fn_140596C30, AddressOf(where), c_.match_ai, player);
      if ((0.0f > where.z ? -1.0f : 1.0f) == side && std::fabs(where.z) > kAlreadyOut_m) return true;
    }
    return false;
  }

  // The nearest to the spot on their line at the touch line, of those no team-mate is better placed than.
  uint32_t Pick(float line, float side, uint64_t analysed_ball) {
    const float spot_z = side * At<float>(Pitch(kPitchHalfWidth));
    const Vec3 spot{line, 0.0f, spot_z};
    uint32_t best = kNobody;
    float best_distance = kNoSpot;
    for (int man = 0; man < kTeamSize; ++man) {
      const uint32_t player = uint32_t(c_.side * kTeamSize + man);
      if (!IsOnThePitch(player) || RoleOf(man) < Role::kSecondStriker) continue;
      if (!Call<bool>(s_, pes_fn_140593430, c_.match_ai, c_.team, player, int(kCounter))) continue;
      if (!MayRunOn(player, man)) continue;
      if (!Free(player, kBehindOpponent) || Free(player, 0.0f)) continue;
      const uint64_t he = Body(player) + kBodyX;
      if (std::fabs(At<float>(analysed_ball + 8) - At<float>(he + 8)) > kAcrossFromBall_m) continue;
      const float x = At<float>(he), ball_x = At<float>(analysed_ball);
      if (ball_x * Forward() > x * Forward()) continue;
      if (kAheadOfBall_m > std::fabs(x - ball_x)) continue;
      if (!Call<bool>(s_, pes_fn_140596470, c_.match_ai, player, AddressOf(spot))) continue;
      if (BetterPlacedMate(player, he, line, side, spot_z)) continue;
      const float along = At<float>(he) - line, across = At<float>(he + 8) - spot_z;
      const float distance = across * across + along * along;
      if (best_distance > distance) best = player, best_distance = distance;
    }
    return best;
  }

  bool BetterPlacedMate(uint32_t player, uint64_t he, float line, float side, float spot_z) {
    for (int man = 0; man < kTeamSize; ++man) {
      const uint32_t mate = uint32_t(c_.side * kTeamSize + man);
      if (!IsOnThePitch(mate) || mate == player) continue;
      const uint64_t body = Body(mate);
      const float z = At<float>(body + kBodyX + 8);
      if ((0.0f > z ? -1.0f : 1.0f) == side && std::fabs(z) > kMateOut_m && kMateAtLine_m > std::fabs(line - At<float>(body + kBodyX))) return true;
      if (RoleOf(man) < Role::kSecondStriker) continue;
      if (std::fabs(z - spot_z) > std::fabs(At<float>(he + 8) - spot_z)) continue;
      if (Call<bool>(s_, pes_fn_140A4C720, At<float>(he), At<float>(body + kBodyX), forward_, kMateAhead_m)) return true;
    }
    return false;
  }
};

// (the run, what the manager handed out, the team, the mask)
void NameForTheCorner(PesState& s) { FreeCorner(s, s.gpr[RCX], s.gpr[RDX], s.gpr[R8], s.gpr[R9]).Look(); }
void NameForTheSide(PesState& s) { DownTheSide(s, s.gpr[RCX], s.gpr[RDX], s.gpr[R8], s.gpr[R9]).Look(); }

}  // namespace

PES_REPLACE(14060BDD0, NameForTheCorner, {s.gpr[RCX] + kNamed, 4}, {s.gpr[R9], 4})
PES_REPLACE(14060B590, NameForTheSide, {s.gpr[RCX] + kNamedSecond, 4}, {s.gpr[R9], 4})
