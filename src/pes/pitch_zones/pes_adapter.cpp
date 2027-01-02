// Between PES's match and zones.hpp.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "zones.hpp"

namespace {

using pes::At;
using namespace pes::pitch_zones;

enum Register { RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainField = 0x2AA8;

// (zones, teams, side's record). PES also asks for the side's team record here (0x140A48A30) and does not use it.
void LayTheZones(PesState& s) {
  Zone(&zones)[kZones] = *reinterpret_cast<Zone(*)[kZones]>(s.gpr[RCX]);
  const uint64_t analysis = At<uint64_t>(s.gpr[RDX] + 0x18), side_record = s.gpr[R8];
  const uint64_t field = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainField);
  const uint64_t lines = analysis + uint64_t(int64_t(At<int32_t>(side_record + 8))) * 0x14;
  const Measures measures{At<float>(field), At<float>(field + 4), At<float>(field + 8), At<float>(field + 0x18), At<float>(field + 0x1C)};
  Lay(zones, measures, At<float>(side_record + 0x14), At<float>(lines + 0x38), At<float>(lines + 0x40));
}

}  // namespace

PES_REPLACE(140698340, LayTheZones, {s.gpr[RCX], sizeof(Zone) * kZones})
