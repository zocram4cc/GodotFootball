// Between PES's match and rule.hpp. 0x14050DD10: (record, request) -> whether. The request: the man at +0, kind at +0x14.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rule.hpp"

#define PES_FUNCTIONS(X) X(140A3E190) X(14050D7F0) X(140A627E0) X(140A48A30) X(140A489F0) X(140A48910)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::Main;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kBelow = 0x28;  // one register and 0x20 bytes
constexpr uint64_t kKind = 0x14, kSecondKind = 0x3C, kEventsOfMatchAi = 0xE0, kMainMatch = 0x270, kClock = 0x1198, kEventKind = 0x0,
                   kEventFrame = 0x10, kTeamNamed = 0x78, kRecordSort = 0x20, kSetupSort = 0x1;

class Match final : public pes::just_happened::Match {
 public:
  Match(PesState& s, uint64_t record, int side) : s_(s), record_(record), side_(side) {}
  uint32_t EventAge() override {
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    event_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(At<uint64_t>(record_) + kEventsOfMatchAi), 0);
    return At<uint32_t>(match + kClock) - At<uint32_t>(event_ + kEventFrame);
  }
  bool Also() override { return CallFromPesFrame<bool>(s_, pes_fn_14050D7F0, record_, Other()); }
  int32_t EventKind() override { return At<int32_t>(event_ + kEventKind); }
  uint32_t ManToHeed() override {
    const uint32_t carrier = CallFromPesFrame<uint32_t>(s_, pes_fn_140A627E0, At<uint64_t>(record_), 0);
    if (carrier <= 21) return carrier;
    return At<uint32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), Other()) + kTeamNamed);
  }
  bool OfTheSort(uint32_t man) override {
    const uint64_t record = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), man);
    const uint64_t setup = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), man);
    return At<int32_t>(record + kRecordSort) == pes::just_happened::kSortInRecord ||
           At<uint8_t>(setup + kSetupSort) == pes::just_happened::kSortInSetup;
  }

 private:
  int Other() const { return uint32_t(side_) < 2 ? side_ ^ 1 : 0; }
  PesState& s_;
  const uint64_t record_;
  const int side_;
  uint64_t event_ = 0;
};

void Holds(PesState& s) {
  const uint64_t record = s.gpr[RCX], request = s.gpr[RDX];
  const int32_t kind = At<int32_t>(request + kKind);
  bool holds = false;
  if (kind == 2 || (kind == 1 && At<int32_t>(request + kSecondKind) == 2)) {
    const int32_t man = At<int32_t>(request);
    s.gpr[RSP] -= kBelow;
    Match match(s, record, man >= 11 && man < 22 ? 1 : 0);
    holds = pes::just_happened::Holds(match);
    s.gpr[RSP] += kBelow;
  }
  s.gpr[RAX] = holds;
}

}  // namespace

PES_REPLACE_ANSWERS(14050DD10, Holds, 1)
