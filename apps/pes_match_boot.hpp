// PES's own start from a blank state (PES_BOOT=1, tools/pes21_import/make_state.py).
#pragma once
#include <cstdint>
#include <string>
#include <string_view>

struct PesState;
void BootPes(const std::string& dir);  // `dir`: the blank state, with the list of what PES takes from Windows (tools/pes21_import/make_state.py)
// For a match from a state BootPes made: our functions in place of PES's scrambled ones, as in the start, and the clock from where it stood.
void GoOnFromOwnStart(const std::string& dir, uint64_t clock_ms);
uint64_t OwnClock_ms();  // 0 in a match from a state taken out of the running game
// What stands in for a function of PES's that the start, and a match from it, do without; null for any other address.
void (*PesStandIn(uint64_t va))(PesState&);
bool IsPlainCode(uint64_t va);  // PES's own code among the packer's (PES_PLAIN)
void SetInstall(const char* folder);  // the game's own folder, where PES looks for what it names without a disk
// What answers for an import that has to do with files and folders ("kernel32.dll!ReadFile"), null for any other.
void (*WindowsFolders(std::string_view import))(PesState&);

// pes_match_boot_nets.cpp: makes the goal nets' cloth, before the start is saved. NetCorner: what PES asks of their model meanwhile.
void MakeNets();
void (*NetCorner(uint64_t va))(PesState&);
