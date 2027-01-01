// 0x1405988F0 (rcx the match's AI, edx the man, r8 where to, r9b whether he must be able to turn there) -> xmm0: the score of the best spot level
// with where the man of the ball will be, tried every 2 m to both sides; -1 when there is none. UNPROVEN: not built, not compared.
#include <bit>
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                          \
  X(140A48A30) X(140A48A10) X(140A63020) X(140A627E0) X(141E532D0) X(140A76240) X(140A92D40) X(140A6C6D0) X(140599E90) X(1405A0F30) X(140439EF0) \
  X(14043A0A0) X(1415A1780) X(1404C8DC0) X(140458740) X(140A8F7C0) X(1405A5670) X(140A714A0) X(1405AC6A0) X(140596470) X(140A75740)              \
  X(1405A4830) X(140A71560) X(1404587B0) X(1405A3080) X(14059A790)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using namespace pes::run_spot;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamGrid = 0xBAB4, kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C,
                   kMainPitch = 0x2AA8, kBodyPlace = 0x55C, kBodyVelocity = 0x574;
constexpr uint64_t kGridRow = 0x21;
constexpr uint64_t kStack = 0x1D8;

class Spot {
 public:
  Spot(PesState& s, uint64_t matchAi, uint32_t player) : s_(s), matchAi_(matchAi), player_(player), side_(player >= uint32_t(kTeamSize) && player < kPlayers) {}

  float Find(uint64_t out, bool mustTurn) {
    forward_ = At<uint8_t>(Team() + kTeamForward);
    heading_ = At<float>(Team() + kTeamHeading);
    const uint64_t body = Body(player_);
    const Vec3& ball = At<Vec3>(At<uint64_t>(matchAi_ + kAnalysisOfMatchAi) + kAnalysisBall);
    const Vec3& he = At<Vec3>(body + kBodyPlace);
    owner_ = Run<uint32_t>(pes_fn_140A63020, matchAi_, side_);
    if (owner_ >= kPlayers) return kNumbers.no_score;
    const Vec3 ballCopy = ball;
    Where(ballCopy);
    const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
    const float deep = At<float>(pitch), halfWidthField = At<float>(pitch + 4), halfLength = At<float>(pitch + 0x18), box = At<float>(pitch + 0x14);
    const uint64_t aim = Run(pes_fn_140A76240, Body(player_));
    const Vec3& to = At<Vec3>(aim);
    const float toAim = to.z == he.z && to.x == he.x ? 0.0f : Degrees(to.x - he.x, to.z - he.z);
    const float moving = MovingDirection(Body(player_));
    const float line = Run<float>(pes_fn_140599E90, matchAi_, side_, player_, 0);
    const bool free = Ask(pes_fn_1405A0F30, matchAi_, player_);
    const bool carried = CarrierSide();
    const bool keepOff = Ask(pes_fn_1405A5670, matchAi_, side_);
    const uint64_t others = Run(pes_fn_140A714A0, At<uint64_t>(matchAi_ + kAnalysisOfMatchAi), forward_);

    float result = kNumbers.no_score, bestTurn = 10000.0f;
    int32_t best = -10000;
    Vec3 spot{fromX_, 0.0f, 0.0f};
    for (int pass = 0; pass < 2; ++pass) {
      const float way = pass == 0 ? 1.0f : -1.0f;
      const float step = way + way;
      float z = step + fromZ_ + step;
      spot.z = z;
      float apart = std::fabs(fromZ_ - z);
      if (apart > kNumbers.across_most_m) continue;
      const float widest = halfWidthField - kNumbers.touchline_margin_m;
      for (;; z += step, spot.z = z, apart = std::fabs(fromZ_ - z)) {
        if (apart > kNumbers.across_most_m) break;
        const float wide = std::fabs(z);
        if (wide > widest) break;
        if (std::fabs(he.z - z) > kNumbers.from_me_m) continue;
        if (Sign(he.z - fromZ_) != way && !Ask(pes_fn_1405AC6A0, matchAi_, player_, AddressOf(spot))) continue;
        const float forward = float(int8_t(forward_));
        if (forward * ball.x > halfLength && std::fabs(ball.z) > box + kNumbers.box_slack_m && Sign(ball.z) == way) continue;
        if (keepOff && kNumbers.ball_clear_m > std::fabs(ball.z - z)) continue;
        if (!Ask(pes_fn_140596470, matchAi_, player_, AddressOf(spot))) continue;
        const Box room = RoomRound(forward, he.x, deep, z);
        const float apartSquared = apart * apart;
        const float dz = he.z - z, dx = he.x - fromX_;
        const float mine = dz * dz + dx * dx;
        if (kNumbers.near_carrier_m > std::fabs(z - fromZ_) && mine > apartSquared) continue;
        if (carried && mine > apartSquared && kNumbers.near_squared > apartSquared && carrierWay_ == way) continue;
        const float angle = z == he.z && fromX_ == he.x ? 0.0f : Degrees(fromX_ - he.x, z - he.z);
        if (mustTurn && !free) {
          if (std::fabs(Diff(toAim, angle)) > kNumbers.off_aim_deg && std::fabs(he.z - z) > kNumbers.off_aim_across_m) continue;
          if (std::fabs(Diff(angle, moving)) > kNumbers.off_aim_deg) continue;
        }
        if (Marked(others, room, ball, he, z, way)) continue;

        Vec3 place{line, 0.0f, z};
        const uint8_t cell = Run<uint8_t>(pes_fn_140A71560, halfWidthField, AddressOf(place));
        const uint64_t team = Team();
        const int64_t row = Run<int32_t>(pes_fn_1404587B0, player_);
        const float roomThere = float(At<int32_t>(team + uint64_t(row * int64_t(kGridRow) + cell) * 4 + kTeamGrid));
        if (kNumbers.least_room > roomThere) continue;
        if (Ask(pes_fn_1405A3080, matchAi_, player_, AddressOf(place), 1, 0)) continue;
        int32_t score = Run<int32_t>(pes_fn_14059A790, matchAi_, player_, AddressOf(room));
        if (mustTurn && Sign(to.z - fromZ_) != Sign(room.z - fromZ_)) score -= kNumbers.wrong_side_penalty;
        const float turn = std::fabs(Diff(angle, heading_));
        if (score < best || (score == best && !(bestTurn > turn))) continue;
        bestTurn = turn;
        At<Vec3>(out) = Vec3{fromX_, 0.0f, z};
        best = score;
        result = float(score);
      }
    }
    return result;
  }

 private:
  // Where the man of the ball will be in 0.3 s; the ball itself while nobody has it.
  void Where(const Vec3& ball) {
    if (Run<uint32_t>(pes_fn_140A627E0, matchAi_, 0) >= kPlayers) {
      fromX_ = ball.x;
      fromZ_ = ball.z;
      return;
    }
    const uint32_t frames = uint32_t(int64_t(FrameRate() * kNumbers.ahead_s + 0.5f));
    const uint64_t body = Body(owner_);
    const float t = float(frames);
    fromX_ = t * At<float>(body + kBodyVelocity) + At<float>(body + kBodyPlace);
    fromZ_ = t * At<float>(body + kBodyVelocity + 8) + At<float>(body + kBodyPlace + 8);
  }

  float Degrees(float x, float z) {
    float angle = Run<float>(pes_fn_140A92D40, x, z);
    if (0.0f > angle) angle += kTurn_rad;
    return angle * kDegreesPerRadian;
  }
  float Diff(float a, float b) { return Run<float>(pes_fn_14043A0A0, a, b); }

  // 0x140A6C6D0 writes the man's way over a step and hands back where it wrote it.
  const Vec3& Velocity(uint64_t body, Vec3* buffer) {
    const float rate = FrameRate();
    return At<Vec3>(Run(pes_fn_140A6C6D0, body, AddressOf(buffer[0]), kNumbers.slow_step / rate));
  }

  float MovingDirection(uint64_t body) {
    Vec3 buffer[2];
    const Vec3& v = Velocity(body, buffer);
    return v.z == 0.0f && v.x == 0.0f ? 0.0f : Degrees(v.x, v.z);
  }

  bool AcrossTheHeading(float direction) {
    const float off = std::fabs(Diff(heading_, direction));
    return !(kNumbers.ahead_least_deg > off) && !(off > kNumbers.ahead_most_deg);
  }

  float SpeedSquaredRoot(uint64_t body) {
    Vec3 buffer[2];
    const Vec3& v = Velocity(body, buffer);
    return Run<float>(pes_fn_1415A1780, GroundSpeed(v));
  }

  // Which side the man of the ball is taking it to, judged by his aim or else by the way he moves.
  bool CarrierSide() {
    carrierWay_ = 0.0f;
    if (Run<uint32_t>(pes_fn_140A627E0, matchAi_, 0) < kPlayers) {
      const uint64_t body = Body(owner_);
      const Vec3& at = At<Vec3>(body + kBodyPlace);
      const uint64_t aim = Run(pes_fn_140A76240, body);
      const Vec3& to = At<Vec3>(aim);
      const float z = at.z - to.z, x = at.x - to.x;
      if (!(4.0f > z * z + x * x) && AcrossTheHeading(Run<float>(pes_fn_140439EF0, AddressOf(at), aim))) {
        const float speed = SpeedSquaredRoot(body);
        if (!(Run<float>(pes_fn_1404C8DC0, kNumbers.moving_speed) > speed)) {
          carrierWay_ = Sign(to.z - at.z);
          Unused();
          return true;
        }
      }
    }
    if (Run<uint32_t>(pes_fn_140A627E0, matchAi_, 0) >= kPlayers) return false;
    const uint64_t body = Body(owner_);
    const float speed = SpeedSquaredRoot(body);
    if (Run<float>(pes_fn_1404C8DC0, kNumbers.turning_speed) > speed) return false;
    const float rate = FrameRate();
    const float angle = Run<float>(pes_fn_140458740, body, kNumbers.slow_step / rate);
    if (!AcrossTheHeading(angle)) return false;
    Vec3 place[2] = {At<Vec3>(body + kBodyPlace)};
    float direction = WrappedOnce(angle);
    Run<void>(pes_fn_140A8F7C0, AddressOf(place), AddressOf(direction), kNumbers.lead_m);
    carrierWay_ = Sign(place[0].z - At<float>(body + kBodyPlace + 8));
    Unused();
    return true;
  }

  // PES asks these two and throws the answers away.
  void Unused() {
    Run<float>(pes_fn_1404C8DC0, 15.0f);
    Run<float>(pes_fn_1404C8DC0, kNumbers.turning_speed);
  }

  // Is the spot taken: a man in the room round it close by along the pitch, or a team mate near the ball already on that side.
  bool Marked(uint64_t others, const Box& room, const Vec3& ball, const Vec3& he, float z, float way) {
    for (int k = 0; k < kTeamSize; ++k) {
      const uint32_t other = At<uint32_t>(others + 8 * uint64_t(side_ * kTeamSize + k));
      if (other >= kPlayers) break;
      if (other == player_ || other == owner_) continue;
      const uint64_t body = Body(other);
      const Vec3& at = At<Vec3>(body + kBodyPlace);
      const float speed = SpeedSquaredRoot(body);
      const int64_t frames = int64_t(FrameRate() * kNumbers.predict_s + 0.5f);
      Vec3 buffer[2];
      Run<void>(pes_fn_140A75740, body, AddressOf(buffer[0]), frames, AddressOf(at), speed, 0);
      if (Inside(room, buffer[0]) || Inside(room, at)) {
        if (std::fabs(he.x - at.x) > kNumbers.marker_along_m) return true;
        if (std::fabs(z) > kNumbers.marker_far_out_m && std::fabs(z - he.z) > kNumbers.marker_across_m) return true;
      }
      if (!Ask(pes_fn_1405A4830, matchAi_, other, 0, 1)) continue;
      if (!(kNumbers.support_x_m > std::fabs(at.x - ball.x))) continue;
      const float across = at.z - ball.z;
      if (!(kNumbers.support_z_m > std::fabs(across))) continue;
      if (Sign(across) == way) return true;
    }
    return false;
  }

  template <typename Result = uint64_t, typename... Arguments>
  Result Run(void (*function)(PesState&), Arguments... arguments) {
    return pes::CallFromPesFrame<Result>(s_, function, arguments...);
  }
  template <typename... Arguments>
  bool Ask(void (*function)(PesState&), Arguments... arguments) {
    return pes::CallFromPesFrame<bool>(s_, function, arguments...);
  }
  uint64_t Team() { return Run(pes_fn_140A48A30, Main(), side_); }
  uint64_t Body(uint32_t man) { return Run(pes_fn_140A48A10, Main(), man); }
  float FrameRate() { return Run<float>(pes_fn_141E532D0); }

  PesState& s_;
  const uint64_t matchAi_;
  const uint32_t player_;
  const int side_;
  uint32_t owner_ = 0;
  uint8_t forward_ = 0;
  float heading_ = 0, fromX_ = 0, fromZ_ = 0, carrierWay_ = 0;
};

void FindSpot(PesState& s) {
  const uint64_t matchAi = s.gpr[RCX], out = s.gpr[R8], entry = s.gpr[RSP];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const bool mustTurn = uint8_t(s.gpr[R9]) != 0;
  s.gpr[RSP] = entry - kStack;
  const float score = Spot(s, matchAi, player).Find(out, mustTurn);
  s.gpr[RSP] = entry;
  s.xmm[0][0] = std::bit_cast<uint32_t>(score);
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(1405988F0, FindSpot, {s.gpr[R8], sizeof(Vec3)})
