// UNPROVEN: not built, not compared.
#include "may.hpp"

#include "../carrier_memory.hpp"
#include "../defence_memory.hpp"
#include "../pes_call.hpp"

void pes_fn_140A55CF0(PesState& s);
void pes_fn_140A48A30(PesState& s);
void pes_fn_1408C4FF0(PesState& s);
void pes_fn_1421B7D40(PesState& s);
void pes_fn_140A3F330(PesState& s);

namespace pes::coach_may_change {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

constexpr uint64_t kBenchSide = 0x08, kBenchChanges = 0x20, kBenchSettings = 0x370;
constexpr uint64_t kSettingsChanges = 0x8D;  // a byte: how often he may (INF)
constexpr uint64_t kTeamCoachRecord = 0x8E08, kMainPads = 0x180;

}  // namespace

bool May(PesState& s, uint64_t bench) {
  // A side someone holds a pad for changes only with its record's leave.
  if (pes::CallFromPesFrame<bool>(s, pes_fn_140A55CF0, At<uint64_t>(Main() + kMainPads), At<uint32_t>(bench + kBenchSide))) {
    const uint64_t team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(bench + kBenchSide));
    if (pes::CallFromPesFrame<uint32_t>(s, pes_fn_1408C4FF0, team + kTeamCoachRecord) == 0) return false;
  }
  const uint32_t most = At<uint8_t>(At<uint64_t>(bench + kBenchSettings) + kSettingsChanges);
  if (most <= pes::CallFromPesFrame<uint32_t>(s, pes_fn_1421B7D40, bench + kBenchChanges)) return false;
  return !pes::CallFromPesFrame<bool>(s, pes_fn_140A3F330, bench + kBenchChanges);
}

}  // namespace pes::coach_may_change
