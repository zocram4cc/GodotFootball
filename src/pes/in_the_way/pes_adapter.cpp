// Between PES's match and count.hpp.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "../carrier_memory.hpp"
#include "count.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(1405A4830) X(140A4C9A0) X(140A401C0) X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMatchOnPitch = 0x1748, kTeamRecord = 0xA2CC, kTeamRecordBytes = 52;
constexpr uint64_t kFrame = 0x78;

class PesMatch final : public pes::in_the_way::Match {
 public:
  PesMatch(PesState& s, uint64_t teams, int32_t side, uint8_t flag)
      : s_(s), teams_(teams), flag_(flag), match_(At<uint64_t>(Main() + pes::carrier::kMainMatch)),
        team_(Ask<uint64_t>(pes_fn_140A48A30, Main(), side)) {}

  bool OnPitch(uint32_t man) override { return (uint32_t(man) <= 21 && At<uint8_t>(match_ + kMatchOnPitch + man) != 0); }
  bool InTheWay(uint32_t man) override { return Ask<bool>(pes_fn_1405A4830, teams_, man, 0, flag_); }
  bool MovedAside(uint32_t man, float margin) override { return Ask<bool>(pes_fn_140A4C9A0, teams_, man, margin); }
  void TicksOf(uint32_t number, uint32_t& from, uint32_t& to) override {
    const uint64_t record = Ask<uint64_t>(pes_fn_140A401C0, team_ + kTeamRecord + number * kTeamRecordBytes, 0);
    to = At<uint32_t>(record + 8);
    from = At<uint32_t>(record + 4);
  }
  uint32_t SecondOfTicks() override { return Ask<uint32_t>(pes_fn_141E532E0); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Main() { return At<uint64_t>(pes::carrier::kMatchMain); }

  PesState& s_;
  uint64_t teams_;
  uint8_t flag_;
  uint64_t match_, team_;
};

// (teams, side, the flag of 0x1405A4830, strict) -> how many
void CountInTheWay(PesState& s) {
  const uint64_t teams = s.gpr[RCX];
  const int32_t side = int32_t(s.gpr[RDX]);
  const uint8_t flag = uint8_t(s.gpr[R8]);
  const bool strict = uint8_t(s.gpr[R9]) != 0;
  s.gpr[RSP] -= kFrame;
  PesMatch match(s, teams, side, flag);
  const uint8_t count = pes::in_the_way::CountInTheWay(match, pes::in_the_way::kStock, side, strict);
  s.gpr[RSP] += kFrame;
  s.gpr[RAX] = count;
}

}  // namespace

PES_REPLACE_ANSWERS(1405975C0, CountInTheWay, 1)
