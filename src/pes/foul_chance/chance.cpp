// UNPROVEN: not built, not compared.
#include "chance.hpp"

#include <cmath>

#include "../carrier_memory.hpp"
#include "../defence_memory.hpp"
#include "../pes_call.hpp"

void pes_fn_140A48A30(PesState& s);
void pes_fn_1405B6870(PesState& s);

namespace pes::foul_chance {

using namespace pes::carrier;
using namespace pes::defence;

bool StopsAChance(PesState& s, uint64_t teams, int32_t victim, int32_t offender) {
  constexpr uint64_t kTeamForwardByte = 0x254;
  const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  const uint64_t team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), int(victim >= 11 && victim < 22));
  const float forward = float(At<int8_t>(team + kTeamForwardByte));
  float point[4] = {};  // where the contact leaves the victim (INF: 0x1405B6870)
  pes::CallFromPesFrame(s, pes_fn_1405B6870, AddressOf(point), teams, victim, offender);
  // Beyond the back line of the offender's side, and no wider than the box.
  const float line = At<float>(analysis + kAnalysisOffsideLines + (offender >= 11 && offender < 22 ? kOffsideLineBytes : 0));
  return forward * point[0] > forward * line && At<float>(field + kFieldBoxHalfWidth) > std::fabs(point[2]);
}

}  // namespace pes::foul_chance
