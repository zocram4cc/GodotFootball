// What a program that serves another needs from the system: its standard input and output, its end on a fault, the user's folders.
#pragma once

#include <cstddef>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <string>

namespace os {

// Every fault, and time running out (EndAfter), goes to `told`, which must not return. `what` is a few words, `at` the address of a bad access.
void OnTrouble(void (*told)(const char* what, uint64_t at, bool time_ran_out));
// 0: never.
void EndAfter(unsigned seconds);

// Standard output carries bytes, not text. False: nobody reads any more.
bool WriteOut(const void* bytes, size_t count);
// What has come in on the standard input since the last call; nothing from a terminal.
std::string ArrivedInput();

tm LocalTime(time_t at);
// The folder "Documents" of the user, where games keep their saves.
std::filesystem::path Documents();

// Where this program begins in memory: what nm prints less the linker's own base is counted from here.
const char* ProgramStart();
// Who called the function that asks, the nearest first; how many.
int Callers(void** frames, int most);

}  // namespace os
