// PES's 0x140601D80: the choice's question whether a man with a combination under way is given a run all the same.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../vectors.hpp"
#include "even_so.hpp"

#define PES_FUNCTIONS(X) X(140A489D0) X(140A64030) X(140A48A10) X(140A4C720) X(140A627E0) X(140A4E720) X(140A4C9A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;
using pes::run_choice::EvenSo;
using pes::runs::Context;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainPitch = 0x2AA8, kPitchHalfWidth = 0x14, kPitchBoxDepth = 0x18, kPitchBoxHalfWidth = 0x1C;
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kBall = 0x2482C, kForward = 0x250, kDirection = 0x254, kWide = 0xB6E0, kBodyPlace = 0x55C;

bool Asks(PesState& s, const Context& c, uint32_t man) {
  const uint64_t main = At<uint64_t>(kMatchMain);
  const uint64_t of_side = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, main, c.side);
  if (CallFromPesFrame<bool>(s, pes_fn_140A64030, man, 0, of_side, c.team)) return true;  // playing style 0
  const auto pitch = [&](uint64_t field) { return At<float>(At<uint64_t>(main + kMainPitch) + field); };
  const float deep = pitch(kPitchBoxDepth);
  const uint8_t direction = At<uint8_t>(c.team + kDirection);
  const uint64_t ball_at = At<uint64_t>(c.match_ai + kAnalysisOfMatchAi) + kBall;
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main, man);
  const auto ball = [&] { return At<Vec3>(ball_at); };
  const auto place = [&] { return At<Vec3>(body + kBodyPlace); };
  const float onward = float(int8_t(direction));

  if (At<uint8_t>(c.team + kWide) != 0) {
    if (!CallFromPesFrame<bool>(s, pes_fn_140A4C720, ball().x, place().x, direction, EvenSo::kBehindHim)) return true;
    if (deep - EvenSo::kDeepAll > onward * ball().x) return true;
  }
  if (deep - EvenSo::kDeepServe > onward * ball().x) {
    const uint32_t holder = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, c.match_ai, 0);
    if (holder <= 21 && CallFromPesFrame<bool>(s, pes_fn_140A4E720, c.match_ai, holder, At<float>(c.team + kForward), EvenSo::kServeLength,
                                               EvenSo::kServeWidth, 0, 1, 0.0f))
      return true;
  }
  const float x = ball().x;
  if (deep - EvenSo::kDeepBall > onward * x) return false;
  if (onward * x > deep - EvenSo::kDeepSide && std::fabs(ball().z) > pitch(kPitchBoxHalfWidth)) return true;
  const float dx = place().x - x, z = place().z, dz = z - ball().z;
  const float away = dz * dz + dx * dx;
  if (EvenSo::kNearSquared > away) return true;
  if (EvenSo::kWithinBoxSquared > away && pitch(kPitchHalfWidth) > std::fabs(z)) return true;
  if (!(EvenSo::kFarSquared > away)) return false;
  if (!CallFromPesFrame<bool>(s, pes_fn_140A4C9A0, c.match_ai, man, EvenSo::kMargin)) return false;
  if (!(onward * place().x > deep - EvenSo::kDeepHim)) return false;
  return pitch(kPitchHalfWidth) > std::fabs(place().z);
}

// (the run's context, a man)
void MayHaveItEvenSo(PesState& s) {
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0x68;
  const bool yes = Asks(s, c, man);
  s.gpr[RSP] += 0x68;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(140601D80, MayHaveItEvenSo, 1)
