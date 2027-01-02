// Between PES's match and rules.hpp: 0x1406177B0, asked by 0x14061C120.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(140644210) X(140A48A10) X(141E532D0) X(140A6C6D0) X(140458740) X(14043A0A0) X(140A714E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;
using namespace pes::goes_near_ball;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kCtxTeam = 0x8, kCtxSide = 0x18;  // of the caller's object; its first field is the match AI
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kBallX = 0x2482C, kBallZ = 0x24834;
constexpr uint64_t kBodyPlace = 0x55C, kTeamHeading = 0x250, kTeamForward = 0x254, kMainPitch = 0x2AA8, kPitchForward = 0x20, kPitchWidth = 0x14;
constexpr float kSpeedPerFrame = 0.6944444179534912f;  // 2500 / 3600

uint64_t Man(PesState& s, uint32_t man) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man); }
float Rate(PesState& s) { return CallFromPesFrame<float>(s, pes_fn_141E532D0); }
uint64_t AnalysisOf(uint64_t ctx) { return At<uint64_t>(At<uint64_t>(ctx) + kAnalysisOfMatchAi); }

// OPEN: what the answer is for. True: nothing stands against it.
bool Answer(PesState& s, uint64_t ctx, uint32_t player) {
  if (!CallFromPesFrame<bool>(s, pes_fn_140644210, At<uint64_t>(ctx), player)) return true;
  const uint64_t man = Man(s, player);
  const float x = At<float>(man + kBodyPlace);
  const uint64_t analysis = AnalysisOf(ctx);
  if (!NearTheBall(x - At<float>(analysis + kBallX), At<float>(man + kBodyPlace + 8) - At<float>(analysis + kBallZ))) return false;

  const uint64_t team = At<uint64_t>(ctx + kCtxTeam);
  const int8_t forward = At<int8_t>(team + kTeamForward);
  if (float(forward) * x > At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchForward)) {
    const float per_frame = kSpeedPerFrame / Rate(s);
    Vec3 room{};
    const Vec3 v = At<const Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, man, AddressOf(room), per_frame));
    const float speed = std::sqrt(v.z * v.z + v.x * v.x);
    if (!Running(speed, Rate(s))) return true;
    const float heading = CallFromPesFrame<float>(s, pes_fn_140458740, man, kSpeedPerFrame / Rate(s));
    if (TurnedOff(CallFromPesFrame<float>(s, pes_fn_14043A0A0, At<float>(At<uint64_t>(ctx + kCtxTeam) + kTeamHeading), heading))) return true;
  }

  const float width = At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchWidth);
  const uint64_t list = CallFromPesFrame<uint64_t>(s, pes_fn_140A714E0, AnalysisOf(ctx), uint32_t(uint8_t(forward)));
  uint8_t inside = 0;
  for (int k = 0; k < kTeamSize; ++k) {
    const int32_t side = At<int32_t>(ctx + kCtxSide);
    const uint64_t entry = side < 2 ? list + (int64_t(side) * kTeamSize + k) * 8 : list;
    const uint32_t other = At<uint32_t>(entry);
    if (other >= uint32_t(kPlayers) || other == player) return false;
    if (InsideWidth(At<float>(Man(s, other) + kBodyPlace + 8), width) && ++inside >= kNumbers.others_needed) return true;
  }
  return false;
}

void Ask(PesState& s) {
  constexpr uint64_t kBelow = 0x68;  // one register and 0x60 bytes
  const uint64_t ctx = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const bool yes = Answer(s, ctx, player);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(1406177B0, Ask, 1)
