// Between PES's match and weight.hpp.
#include <bit>
#include <cmath>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "weight.hpp"

void pes_fn_140A48A30(PesState& s);
void pes_fn_140A48A10(PesState& s);

namespace {

constexpr uint64_t kTeamsAnalysis = 0x18, kAnalysisOffsideLine = 0x44, kOffsideLineBytes = 20, kTeamForward = 0x254;
constexpr uint64_t kBodyPlace = 0x55C, kMatchSettings = 0x270, kOnPitch = 0x1748;
constexpr uint64_t kEntryBelow = 0xC8;  // three registers and 0xB0 bytes

// (teams, man, point) -> 0..1
void OpponentAtPoint(PesState& s) {
  using pes::At;
  using pes::carrier::Main;
  using pes::carrier::Vec3;
  using namespace pes::opponent_at_point;
  enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
  const uint64_t teams = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  const Vec3& point = At<const Vec3>(s.gpr[R8]);
  const uint64_t settings = At<uint64_t>(Main() + kMatchSettings);
  const uint32_t team = man >= 11 && man < 22 ? 1 : 0, other = team ^ 1;
  const float line = At<float>(At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisOffsideLine + kOffsideLineBytes * other);
  s.gpr[RSP] -= kEntryBelow;
  const uint64_t record = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), team);
  const int8_t forward = At<int8_t>(record + kTeamForward);
  float worst = 0.0f;
  for (int k = 0; k < 11; ++k) {
    const uint32_t opponent = other * 11 + uint32_t(k);
    if (opponent > 21 || At<uint8_t>(settings + kOnPitch + opponent) == 0) continue;
    const uint64_t body = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), opponent);
    const Vec3& his = At<Vec3>(body + kBodyPlace);
    const float dx = his.x - point.x, dz = his.z - point.z;
    const float away = std::sqrt(dz * dz + dx * dx);
    const float toward = float(forward);
    worst = Weigh(kPes, away, toward * line - toward * his.x, worst);
  }
  s.gpr[RSP] += kEntryBelow;
  s.xmm[0][0] = std::bit_cast<uint32_t>(worst);
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(1405973B0, OpponentAtPoint, {s.gpr[1], 0})
