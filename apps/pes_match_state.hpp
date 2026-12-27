// The state directory a match starts from, and the states this program saves: the memory, the heap, the sounds and start.txt.
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "pes_match_process.hpp"

// Lays the state's memory, and the image, down at the addresses they had in the game.
void LoadState(const std::string& dir, const char* image);

// The state's ranges of memory in this process, each by its address and its bytes.
std::vector<std::pair<uint64_t, uint64_t>> StateRanges();

// What start.txt says beyond the words it sets at once.
struct StartScript {
  struct Word { int frame; uint64_t va; uint32_t value; };  // set before that frame
  struct Post { int frame; uint32_t message; };             // a message of PES's menus, sent in that frame
  struct Repeated { int first, last; Call call; };          // a function called before each of these frames
  std::vector<Word> words;
  std::vector<Post> posts;
  std::vector<Repeated> calls;
  uint64_t own_clock_ms = 0;  // of a state PES's own start made (BootPes): its clock then. 0: the state was taken out of the running game
  void Apply(int frame) const;
};
// Sets the words the state did not hold, and g_frame_number for a saved state; `seed` is the file's when none is given.
StartScript ReadStartScript(const std::string& dir, std::optional<uint64_t>& seed);

// Whether nothing is on its way that this program keeps outside PES's memory: no file, no answer, no order of a coach.
bool CanSaveState();
// Writes the state into the directory `to`, as LoadState and ReadStartScript read one. Without its seed every match from it is another.
void SaveState(const std::string& to, bool with_seed);

// PES_SAVE="FRAME DIR": writes the state into DIR after that frame, or the first behind it that can be saved.
void SaveStateIfAsked();
