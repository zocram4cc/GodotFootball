// PES's own start from a blank state (development builds: PES_BOOT=1).
#pragma once
#include <string_view>

struct PesState;
void BootPes();
void SetInstall(const char* folder);  // the game's own folder, where PES looks for what it names without a disk
// What answers for an import that has to do with files and folders ("kernel32.dll!ReadFile"), null for any other.
void (*WindowsFolders(std::string_view import))(PesState&);
