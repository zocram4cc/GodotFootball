// 0x14051A930: where his side's flag by his number is set, what 0x140A4ECF0 makes of the direction from him to the side's named man goes into the record.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "../carrier_memory.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A4ECF0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kAskedMan = 0x04, kAskedTeams = 0x38, kRecordOut = 0x8D4;
constexpr uint64_t kTeamNamedNumber = 0xB7D8, kTeamFlags = 0xB7EC;  // OPEN: what the flags and the number are
constexpr uint64_t kTeamsAnalysis = 0x18, kAnalysisDirections = 0x23F7C;
constexpr uint64_t kFrame = 0x28;

// (what the caller keeps, record)
void TowardNamed(PesState& s) {
  const uint64_t asked = s.gpr[RCX], record = s.gpr[RDX];
  const int32_t first = At<int32_t>(asked + kAskedMan);
  const int side = first >= 11 && first < 22 ? 1 : 0;
  s.gpr[RSP] -= kFrame;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(pes::carrier::kMatchMain), side);
  const int32_t man = At<int32_t>(asked + kAskedMan);
  const uint32_t number = uint32_t(man) < 22 ? uint32_t(man) % 11 : 0;
  if (At<uint8_t>(team + kTeamFlags + number) != 0) {
    const uint32_t named = uint32_t(side * 11 + At<int32_t>(team + kTeamNamedNumber));
    if (named <= 21 && man < 22) {
      const uint64_t teams = At<uint64_t>(asked + kAskedTeams);
      const float direction = At<float>(At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisDirections + (int64_t(man) * 22 + int32_t(named)) * 4);
      s.wr(record + kRecordOut, CallFromPesFrame<uint32_t>(s, pes_fn_140A4ECF0, teams, man, direction), 4);
    }
  }
  s.gpr[RSP] += kFrame;
}

}  // namespace

PES_REPLACE(14051A930, TowardNamed, {s.gpr[RDX] + kRecordOut, 4})
