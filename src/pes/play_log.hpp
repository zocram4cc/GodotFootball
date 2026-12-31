// What a match was like, for the branch BetterPlay: with PES_PLAY_LOG=NAME the program writes NAME.kicks, a line for every kick and touch of the ball
// PES notes, and NAME.men, what each man and each line of a side did so far. It only reads PES's memory, so the match stays the same.
// tools/dev/play_log.py puts both into a small database.
#pragma once
#include <cstdint>

namespace pes::play_log {

// What a man on the ball has last chosen to do, and how he stood then.
struct Chosen {
  int32_t kind = -1, tick = 0;            // carrier_choice's Kind
  int32_t room = 0, near = 0, open = 0;   // Pressed::room, 0 pressed to 3 free; opponents in the first ring; the most open mate, 0 to 5
  int32_t stage = 0, plan = -1;           // of the attack; the plan he follows, by carrier_plan's numbers
};

bool IsOn();
void Chose(int player, const Chosen& chosen);
void Tick(uint64_t teams);  // from every man's think; the first of a tick counts

}  // namespace pes::play_log
