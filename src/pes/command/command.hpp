// Making the command of an action (PES's rules): every action has its own maker, prepared when the action is new to him, asked every think.
// No address of PES's here; `Man` is the man as pes_adapter.cpp shows him.
#pragma once

namespace pes::command {

inline constexpr int kCatches = 0x43;

template <class Man>
void MakeTheCommand(Man& he) {
  const bool is_new = he.IsNewAction();
  if (!he.HasAMaker()) return;  // an action without one leaves the command as it was
  if (is_new) he.PrepareTheMaker();
  he.AskTheMaker();
  he.NoteWhenAndHow();
  if (he.Action() == kCatches) he.KeepTheCatchPlace();
}

}  // namespace pes::command
