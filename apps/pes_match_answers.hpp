// What PES's menus and, in a state saved without its sounds, its sound listener would tell the match; this program answers for them.
#pragma once
#include <cstdint>

#include "pes_state.hpp"

constexpr uint32_t kCloseBreakMenu = 0x1050020;  // the menu of a break is closed: PES goes on with the next period
constexpr uint32_t kKickersChosen = 0x105002F;   // the order of the kickers of a shoot-out stands
constexpr uint32_t kLeaveMatch = 0x1050005;  // what the menus send when a match is over for them: its owner takes it down

void SendToMatch(uint32_t message);  // sent at the mode controller's next tick, as a message of the menus'
bool AnswersWait();                  // some are not sent yet
void LetMenusRun();  // from now on PES's own mode controller (sys::TaskManager) runs, and with it the menus: in PES's own start
void SetSoundListenerRuns(bool runs);
bool SoundListenerRuns();
void StepSounds();                   // PES's sound, after each frame, while its listener runs
// The function that stands in for the listener of PES's at `va`; nullptr when none does.
void (*AnswerListener(uint64_t va))(PesState&);
