// A pass that was answered becomes a command: the ordinary one by the kind of pass, or the dead ball's own when he takes it.
#pragma once
#include <cstdint>

namespace pes::answer_command {

enum How { kToFeet = 0, kHigh = 1, kTwo = 2, kThrough = 3 };  // INF the names of 1 and 2
enum Restart { kRestart1 = 1, kRestart2 = 2, kRestart3 = 3, kRestart5 = 5 };

inline constexpr float kShortThrow_m = 15;  // INF: the choice between commands 99 and 100

template <typename Command, typename Taker>
void WritePass(Command& command, Taker& me) {
  command.Nobody1C(), command.Clear20();
  if (!(me.AsksForTheRestartsKick() && me.IsTheBallBeingTaken())) {
    if (me.IsInAMoveThatTakesNoOrder()) return;
  }
  const uint32_t receiver = me.Receiver();
  const auto nobody = [&] { return receiver > 21; };
  if (me.IsTheBallBeingTaken() && me.TakesTheRestart()) {
    switch (me.RestartKind()) {
      case kRestart5:
        if (!nobody()) break;
        command.Kind(18), command.Nobody1C(), command.Clear20();
        return;
      case kRestart3:
        command.Kind(98);
        if (me.Kind() == kToFeet) command.Kind(22);
        else if (me.Kind() == kThrough) command.Kind(24);
        else command.Kind(98);
        command.Nobody1C(), command.Clear20(), command.Receiver1C();
        if (me.Flag(9)) command.Or21(1);
        return;
      case kRestart2: {
        const int32_t how = me.Kind();
        if (how == kToFeet) command.Kind(99);
        else if (how == kHigh) command.Kind(100);
        else if (how == kThrough || nobody()) command.Kind(101);
        else command.Kind(99 + (kShortThrow_m > me.DistanceToReceiver() ? 0 : 1));
        command.Nobody1C(), command.Clear20(), command.Receiver1C();
        if (me.Kind() == kThrough) command.Or21(4);
        return;
      }
      case kRestart1:
        if (!nobody()) break;
        command.Kind(103), command.Nobody1C(), command.Clear20();
        return;
      default: break;
    }
  }
  command.Set20(me.Byte(8));
  if (me.Flag(9)) command.Or21(1);
  if (me.Flag(10)) command.Or21(2);
  if (me.Flag(11)) command.Or21(8);
  if (me.Flag(12)) command.Or21(16);
  switch (me.Kind()) {
    case kToFeet: command.Kind(22); break;
    case kHigh: command.Kind(18); break;
    case kTwo: command.Kind(19); break;
    case kThrough: command.Kind(24); break;
    default: return;
  }
  command.Receiver1C();
}

}  // namespace pes::answer_command
