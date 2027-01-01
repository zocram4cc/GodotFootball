// Between PES's match and empty.hpp: is the noted place ahead of him and empty (0x140611A00).
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "empty.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A4C720) X(140A4F1E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kRecordTeam = 0x08, kRecordMan = 0x18, kTeamState = 0xA508, kTeamDirection = 0x254;
constexpr uint64_t kAnalysisTarget = 0x2482C, kAnalysisTargetZ = 0x24834, kAnalysisEachMan = 0x14, kAnalysisManValue = 0x38;
constexpr uint64_t kFieldGoalAreaHalfWidth = 0x14;

class Man {
 public:
  Man(PesState& s, uint64_t record) : s_(s), record_(record) {}
  int TeamState() const { return At<int32_t>(At<uint64_t>(record_ + kRecordTeam) + kTeamState); }
  bool IsTheNotedPlaceAhead(float margin) {
    const int32_t man = At<int32_t>(record_ + kRecordMan);
    analysis_ = At<uint64_t>(At<uint64_t>(record_) + kTeamsAnalysis);
    // PES hands his number where a side belongs.
    direction_ = At<uint8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), uint32_t(man)) + kTeamDirection);
    const float his = At<float>(analysis_ + int64_t(man) * int64_t(kAnalysisEachMan) + kAnalysisManValue);
    return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, his, At<float>(analysis_ + kAnalysisTarget), uint32_t(direction_), margin);
  }
  bool IsTheNotedPlaceBeforeTheGoalArea() const {
    return !(std::abs(At<float>(analysis_ + kAnalysisTargetZ)) > At<float>(At<uint64_t>(Main() + kMainField) + kFieldGoalAreaHalfWidth));
  }
  bool NobodyCountedAtTheNotedPlace() {
    return CallFromPesFrame<int>(s_, pes_fn_140A4F1E0, analysis_ + kAnalysisTarget, uint32_t(direction_)) == 0;
  }

 private:
  PesState& s_;
  const uint64_t record_;
  uint64_t analysis_ = 0;
  uint8_t direction_ = 0;
};

// (the record) -> whether
void Test(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, s.gpr[RCX]);
  s.gpr[RSP] = entry - kFrame;
  const bool holds = pes::target_ahead_empty::Holds(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = holds;
}

}  // namespace

PES_REPLACE_ANSWERS(140611A00, Test, 1)
