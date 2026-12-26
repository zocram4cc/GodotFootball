// PES's own start, run from a blank state (tools/dev/blank_state.py): what Windows' runtime and WinMain (0x140227990) do before the first frame.
// Development builds only. Each piece runs in a copy of the process first; one that fails there is told and left out.
#include "pes_match_boot.hpp"

#include <sys/wait.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <string>
#include <string_view>

#include "pes_match_process.hpp"
#include "pes_match_system.hpp"

namespace {

constexpr uint64_t kInitializers = 0x142530878, kInitializersEnd = 0x14253DE50;  // _initterm's table (0x14159F150)

// The table PES's init (0x1403FF7A0) goes through, and what it calls around each step.
constexpr uint64_t kSteps = 0x1434452D0, kStepBytes = 0x20, kStepCount = 15, kStepInit = 0x08, kStepName = 0x00;
constexpr uint64_t kBeforeSteps = 0x1404064D0, kMakeTimer = 0x141AE0790, kStartTimer = 0x141AE0E30, kTimer = 0x1437CE958, kTimerBytes = 0x80;

// Windows' calls of the start. One not named here answers 0, "there is none", and is told once.
void Zero(PesState& s) { s.gpr[RAX] = 0; }
void ThisProcess(PesState& s) { s.gpr[RAX] = ~uint64_t{0}; }
void Time64(PesState& s) {
  s.gpr[RAX] = uint64_t(std::time(nullptr));
  if (s.gpr[RCX]) Store(s.gpr[RCX], s.gpr[RAX]);
}
uint64_t PutWide(uint64_t to, uint64_t room, std::u16string_view text) {
  if (text.size() >= room) return 0;
  std::memcpy(reinterpret_cast<void*>(to), text.data(), text.size() * sizeof(char16_t));
  Store(to + text.size() * sizeof(char16_t), char16_t{0});
  return text.size();
}
void ModuleFileName(PesState& s) { s.gpr[RAX] = PutWide(s.gpr[RDX], uint32_t(s.gpr[R8]), u"C:\\PES\\PES2021.exe"); }
void TempPath(PesState& s) { s.gpr[RAX] = PutWide(s.gpr[RDX], uint32_t(s.gpr[RCX]), u"C:\\Temp\\"); }

constexpr struct { std::string_view name; void (*model)(PesState&); } kModels[] = {
    {"kernel32.dll!GetCurrentProcess", ThisProcess}, {"api-ms-win-crt-time-l1-1-0.dll!_time64", Time64},
    {"kernel32.dll!GetModuleFileNameW", ModuleFileName}, {"kernel32.dll!GetTempPathW", TempPath},
    {"api-ms-win-crt-environment-l1-1-0.dll!getenv", Zero}, {"winmm.dll!timeBeginPeriod", Zero},
};
struct Import { std::string name; void (*model)(PesState&); };
std::map<uint64_t, Import> g_imports;  // by the address the program calls

// PES_IMPORTS: a line for each of the program's imports, "SLOT ADDRESS NAME".
void ReadImports() {
  const char* path = std::getenv("PES_IMPORTS");
  FILE* list = path ? std::fopen(path, "r") : nullptr;
  if (!list) Die("PES_IMPORTS names no list");
  unsigned long long slot, address;
  char name[512];
  while (std::fscanf(list, "%llx %llx %511s", &slot, &address, name) == 3) {
    Import import{name, nullptr};
    for (const auto& m : kModels)
      if (m.name == import.name) import.model = m.model;
    g_imports[address] = import;
  }
  std::fclose(list);
}

bool Survives(uint64_t va) {
  std::fflush(nullptr);
  const pid_t copy = fork();
  if (copy == 0) {
    CallPes(va, {});
    std::_Exit(0);
  }
  int status = 0;
  waitpid(copy, &status, 0);
  return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

bool RunPiece(const char* kind, uint64_t number, const char* name, uint64_t va) {
  const bool fine = Survives(va);
  std::fprintf(stderr, "boot: %s %llu %s %#llx %s\n", kind, static_cast<unsigned long long>(number), name, static_cast<unsigned long long>(va), fine ? "ran" : "FAILED");
  if (fine) CallPes(va, {});
  return fine;
}

}  // namespace

void (*PesStandIn(uint64_t va))(PesState&) {
  const auto import = g_imports.find(va);
  if (import == g_imports.end() || RuntimeModel(va)) return nullptr;
  if (import->second.model) return import->second.model;
  std::fprintf(stderr, "boot: %s answers 0\n", import->second.name.c_str());
  return import->second.model = Zero;
}

void BootPes() {
  ReadImports();
  int ran = 0, failed = 0;
  for (uint64_t at = kInitializers; at < kInitializersEnd; at += 8)
    if (const uint64_t va = At<uint64_t>(at)) {
      if (Survives(va)) CallPes(va, {}), ++ran;
      else std::fprintf(stderr, "boot: initializer %#llx FAILED\n", static_cast<unsigned long long>(va)), ++failed;
    }
  std::fprintf(stderr, "boot: %d initializers ran, %d failed\n", ran, failed);
  RunPiece("before the steps", 0, "", kBeforeSteps);
  for (uint64_t i = 0; i < kStepCount; ++i) {
    const uint64_t step = kSteps + i * kStepBytes;
    if (const uint64_t va = At<uint64_t>(step + kStepInit)) RunPiece("step", i, reinterpret_cast<const char*>(At<uint64_t>(step + kStepName)), va);
  }
}
