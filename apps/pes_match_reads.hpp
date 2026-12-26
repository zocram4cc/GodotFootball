// pes_match_reads: which words of the state directory a match reads, and which function reads them first (tools/dev/state_reads.py adds them up).
#pragma once

// PES_READS="FILE FRAMES": guards every page of the state from now on, and again after every FRAMES frames.
void GuardState();
// Before each frame: writes out what was noted, and guards the pages again that were left open, when it is time.
void GuardStateAgain();
