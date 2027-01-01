// Between PES's match and named.hpp.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "../carrier_memory.hpp"
#include "named.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A63880) X(140A533A0) X(140510C10) X(140A3E190) X(140A72E70) X(140A41CC0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsBallEvents = 0xE0, kAnalysisBall = 0x2482C, kMatchKind = 0x116C;
constexpr uint64_t kTeamForward = 0x254, kTeamPlan = 0xC48, kTeamNamed = 0x4B14, kTeamMask = 0x890C, kTeamSecond = 0xB8B0;
constexpr uint64_t kFrame = 0x38, kForwardSlot = 0x48;

class PesMatch final : public pes::named_men::Match {
 public:
  // PES asks for the man's team first and keeps it.
  PesMatch(PesState& s, uint64_t teams, uint32_t man)
      : s_(s), teams_(teams), man_(man), side_(man >= 11 && man < 22 ? 1 : 0), team_(Team()) {}

  bool StoppedPlayKind() override { return At<int32_t>(At<uint64_t>(Main() + pes::carrier::kMainMatch) + kMatchKind) == 1; }
  bool Holds63880() override { return Ask<bool>(pes_fn_140A63880, teams_); }
  bool Holds533A0() override { return Ask<bool>(pes_fn_140A533A0, teams_, 0); }
  bool Holds510C10() override { return Ask<bool>(pes_fn_140510C10, teams_); }
  bool EventAllows() override {
    const uint64_t e = Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(teams_ + kTeamsBallEvents), 0);
    return At<int32_t>(e + 0x1C) == 4 && At<int32_t>(e) == 3;
  }
  bool BallInPlace() override {
    const uint64_t analysis = At<uint64_t>(teams_ + kTeamsAnalysis);
    const uint8_t forward = At<uint8_t>(Team() + kTeamForward);
    const uint64_t slot = s_.gpr[RSP] + kForwardSlot;
    s_.wr(slot, forward, 1);
    return (Ask<int32_t>(pes_fn_140A72E70, At<uint64_t>(Main() + pes::carrier::kMainField), At<float>(analysis + kAnalysisBall),
                         At<float>(analysis + kAnalysisBall + 8), slot) >> 10 & 1) != 0;
  }
  int32_t Named(int which) override { return At<int32_t>(team_ + kTeamNamed + which * 4); }
  bool SecondCounts() override { return At<int32_t>(Team() + kTeamSecond) != 0; }
  bool Chosen41CC0() override { return Ask<bool>(pes_fn_140A41CC0, team_ + kTeamPlan, teams_, man_); }
  uint32_t Mask() override { return At<uint32_t>(team_ + kTeamMask); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Main() { return At<uint64_t>(pes::carrier::kMatchMain); }
  uint64_t Team() { return Ask<uint64_t>(pes_fn_140A48A30, Main(), side_); }

  PesState& s_;
  uint64_t teams_;
  uint32_t man_;
  int side_;
  uint64_t team_;
};

// (what the caller keeps: teams at +0; man) -> al
void IsNamed(PesState& s) {
  const uint64_t asked = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kFrame;
  PesMatch match(s, At<uint64_t>(asked), man);
  const bool named = pes::named_men::IsNamed(match, man);
  s.gpr[RSP] += kFrame;
  s.gpr[RAX] = named;
}

}  // namespace

PES_REPLACE_ANSWERS(14052A190, IsNamed, 1)
