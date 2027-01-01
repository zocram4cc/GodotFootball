// PES 0x1409F8870 (asked by 0x1409F8A50; INF: which grade a man's next command gets). The caller passes the grade it would give; the
// command in hand can replace it.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::command_grade {

// The grade the command itself asks for, or `given`.
template <class Man>
uint8_t FromTheCommand(Man& he, uint8_t given, bool first_flag) {
  const uint8_t byte = he.CommandByte();
  if (byte >= kNumbers.commands_below) return given;
  const int command = byte & kNumbers.command_mask;
  if (command == kNumbers.command_by_the_caller) return he.IsCallerSet() ? uint8_t(kNumbers.without_command) : given;
  if (command != kNumbers.command_asks_again) return given;
  const int sort = he.Sort();
  bool takes = sort == kNumbers.sort_2 || sort == kNumbers.sort_11 || sort == kNumbers.sort_13;
  if (sort == kNumbers.sort_3) takes = !first_flag;
  if (sort == kNumbers.sort_4) {
    he.AskTheBall();
    takes = !first_flag;
  }
  return takes ? he.CommandsGrade() : given;
}

template <class Man>
uint8_t Grade(Man& he, uint8_t given, bool first_flag, bool event_must_be_his) {
  he.LookHimUp();
  if (!he.HasACommand()) {
    if (he.IsCallerSet()) return uint8_t(kNumbers.without_command);
    return he.HasHisOwnEvent() ? uint8_t(kNumbers.own_event) : given;
  }
  if (event_must_be_his && !he.IsTheEventHis()) return given;
  if (!he.DidHisSidePlayLast()) return given;
  if (!he.HasNoAction() && !first_flag) return given;
  return FromTheCommand(he, given, first_flag);
}

}  // namespace pes::command_grade
