// PES's own start from a blank state (development builds: PES_BOOT=1).
#pragma once
#include <cstdint>
#include <string_view>

struct PesState;
void BootPes();
// For a match from a state BootPes made: our functions in place of PES's scrambled ones, as in the start, and the clock from where it stood.
[[gnu::weak]] void GoOnFromOwnStart(uint64_t clock_ms);
[[gnu::weak]] uint64_t OwnClock_ms();  // 0 in a match from a state taken out of the running game
void SetInstall(const char* folder);  // the game's own folder, where PES looks for what it names without a disk
// What answers for an import that has to do with files and folders ("kernel32.dll!ReadFile"), null for any other.
void (*WindowsFolders(std::string_view import))(PesState&);
