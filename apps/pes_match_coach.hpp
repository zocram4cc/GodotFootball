#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "pes/match_frame.hpp"
#include "pes/saves/match_file.hpp"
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
//   TEAM instruction N WHICH [MAN]       what instruction N (1 and 2 in attack, 3 and 4 in defence) is; 0 none
//   TEAM swap MAN MAN                    two men change places; with one from the bench it is a change
//   TEAM place MAN POSITION DEPTH WIDTH [PHASE]   position 1 to 12, depth 0 to 52 from the own goal, width 0 (left) to 104
//   TEAM formation WHICH [PHASE]         1 to 14 of PES's list; 0 the team's own. PHASE: kick-off, attack, defence; none: all three
//   TEAM fluid on|off                    a formation for each phase, or the kick-off's for all
//   TEAM mark MAN OPPONENT|none
// each also for preset tactics that are not in use: TEAM in N slider ...; and for the side:
//   TEAM copy N N | TEAM default         one preset over another; all three as the team brought them
//   TEAM captain MAN | TEAM taker 0..5 MAN | TEAM join 1..3 MAN|none
//   TEAM auto level|preset|trap|switch on|off | TEAM auto changes 0..3     what the computer does for the coach
// MAN is a shirt number or #PLACE, his place in the squad; he is the one who has it when the order comes in.
// and for the match itself:
//   breaks wait                          from now on a break between two periods lasts until "continue"; before that the program ends it by itself
//   camera KIND ZOOM HEIGHT ANGLE        PES's kind of camera, 0 to 13, and its three steps, 0 to 10; for this match and those after it
//   continue                             the next period
//   pad BUTTONS LT RT LX LY RX RY        what a controller holds from now on, in XInput's numbers; PES sees it in a goal's replay only
//   leave                                it is over: PES takes it down and stands without one
//   match HOME AWAY [NAME VALUE]...      the same, then the match of these two teams is loaded; from no match too. NAME: a setting of
//                                        pes_match_teams.hpp, "stadium 29 ball 4"; one that is not named stays as it was
// TEAM 1 is the home side, 2 the away side; what is ordered for them behind `match` is in its game plan from the start. Lines come in on the standard input, when that is a pipe or a socket, and count for the frame about
// to run. PES_COACH_LOG=FILE: each one is written there behind its frame's number. PES_COACH_PLAY=FILE gives such a file's commands again.

// Takes the commands for this logic frame; before it runs. Returns those it took.
std::vector<std::string> ReadCoach(int frame);
// --repeat: up to frame `last` a match file's commands are taken at their frames and none that come in; after it, as ever.
void RepeatOrders(std::vector<pes::saves::MatchOrder> orders, int last);
// The repeat is another match than the file's: what comes in is taken again, along with the file's.
void ReleaseRepeat();
// What PES's menus would send the match's owner for him, at the mode controller's next tick.
std::vector<uint32_t> CoachMessages();
// The last `match` or `leave` since the call before.
struct NextMatch { uint32_t home = 0, away = 0; MatchSettings settings; };  // teams 0: none
std::optional<NextMatch> AskedMatch();
// "skip", the button that ends the walk-in: pressed since the last call?
bool AskedSkip();
// "continue": since the last call? And whether a break waits for it.
bool AskedContinue();
// "replay", the pause's button: since the last call?
bool AskedReplay();
// The orders "highlights" (PES shows them from a break's menu), "highlights next" and "highlights end" (its two buttons while they play).
enum class Highlights : uint8_t { kNone, kShow, kNext, kEnd };
Highlights AskedHighlights();
bool BreaksWait();
// The computer's changes of men, 0 (off) to 3, as ordered: part of a saved state.
uint32_t ComputerChanges(int side);
void SetComputerChanges(int side, uint32_t when);
// Orders are on their way: not a moment to save the match.
bool CoachWaits();
// PES hides its HUD behind the game plan's menu, which is not here: the HUD's last frame stays while the coach's edits go through it. Asked once a frame.
bool CoachPlanOpen();
// The held orders of the game plan into the data PutTeams has laid down, before the match is loaded from them. True: there were any, and PES's
// game plan has to be made from the data again (RefillPlan).
bool OrdersIntoTheTeams();
// An order for a side of the match that is to be loaded, as OrdersIntoTheTeams takes it.
void OrderBeforeTheMatch(const std::string& line);
// Both teams' men and game plans as PutTeams has laid them down, while no match runs; no conditions: they are rolled for each match.
void ReadPlansBeforeTheMatch(pes::MatchCoach (&out)[2], bool conditions_rolled);
// Both sides' squads and tactics, after a frame.
void ReadCoachBoard(pes::MatchCoach (&out)[2]);
// registry::OrderInfo's data of a side between two frames; 0 while there is none.
uint64_t SquadRecord(int side);
