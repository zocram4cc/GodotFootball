// Between PES's match and rules.hpp (0x140632AE0): (a record of the team AI, the team, a third object) -> the code.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(1406324A0) X(140A63950) X(140632850) X(140632320)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x28;                               // PES's stack below its caller's
constexpr uint64_t kRecordTeams = 0x00, kRecordSide = 0x10, kTeamFlag = 0xB716;  // of the flag: OPEN

class Team {
 public:
  explicit Team(PesState& s) : s_(s), record_(s.gpr[RCX]), team_(s.gpr[RDX]), third_(s.gpr[R8]) {}

  // 0x1406324A0 names a man (a number below 22).
  bool HasAMan() { return CallFromPesFrame<uint32_t>(s_, pes_fn_1406324A0, record_, team_, third_) <= 0x15; }
  bool HasTactic(int tactic) {
    return CallFromPesFrame<bool>(s_, pes_fn_140A63950, At<uint64_t>(record_ + kRecordTeams), At<uint32_t>(record_ + kRecordSide), tactic,
                                  uint32_t{0xFF});
  }
  bool SecondQuestion() { return CallFromPesFrame<bool>(s_, pes_fn_140632850, record_, team_, third_); }
  bool IsFlagged() const { return At<uint8_t>(team_ + kTeamFlag) != 0; }
  bool ThirdQuestion() { return CallFromPesFrame<bool>(s_, pes_fn_140632320, record_, team_, third_); }

 private:
  PesState& s_;
  const uint64_t record_, team_, third_;
};

void AskedWhich(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Team team(s);
  s.gpr[RSP] = entry - kFrame;
  const int32_t answer = pes::press_choice::Choose(team);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = uint32_t(answer);
}

}  // namespace

PES_REPLACE_ANSWERS(140632AE0, AskedWhich, 4)
