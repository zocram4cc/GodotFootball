#pragma once

// The coach's input for both teams while PES's match runs (docs/ports/pes-port-CoachMode.md). A command is a line of text,
//   TEAM level up | TEAM level down      the attack level, one step
//   TEAM tactic N                        advanced instruction N (1 to 4) on or off
//   TEAM plan N                          preset tactics N (1 to 3)
// TEAM 1 is the home side, 2 the away side. Lines come in on the standard input, when that is a pipe or a socket, and count for the frame about
// to run. PES_COACH_LOG=FILE: each one is written there behind its frame's number. PES_COACH_PLAY=FILE gives such a file's commands again.

// Takes the commands for this logic frame; before it runs.
void ReadCoach(int frame);
