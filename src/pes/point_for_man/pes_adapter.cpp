// Between PES's match and point.hpp.
#include <cmath>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "point.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(141E532D0) X(140599D90) X(140A4C720) X(140A92D40) X(14043A0A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::Main;
using pes::carrier::Vec3;
using namespace pes::point_for_man;

constexpr uint64_t kBodyPlace = 0x55C, kBodyStep = 0x574, kTeamWay = 0x250, kTeamForward = 0x254;
constexpr uint64_t kTeamsAnalysis = 0x18, kAnalysisBall = 0x2482C;
constexpr uint64_t kEntryBelow = 0x88;  // three registers and 0x70 bytes

bool Suits(PesState& s, uint64_t teams, uint64_t side, uint32_t man, const Vec3& point) {
  const Numbers& n = kPes;
  const uint64_t record = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(side));
  const float team_way = At<float>(record + kTeamWay);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  float frames = CallFromPesFrame<float>(s, pes_fn_141E532D0) * n.look_ahead_seconds;
  frames += 0.5f;
  const float ticks = float(uint32_t(uint64_t(frames)));
  const uint64_t again = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  float x = ticks * At<float>(again + kBodyStep) + At<float>(again + kBodyPlace);
  const float z = ticks * At<float>(again + kBodyStep + 8) + At<float>(again + kBodyPlace + 8);

  const float line = CallFromPesFrame<float>(s, pes_fn_140599D90, teams, At<uint32_t>(side));
  const uint64_t ours = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(side));
  const uint32_t forward = At<uint8_t>(ours + kTeamForward);
  // Not beyond the line now: he is not taken to be beyond it then.
  if (!CallFromPesFrame<bool>(s, pes_fn_140A4C720, line, At<float>(body + kBodyPlace), forward, 0.0f) &&
      CallFromPesFrame<bool>(s, pes_fn_140A4C720, line, x, forward, 0.0f))
    x = line;

  float bearing = 0.0f;
  if (point.z != z || point.x != x) {
    bearing = CallFromPesFrame<float>(s, pes_fn_140A92D40, point.x - x, point.z - z);
    if (0.0f > bearing) bearing += 6.2831855f;
    bearing *= 57.295776f;
  }
  if (n.ahead_deg > std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, bearing, team_way))) return true;
  const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
  return NotAcrossTheBall(n, point.z, At<float>(body + kBodyPlace + 8), At<float>(analysis + kAnalysisBall + 8));
}

// (teams, &side, man, point) -> whether
void AskPoint(PesState& s) {
  enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
  const uint64_t teams = s.gpr[RCX], side = s.gpr[RDX];
  const uint32_t man = uint32_t(s.gpr[R8]);
  const Vec3& point = At<const Vec3>(s.gpr[R9]);
  s.gpr[RSP] -= kEntryBelow;
  const bool suits = Suits(s, teams, side, man, point);
  s.gpr[RSP] += kEntryBelow;
  s.gpr[RAX] = suits;
}

}  // namespace

PES_REPLACE_ANSWERS(1406711D0, AskPoint, 1)
