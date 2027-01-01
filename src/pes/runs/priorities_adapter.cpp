// PES's 0x140601110 (the priorities of the men for each kind of run, by their skills and styles) and 0x140A63680 (may chance runs be one more).
#include <bit>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../translated/pes_dispatch.hpp"
#include "memory.hpp"
#include "priorities.hpp"
#include "runs.hpp"

#define PES_FUNCTIONS(X) X(140A489D0) X(140A48A30) X(140A3AF90) X(141B59E20)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using namespace pes::runs;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMatchMain = 0x1436F3DC8;
constexpr uint64_t kBySkill = 0x1436F2110, kByStyle = 0x1436F2260;  // PES's own tables, filled as it starts: numbers, and functions
constexpr uint64_t kSkillBits = 0x48, kStyleBits = 0x50;
constexpr uint64_t kRows = 0x1FC, kRowBytes = 0x2C;  // of the manager's table: a row a run, a number a man
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kLineAsks = 0x25CF0, kTeamC48 = 0xC48, kLineCount = 0x7B84, kLineKind = 0x7BE0, kLinePlace = 0x7BE4,
                   kPlaces = 0x3A9C, kPlaceBytes = 12;
constexpr int kAsks = 4, kAskedBy = 2, kAskedNobody = 0xFF, kKindOfLine = 2, kMen = 11;

void Priorities(PesState& s) {
  const uint64_t table = s.gpr[RCX];
  const int side = int32_t(s.gpr[R8]);
  s.gpr[RSP] -= 0x58;
  const uint64_t main = At<uint64_t>(kMatchMain);
  const uint64_t of_side = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, main, side);
  const auto skills_of = [&](uint32_t player) {
    const uint64_t man = CallFromPesFrame<uint64_t>(s, pes_fn_140A3AF90, of_side, player);
    return CallFromPesFrame<uint64_t>(s, pes_fn_141B59E20, man);
  };
  for (int n = 0; n < kMen; ++n) {
    const uint32_t player = uint32_t(side * kMen + n);
    const auto held = [&](int row) -> float& { return At<float>(table + kRows + kRowBytes * row + 4 * n); };
    for (int skill = 0; skill < kSkills; ++skill) {
      const uint64_t says = At<uint64_t>(kBySkill + 8 * skill);
      if (says == 0 || !(At<uint64_t>(skills_of(player) + kSkillBits) >> skill & 1)) continue;
      for (int row = 0; row < kSkillGroups * kGroupRows; ++row) {
        if (held(row) == 0.0f) continue;
        const float said = At<float>(At<uint64_t>(kBySkill + 8 * skill) + 4 * row);
        if (TakesOver(said, held(row))) held(row) = said;
      }
    }
    for (int style = 0; style < kStyles; ++style) {
      const uint64_t function = kByStyle + 8 * style;
      if (At<uint64_t>(function) == 0 || !(At<uint32_t>(skills_of(player) + kStyleBits) & std::rotl(1u, style))) continue;
      for (int row = 0; row < kRuns; ++row) {
        if (held(row) == 0.0f) continue;
        const float said = CallFromPesFrame<float>(s, pes_dispatch_lookup(At<uint64_t>(function)).fn, row);
        if (TakesOver(said, held(row))) held(row) = said;
      }
    }
    for (int row = 0; row < kRuns; ++row)
      if (0.0f > held(row)) held(row) = kOrdinary;
  }
  s.gpr[RSP] += 0x58;
}

// (the match's AI, a man)
void ChanceRaised(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const int group = int32_t(man) >= kMen && int32_t(man) < 2 * kMen ? 1 : 0;
  const uint64_t asks = At<uint64_t>(match_ai + kAnalysisOfMatchAi) + kLineAsks;
  bool asked = false;
  for (int k = 0; k < kAsks && !asked; ++k) {
    const uint64_t ask = asks + 4 * (k + group * kAsks);
    asked = At<int32_t>(ask + 8) == kAskedBy && At<int32_t>(ask + 0x48) == kAskedNobody;
  }
  s.gpr[RAX] = 0;
  if (!asked) return;
  const int slot = man <= 21 ? int(man % kMen) : 0;
  s.gpr[RSP] -= 0x48;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), group) + kTeamC48;
  s.gpr[RSP] += 0x48;
  if (At<int32_t>(team + kLineKind + 8 * slot) != kKindOfLine) return;
  const uint8_t count = At<uint8_t>(team + kLineCount), place = At<uint8_t>(team + kLinePlace + 8 * slot);
  const Middle middle = MiddleOf(count, place);
  if (middle != Middle::kOneOfTwo) {
    s.gpr[RAX] = middle == Middle::kYes;
    return;
  }
  const uint8_t half = count >> 1;
  for (int other = 0; other < kMen; ++other) {
    if (At<int32_t>(team + kLineKind + 8 * other) != kKindOfLine) continue;
    const uint8_t theirs = At<uint8_t>(team + kLinePlace + 8 * other);
    if (theirs == place || !(theirs == half || uint32_t(theirs) == uint32_t(half) - 1)) continue;
    const float his_x = At<float>(team + kPlaces + kPlaceBytes * slot), other_x = At<float>(team + kPlaces + kPlaceBytes * other);
    s.gpr[RAX] = IsTheMiddleOfPair(his_x, other_x, count, place);
    return;
  }
}

}  // namespace

PES_REPLACE(140601110, Priorities, {s.gpr[RCX] + 0x1FC, 0x7E * 0x2C})
PES_REPLACE_ANSWERS(140A63680, ChanceRaised, 1)
