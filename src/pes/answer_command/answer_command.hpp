// What the man on the ball has answered becomes the command his body follows. Rules only; pes_adapter.cpp writes into PES's command.
#pragma once
#include <cstdint>

namespace pes::answer_command {

enum Act : uint32_t {  // INF, but for passing
  kAct1 = 1, kPass = 2, kAct3 = 3, kAct4 = 4, kAct5 = 5, kAct6 = 6, kPassToo = 7, kAct8 = 8, kAct9 = 9, kAct10 = 10, kAct11 = 11
};

template <typename Command>
void Write(Command& command, uint32_t act) {
  switch (act) {
    case kAct1: return command.FillFor1();
    case kPass:
    case kPassToo: return command.FillForAPass();
    case kAct3: return command.FillFor3();
    case kAct4: return command.FillFor4();
    case kAct5:  // with the answer's value at +0x18
      command.Float18(-1.0f), command.Kind(21), command.Value18();
      return;
    case kAct6: return command.Kind(87);
    case kAct8:
      command.Kind(102), command.Nobody1C(), command.Clear20(), command.Value1C();
      return;
    case kAct9: command.Kind(90), command.Nobody4C(); return;
    case kAct10: return command.Flag55();
    case kAct11: command.Kind(84), command.Flag56(); return;
    default: return command.Kind(0);
  }
}

}  // namespace pes::answer_command
