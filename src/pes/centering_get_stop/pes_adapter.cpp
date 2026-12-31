// When a man running in for a cross stops (0x14061A640, the centering-get run, action 0x26), with its two tests of where he is (0x14061AD10,
// 0x14061B110). See README.md.
#include <cmath>
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../runs/runs.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(140A627E0) X(140A580A0) X(140A760E0) X(1405A7FE0) X(1405A7BE0) X(140A401C0) X(141E532D0)   \
  X(141E532E0) X(140645BA0) X(140643A30) X(140A72FB0) X(1405A40A0) X(1406431E0) X(140A53460) X(140A6E340) X(140A6C6D0) X(140A4F210) X(140458740)   \
  X(14043C430) X(14043A020) X(14043A0A0) X(140A4C720) X(140642D00) X(140A76240) X(140439EF0) X(140A4C9A0) X(140A4E720) X(1404C8DC0) X(140A41B30)   \
  X(140A41B80) X(140A63950)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
using pes::defence::kTeamAttackHeading;
using pes::defence::kTeamForward;
using pes::defence::kTeamGoesForTheBall;
using pes::defence::kTeamHasTheBall;
using pes::defence::NumberOf;
using pes::runs::Context;
using pes::runs::kBodyX;
using pes::runs::kHistoryBytes;
using pes::runs::kHistoryNow;
using pes::runs::kHistorySince;
using pes::runs::kRounding;
using pes::runs::kTeamHistory;
using pes::runs::kTeamStates;
using pes::shape::AddressOf;
using pes::shape::kInPlay;
using pes::shape::kMatchOnPitch;
using pes::shape::kMatchPlay;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::kWholeTeam;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RDX = 2, R8 = 8 };

constexpr int kCenteringGet = 0x26;
constexpr uint64_t kMainMatch = 0x270, kMainPitch = 0x2AA8, kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C, kAnalysisManOnTheBall = 0x2483C;
// The team: a note of 64 bytes a man, taken with his run (OPEN what its first byte says, beyond the two values read here), a man it names (OPEN
// which) and the roles.
constexpr uint64_t kTeamRunNotes = 0x288, kTeamRunNoteBytes = 0x40, kTeamUnknown4B40 = 0x4B40, kTeamRoles = 0x4C00;
constexpr uint8_t kNote5 = 5, kNote7 = 7;
constexpr int kDefensiveMidfielder = 3, kInstruction7 = 7;  // OPEN which instruction of the coach's
// What a man is giving (0x140A489F0's record): the kind of it and to whom; and the class of his position (0x140A580A0).
constexpr uint64_t kGivesKind = 0x14, kGivesTo = 0x1C, kMotionCode = 0x01;
constexpr int kGives8 = 8, kPositionClass7 = 7, kPositionClass9 = 9;
// The pitch's lines.
constexpr uint64_t kPitchGoalLine = 0x10, kPitchHalfWidth = 0x14, kPitchBoxLine = 0x18, kPitchSixLine = 0x1C, kPitchBoxEdge = 0x20;
constexpr float kCloseBy_m = 0.5f, kLongEnough_s = 3.0f, kCorridorRoom = 10.0f;
constexpr uint8_t kCorridorKind = 12;
constexpr float kVelocity = 0.6944444444444444f;  // over the frames of a second: what the predictions look ahead
constexpr float kRunning_kmh = 32.7f, kTurnedAway_deg = 110.0f;
constexpr float kNear2 = 196.0f, kOverTheLineEdge_m = 2.0f, kBehindLine_m = -1.5f, kVeryNear2 = 100.0f, kBallOut_m = 5.0f, kBoxSlack_m = 3.0f;
constexpr float kShortOfBox_m = 12.0f, kBallAhead_m = 10.0f;
constexpr float kAcross_m = 20.0f, kFar2 = 1024.0f, kWideEdge_m = 2.0f, kAside_m = 3.0f, kPastBall_m = 1.2f, kFacingIt_deg = 70.0f;
constexpr float kShadow = -8.0f, kAlongside_m = 12.0f, kOpenAngle_deg = 90.0f, kOpenRadius_m = 20.0f, kLooking_deg = 65.0f, kStill_kmh = 17.0f;
constexpr float kWaitingOff_m = 4.5f, kInside_m = 1.5f, kFarSide_m = 19.5f;
constexpr float kGoalSide_m = 2.0f, kBackToIt_deg = 95.0f, kMoved2 = 1.44f, kBoxIn_m = 3.0f, kBallBehind_m = 6.0f;

class CenteringStop {
 public:
  CenteringStop(PesState& s, uint64_t ctx_at, uint32_t player) : s_(s), ctx_at_(ctx_at), c_(At<Context>(ctx_at)), player_(player) {}

  bool Stops() {
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    const uint32_t man = NumberOf(player_);
    const uint64_t team = Call<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side);
    if (At<int32_t>(match + kMatchPlay) != kInPlay || At<uint8_t>(c_.team + kTeamHasTheBall) == 0) return true;
    const uint64_t analysis = At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi);
    uint32_t giver = Call<uint32_t>(s_, pes_fn_140A627E0, c_.match_ai, 0);
    const uint32_t on_ball = At<uint32_t>(analysis + kAnalysisManOnTheBall);
    const uint32_t for_ball = At<uint32_t>(c_.team + kTeamGoesForTheBall);
    if (giver >= kPlayers && on_ball >= kPlayers && for_ball >= kPlayers) return true;

    const uint8_t position = Call<uint8_t>(s_, pes_fn_140A580A0, Record(player_));
    if (position == kPositionClass7) {
      const uint64_t one = Body(player_);
      const uint64_t again = Body(player_);
      if (kCloseBy_m > Call<float>(s_, pes_fn_140A760E0, again, one + kBodyX)) return true;
    }
    if (giver >= kPlayers) giver = on_ball < kPlayers ? on_ball : for_ball;
    // While he is being given it (a kind 8 or 9), or the lane to him is free, he keeps going.
    if (giver < kPlayers) {
      const uint64_t record = Record(giver);
      if (At<uint32_t>(record + kGivesTo) == player_ && At<uint32_t>(record + kGivesKind) - kGives8 <= 1) return false;
    }
    if (Call<bool>(s_, pes_fn_1405A7FE0, c_.match_ai, player_, uint8_t(1)) || Call<bool>(s_, pes_fn_1405A7BE0, c_.match_ai, player_)) return false;
    if (WaitsNoMore() || AwayAtTheBack()) return true;
    const uint32_t age = Age(team, man);
    if (age < uint32_t(Call<int>(s_, pes_fn_141E532E0))) return false;
    if (Call<bool>(s_, pes_fn_140645BA0, c_.match_ai, player_)) return true;
    const uint32_t long_enough = uint32_t(int64_t(Call<float>(s_, pes_fn_141E532D0) * kLongEnough_s + kRounding));
    if (age > long_enough && !Call<bool>(s_, pes_fn_140643A30, c_.match_ai, c_.side, player_)) {
      const float room = Call<float>(s_, pes_fn_140A72FB0, At<uint64_t>(Main() + kMainPitch), kCorridorKind, At<float>(analysis + kAnalysisBall),
                                     At<float>(analysis + kAnalysisBall + 8), kCorridorRoom);
      if (0.0f >= room) return true;
    }
    if (position >= kPositionClass9 && Call<bool>(s_, pes_fn_1405A40A0, c_.match_ai, player_)) return true;
    uint32_t out = kWholeTeam;
    if (!Call<bool>(s_, pes_fn_1406431E0, c_.match_ai, player_, AddressOf(out), uint8_t(1))) return true;
    if (Call<bool>(s_, pes_fn_140A53460, c_.match_ai, player_)) return true;
    const int motion = At<int8_t>(Call<uint64_t>(s_, pes_fn_140A48910, Main(), giver) + kMotionCode);
    if (Call<bool>(s_, pes_fn_140A6E340, motion)) return false;
    return InPlace(team, analysis, man);
  }

 private:
  uint64_t Body(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  uint64_t Record(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A489F0, Main(), player); }
  uint32_t Age(uint64_t team, uint32_t man) {
    const uint64_t latest = Call<uint64_t>(s_, pes_fn_140A401C0, team + kTeamHistory + kHistoryBytes * man, 0);
    return At<uint32_t>(latest + kHistoryNow) - At<uint32_t>(latest + kHistorySince);
  }
  float PerFrame() { return kVelocity / Call<float>(s_, pes_fn_141E532D0); }
  float Turn(float from, float to) { return std::fabs(Call<float>(s_, pes_fn_14043A0A0, from, to)); }
  bool Past(float a, float b, uint8_t forward, float slack) { return Call<bool>(s_, pes_fn_140A4C720, a, b, forward, slack); }
  static float Pitch(uint64_t line) { return At<float>(At<uint64_t>(Main() + kMainPitch) + line); }

  // Is he where he should be: by where he is, where he faces and where the ball is.
  bool InPlace(uint64_t team, uint64_t analysis, uint32_t man) {
    const uint64_t body = Body(player_);
    Vec3 moves{};
    const Vec3 velocity = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6C6D0, body, AddressOf(moves), PerFrame()));
    const uint8_t forward = At<uint8_t>(c_.team + kTeamForward);
    float heading = 0.0f;
    Call(s_, pes_fn_140A4F210, AddressOf(heading), forward);
    const float facing = Call<float>(s_, pes_fn_140458740, body, PerFrame());
    const float x = At<float>(body + kBodyX) - At<float>(analysis + kAnalysisBall);
    const float z = At<float>(body + kBodyX + 8) - At<float>(analysis + kAnalysisBall + 8);
    const float speed = std::sqrt(velocity.y * velocity.y + velocity.x * velocity.x + velocity.z * velocity.z);
    const float width = Pitch(kPitchHalfWidth);
    const float distance2 = z * z + x * x;
    const float f = float(int8_t(forward));
    if (Call<float>(s_, pes_fn_14043C430, kRunning_kmh) > speed || Call<float>(s_, pes_fn_14043A020, facing, AddressOf(heading)) > kTurnedAway_deg) {
      // Slow or turned away, near the ball and not out wide: stop once level with the goal line.
      if (kNear2 >= distance2 && width + kOverTheLineEdge_m > std::fabs(At<float>(body + kBodyX + 8)) &&
          Past(f * Pitch(kPitchGoalLine), At<float>(body + kBodyX), forward, kBehindLine_m))
        return true;
    }
    if (kVeryNear2 > distance2 && Past(At<float>(analysis + kAnalysisBall), At<float>(body + kBodyX), forward, 0.0f) &&
        width + kBallOut_m > std::fabs(At<float>(analysis + kAnalysisBall + 8)) && f * At<float>(analysis + kAnalysisBall) > Pitch(kPitchBoxLine))
      return true;
    if (Pitch(kPitchBoxEdge) + kBoxSlack_m > f * At<float>(analysis + kAnalysisBall)) {
      // More of ours running in than the side sends (0x140642D00), and his note is a 5.
      uint8_t running = 0;
      for (int k = 0; k < kTeamSize; ++k) {
        const uint32_t mate = uint32_t(c_.side * kTeamSize + k);
        if (mate < kPlayers && At<uint8_t>(At<uint64_t>(Main() + kMainMatch) + kMatchOnPitch + mate) != 0 &&
            At<int32_t>(c_.team + kTeamStates + 4 * k) == kCenteringGet)
          ++running;
      }
      if (Call<uint8_t>(s_, pes_fn_140642D00, c_.match_ai, c_.side) < running && At<uint8_t>(team + kTeamRunNotes + kTeamRunNoteBytes * man) == kNote5)
        return true;
    }
    if (At<int32_t>(team + kTeamRoles + 4 * man) > kDefensiveMidfielder) return false;
    if (At<uint32_t>(team + kTeamUnknown4B40) == player_) return false;
    if (!(Pitch(kPitchBoxLine) - kShortOfBox_m > f * At<float>(analysis + kAnalysisBall))) return false;
    return Past(At<float>(analysis + kAnalysisBall), At<float>(body + kBodyX), forward, kBallAhead_m);
  }

  // 0x14061AD10: far enough from the play, and not waiting where his note (a 7) says to.
  bool AwayAtTheBack() {
    if (Call<bool>(s_, pes_fn_140643A30, c_.match_ai, c_.side, player_)) return false;
    const uint64_t he = Body(player_) + kBodyX;
    const uint64_t ball = At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi) + kAnalysisBall;
    const float z = At<float>(he + 8) - At<float>(ball + 8);
    if (std::fabs(z) > kAcross_m) return false;
    const float x = At<float>(he) - At<float>(ball);
    if (z * z + x * x > kFar2) return false;
    const float edge = Pitch(kPitchBoxEdge), width = Pitch(kPitchHalfWidth);
    const uint8_t forward = At<uint8_t>(c_.team + kTeamForward);
    const float f = float(int8_t(forward));
    const float towards = Call<float>(s_, pes_fn_140439EF0, he, Call<uint64_t>(s_, pes_fn_140A76240, Body(player_)));
    const float ball_z = At<float>(ball + 8);
    const float heading = At<float>(c_.team + kTeamAttackHeading);
    if (std::fabs(ball_z) > width - kWideEdge_m && std::fabs(ball_z - At<float>(he + 8)) > kAside_m &&
        !Past(At<float>(ball), At<float>(he), forward, kPastBall_m) && f * At<float>(ball) > edge && kFacingIt_deg > Turn(heading, towards))
      return false;
    if (Call<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, player_, kShadow) && !(f * At<float>(he) > edge) &&
        !(std::fabs(At<float>(he) - At<float>(ball)) > kAlongside_m) &&
        !Call<bool>(s_, pes_fn_140A4E720, c_.match_ai, player_, heading, kOpenAngle_deg, kOpenRadius_m, uint8_t(0), uint8_t(0), 0.0f)) {
      const uint64_t body = Body(player_);
      if (!(Turn(heading, Call<float>(s_, pes_fn_140458740, body, PerFrame())) > kLooking_deg)) {
        const uint64_t mover = Body(player_);
        Vec3 moves{};
        const Vec3 velocity = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6C6D0, mover, AddressOf(moves), PerFrame()));
        const float speed = std::sqrt(velocity.z * velocity.z + velocity.x * velocity.x);
        if (!(Call<float>(s_, pes_fn_1404C8DC0, kStill_kmh) > speed)) return false;
      }
    }
    if (At<uint8_t>(c_.team + kTeamRunNotes + kTeamRunNoteBytes * NumberOf(player_)) != kNote7) return true;
    const float wide = std::fabs(At<float>(ball + 8)), depth = f * At<float>(ball);
    return !(Pitch(kPitchSixLine) + kWaitingOff_m > wide && wide > width - kInside_m && Pitch(kPitchBoxLine) + kInside_m > depth &&
             depth > Pitch(kPitchBoxLine) - kFarSide_m);
  }

  // 0x14061B110: goal side of where he was, the ball behind him: nothing more to wait for.
  bool WaitsNoMore() {
    const uint64_t he = Body(player_) + kBodyX;
    const float box = Pitch(kPitchBoxLine);
    const uint8_t forward = At<uint8_t>(c_.team + kTeamForward);
    const float f = float(int8_t(forward));
    if (box - kGoalSide_m > f * At<float>(he)) return false;
    const uint32_t age = Age(c_.team, NumberOf(player_));
    if (age < uint32_t(int64_t(Call<float>(s_, pes_fn_141E532D0) + kRounding))) return false;
    if (Call<uint8_t>(s_, pes_fn_140A580A0, Record(player_)) >= kPositionClass9) return false;
    const uint64_t was = Call<uint64_t>(s_, pes_fn_140A76240, Body(player_));
    const float towards = Call<float>(s_, pes_fn_140439EF0, he, was);
    if (kBackToIt_deg > Turn(At<float>(c_.team + kTeamAttackHeading), towards)) return false;
    const float x = At<float>(he) - At<float>(was), z = At<float>(he + 8) - At<float>(was + 8);
    if (kMoved2 > z * z + x * x) return false;
    const float ball = At<float>(At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi) + kAnalysisBall);
    if (f * ball > box - kBoxIn_m || f * ball > f * At<float>(he)) return false;
    if (kBallBehind_m > std::fabs(At<float>(he) - ball)) return false;
    bool kept = Call<bool>(s_, pes_fn_140A41B30, c_.team, 1, int(NumberOf(player_)));
    if (kept) kept = !Call<bool>(s_, pes_fn_140A41B80, c_.team, 1, player_);
    if (!Call<bool>(s_, pes_fn_140A63950, c_.match_ai, c_.side, kInstruction7, kWholeTeam) && !kept) return true;
    return !Call<bool>(s_, pes_fn_140643A30, c_.match_ai, c_.side, player_);
  }

  PesState& s_;
  const uint64_t ctx_at_;
  const Context& c_;
  const uint32_t player_;
};

// (the kind's object, what the manager handed out, the man) -> true: he stops
void CenteringGetStops(PesState& s) {
  const uint32_t player = uint32_t(s.gpr[R8]);
  CenteringStop stop(s, s.gpr[RDX], player);
  s.gpr[RAX] = stop.Stops();
}

}  // namespace

PES_REPLACE_ANSWERS(14061A640, CenteringGetStops, 1)
