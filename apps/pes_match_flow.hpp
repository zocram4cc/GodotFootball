// The course of a match as this program follows it: its logic frame, where its owner stands, and what a player of the game would
// press or skip.
#pragma once
#include <functional>
#include <array>
#include <cstdint>

#include "pes_match_process.hpp"

// PES's three screens, each with five kinds of fade (made in 0x141F15650); all 0 before PES has made them.
using Fades = std::array<uint64_t, 3 * 5>;
Fades ScreenFades();
void RunFrame(const Call& frame);  // one logic frame of PES's
void WithFades(const std::function<void()>& frame);  // the same round a frame that is called otherwise
bool MatchRuns();                  // from the kick-off until it is taken down
void StopMovies();
bool SkipScene(bool walk_in_only = false);  // PES's skip button, for whatever film it plays; false: PES still loads the match, and the button waits
bool InBreak();                    // between two periods, or behind the match: the owner loads or shows the scene of the menu
bool WaitsAtBreak();               // at the menu of a break, until somebody goes on
bool WaitsAfterTheMatch();         // at the menu behind the whole match and its replays
void PressContinue();              // at a break, after it was shown for a while
void PlayReplay();                 // once a frame: the pause's replay of the play so far, when it is asked for
bool InPauseReplay();              // the owner loads, shows or leaves that replay
void TraceOwner();                 // prints every change of the owner's state and step, and of the match's load step
