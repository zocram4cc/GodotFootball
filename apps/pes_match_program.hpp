// The program PES runs on: the user's own PES2021.exe, laid into this process as Windows lays it, every section at its address. Nothing of
// it is executed (the translated C++ is the code); PES reads it as data. Its import tables, which Windows fills with the addresses of the
// DLLs' functions, hold addresses of our own, so that what a call through them reaches is named by the import and not by one Windows session.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Takes PES2021.exe at path. False, and why in words for the player, when it cannot be opened, is no program, or is of another version.
bool OpenProgram(const std::string& path, std::string& why);

// The bytes the program takes from its base, 0x140000000.
uint64_t ProgramBytes();

// Backs [va, va + bytes) with the program's bytes there, private to this process and writable. A page is copied from the file when it is
// first touched; a system call handed an untouched page fails with EFAULT. False when the range is taken.
bool MapProgram(uint64_t va, uint64_t bytes);

// An address that stands for an import, and the import's name.
struct Import {
  uint64_t address;
  std::string name;
};

// Writes an address of our own into every slot of both import tables, whose pages must be mapped, and returns every address that stands for
// an import: ours, and what a slot held before when that is one of Windows' (a captured state's: its variables hold copies of those).
std::vector<Import> BindImports();
