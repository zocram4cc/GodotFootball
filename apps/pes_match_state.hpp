// The state directory a match starts from, and the states this program saves: the memory, the heap, the sounds and start.txt.
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "pes_match_process.hpp"

// Lays the state's memory, and the program from PES2021.exe (pes_match_program.hpp), down at the addresses they had in the game.
void LoadState(const std::string& dir, const char* exe);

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
  void Apply(int frame) const;
};
// Sets the words the state did not hold, and g_frame_number for a saved state; `seed` is the file's when none is given.
StartScript ReadStartScript(const std::string& dir, std::optional<uint64_t>& seed);

// PES_SAVE="FRAME DIR": writes the state after that frame into DIR, as LoadState and ReadStartScript read one (only while no file
// and no answer is on its way).
void SaveStateIfAsked();
