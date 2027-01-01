// 0x1405A9430 (rcx the match's AI, edx the man): does he have a partner running beside him? The aim 0x140596C30 gives lies on the ball's side and off
// the heading; the partner 0x140A62850 names is on the same side of him as the ball, about as fast, and behind him on the slant.
// PES's bug, kept: the test of the partner against the ball compares the man's own place with itself, so it passes only with the partner beyond the
// ball in z. UNPROVEN: not built, not compared.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X)                                                                                                                           \
  X(140A48A30) X(140A48A10) X(140596C30) X(140A92D40) X(14043A0A0) X(140A62850) X(140A53DA0) X(141E532D0) X(140A6C6D0) X(1415A1780) X(1404C8DC0) \
  X(140439EF0)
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
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kTeamHeading = 0x250, kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C, kBodyPlace = 0x55C;
constexpr float kAimOff_deg = 22.0f, kBearing_deg = 40.0f, kWayLength_m = 10.0f, kWayShare = 0.8f, kSlowStep = 0.6944444f, kSpeedApart = 8.0f,
                kBallAhead_deg = 28.0f, kSlant_deg = 35.0f, kTurn_rad = 6.2831855f, kDegreesPerRadian = 57.295776f;
constexpr uint64_t kStack = 0xD8;

float Sign(float v) { return 0.0f > v ? -1.0f : 1.0f; }

class Partner {
 public:
  explicit Partner(PesState& s) : s_(s) {}

  bool Has(uint64_t matchAi, uint32_t player) {
    const int side = player >= uint32_t(kTeamSize) && player < kPlayers;
    const float heading = At<float>(Run(pes_fn_140A48A30, Main(), side) + kTeamHeading);
    const uint64_t body = Run(pes_fn_140A48A10, Main(), player);
    float buffer[4] = {};
    Run<void>(pes_fn_140596C30, AddressOf(buffer), matchAi, player);
    const uint64_t analysis = At<uint64_t>(matchAi + kAnalysisOfMatchAi);
    const Vec3& he = At<Vec3>(body + kBodyPlace);
    const Vec3& ball = At<Vec3>(analysis + kAnalysisBall);
    const float aimX = buffer[0], aimZ = buffer[2];
    if (Sign(ball.z - he.z) != Sign(aimZ - he.z)) return false;
    float bearing = 0.0f;
    if (!(aimZ == he.z && aimX == he.x)) {
      bearing = Run<float>(pes_fn_140A92D40, aimX - he.x, aimZ - he.z);
      if (0.0f > bearing) bearing += kTurn_rad;
      bearing *= kDegreesPerRadian;
    }
    if (kAimOff_deg > std::fabs(Diff(heading, bearing))) return false;

    const uint32_t other = Run<uint32_t>(pes_fn_140A62850, matchAi, player);
    const uint64_t his = Run(pes_fn_140A48A10, Main(), other);
    const Vec3& him = At<Vec3>(his + kBodyPlace);
    const float mine = At<float>(body + kBodyPlace + 8);
    if (Sign(ball.z - him.z) == Sign(mine - mine)) return false;
    if (Sign(ball.z - mine) != Sign(him.z - mine)) return false;
    if (!Run<bool>(pes_fn_140A53DA0, matchAi, other, AddressOf(he), bearing, kBearing_deg, kWayLength_m, kWayShare)) return false;

    const Vec3 ownWay = Way(body);
    const Vec3 hisWay = Way(his);
    const float own = Speed(ownWay);
    const float theirs = Speed(hisWay);
    const float apart = std::fabs(own - theirs);
    if (apart > Run<float>(pes_fn_1404C8DC0, kSpeedApart)) return false;
    const float toHim = Run<float>(pes_fn_140439EF0, AddressOf(ball), AddressOf(him));
    if (kBallAhead_deg > std::fabs(Diff(heading, toHim))) return false;
    const float between = Run<float>(pes_fn_140439EF0, AddressOf(he), AddressOf(him));
    return !(kSlant_deg > std::fabs(Diff(heading, between)));
  }

 private:
  Vec3 Way(uint64_t body) {
    float buffer[4] = {};
    const float rate = Run<float>(pes_fn_141E532D0);
    return At<Vec3>(Run(pes_fn_140A6C6D0, body, AddressOf(buffer), kSlowStep / rate));
  }
  float Speed(const Vec3& v) { return Run<float>(pes_fn_1415A1780, v.z * v.z + v.x * v.x); }
  float Diff(float a, float b) { return Run<float>(pes_fn_14043A0A0, a, b); }
  template <typename Result = uint64_t, typename... Arguments>
  Result Run(void (*function)(PesState&), Arguments... arguments) {
    return pes::CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
};

void HasPartner(PesState& s) {
  const uint64_t matchAi = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kStack;
  s.gpr[RAX] = Partner(s).Has(matchAi, player);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A9430, HasPartner, 1)
