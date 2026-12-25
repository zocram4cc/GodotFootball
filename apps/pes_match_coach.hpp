#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "pes/match_frame.hpp"
#include "pes_match_teams.hpp"

// The coach's input for both teams while PES's match runs (docs/ports/pes-port-CoachMode.md). A command is a line of text,
//   TEAM level up | TEAM level down      the attack level, one step
//   TEAM line up | TEAM line down        the defensive line forward or back for a while, one step
//   TEAM tactic N                        advanced instruction N (1 to 4) on or off
//   TEAM plan N                          preset tactics N (1 to 3)
//   TEAM change OFF ON                   the man with shirt ON comes from the bench for OFF at the next stoppage
//   TEAM change #OFF #ON                 the same by their places in the squad, from 0: two men of a team may wear one number
// and, through PES's game plan, for the preset tactics in use:
//   TEAM slider support|line|compactness 1..10
//   TEAM style attack|build-up|area|positioning|defence|containment|pressure 0|1
//   TEAM instruction N WHICH [SHIRT]     what instruction N (1 and 2 in attack, 3 and 4 in defence) is; 0 none
//   TEAM swap SHIRT SHIRT                two men on the pitch change places
//   TEAM place SHIRT POSITION DEPTH WIDTH   position 1 to 12, depth 0 to 52 from the own goal, width 0 (left) to 104
// and for the match itself:
//   breaks wait                          from now on a break between two periods lasts until "continue"; before that the program ends it by itself
//   continue                             the next period
//   leave                                it is over: PES takes it down and stands without one
//   match HOME AWAY [NAME VALUE]...      the same, then the match of these two teams is loaded; from no match too. NAME: a setting of
//                                        pes_match_teams.hpp, "stadium 29 ball 4"; one that is not named stays as it was
// TEAM 1 is the home side, 2 the away side. Lines come in on the standard input, when that is a pipe or a socket, and count for the frame about
// to run. PES_COACH_LOG=FILE: each one is written there behind its frame's number. PES_COACH_PLAY=FILE gives such a file's commands again.

// Takes the commands for this logic frame; before it runs.
void ReadCoach(int frame);
// What PES's menus would send the match's owner for him, at the mode controller's next tick.
std::vector<uint32_t> CoachMessages();
// The last `match` or `leave` since the call before.
struct NextMatch { uint32_t home = 0, away = 0; MatchSettings settings; };  // teams 0: none
std::optional<NextMatch> AskedMatch();
// "skip", the button that ends the walk-in: pressed since the last call?
bool AskedSkip();
// "continue": since the last call? And whether a break waits for it.
bool AskedContinue();
bool BreaksWait();
// Orders are on their way: not a moment to save the match.
bool CoachWaits();
// PES hides its HUD behind the game plan's menu, which is not here: the HUD's last frame stays while the coach's edits go through it. Asked once a frame.
bool CoachPlanOpen();
// Both sides' squads and tactics, after a frame.
void ReadCoachBoard(pes::MatchCoach (&out)[2]);
