// PES's own start, run from a blank state (tools/dev/blank_state.py): what Windows' runtime and WinMain (0x140227990) do before the first frame.
// Development builds only. Each piece runs in a copy of the process first; one that fails there is told and left out.
#include "pes_match_boot.hpp"

#include <execinfo.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <iterator>
#include <map>
#include <string>
#include <string_view>

#include "pes_dispatch.hpp"
#include "pes_match_process.hpp"
#include "pes_match_system.hpp"

extern "C" const char __executable_start;
void TellPesCallers();
bool LayerHolds(uint64_t va);

// The layer's translations of the functions written anew below, where it has them.
[[gnu::weak]] void pes_fn_1414A1310(PesState&);
[[gnu::weak]] void pes_fn_1449E6DE0(PesState&);
[[gnu::weak]] void pes_fn_1414A17A0(PesState&);
[[gnu::weak]] void pes_fn_1449E9030(PesState&);
[[gnu::weak]] void pes_fn_1414B0440(PesState&);
[[gnu::weak]] void pes_fn_144A14570(PesState&);
[[gnu::weak]] void pes_fn_141480AA0(PesState&);
[[gnu::weak]] void pes_fn_14494E5D0(PesState&);
[[gnu::weak]] void pes_fn_1415A3800(PesState&);
[[gnu::weak]] void pes_fn_144B415A0(PesState&);
[[gnu::weak]] void pes_fn_141B04830(PesState&);
[[gnu::weak]] void pes_fn_15B226E10(PesState&);
[[gnu::weak]] void pes_fn_1403E8890(PesState&);
[[gnu::weak]] void pes_fn_143E93650(PesState&);
[[gnu::weak]] void pes_fn_1403FA490(PesState&);
[[gnu::weak]] void pes_fn_143EB2190(PesState&);
[[gnu::weak]] void pes_fn_1403EF410(PesState&);
[[gnu::weak]] void pes_fn_143E9DBA0(PesState&);
[[gnu::weak]] void pes_fn_141B57880(PesState&);
[[gnu::weak]] void pes_fn_15B23E080(PesState&);
[[gnu::weak]] void pes_fn_1415CEDB0(PesState&);
[[gnu::weak]] void pes_fn_1415CF190(PesState&);
[[gnu::weak]] void pes_fn_144B4D520(PesState&);
[[gnu::weak]] void pes_fn_140408D20(PesState&);
[[gnu::weak]] void pes_fn_1404058D0(PesState&);
[[gnu::weak]] void pes_fn_14040AEC0(PesState&);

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
void ModuleFileName(PesState& s) { s.gpr[RAX] = PutWide(s.gpr[RDX], uint32_t(s.gpr[R8]), u"\\PES\\PES2021.exe"); }
void TempPath(PesState& s) { s.gpr[RAX] = PutWide(s.gpr[RDX], uint32_t(s.gpr[RCX]), u"\\Temp\\"); }

// GetAdaptersAddresses: one network adapter with nothing in it, as PES walks the list without asking whether there is one.
void OneEmptyAdapter(PesState& s) {
  constexpr uint32_t kBytes = 0x200;
  constexpr uint64_t kSizeArgument = 0x28;  // the fifth, behind the return address and the four registers' room
  if (s.gpr[R9]) std::memset(reinterpret_cast<void*>(s.gpr[R9]), 0, kBytes);
  Store(At<uint64_t>(s.gpr[RSP] + kSizeArgument), kBytes);
  s.gpr[RAX] = 0;
}

constexpr struct { std::string_view name; void (*model)(PesState&); } kModels[] = {
    {"iphlpapi.dll!GetAdaptersAddresses", OneEmptyAdapter},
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
    for (const int fault : {SIGSEGV, SIGBUS, SIGFPE, SIGILL})
      std::signal(fault, [](int) {  // the copy is lost anyway: say how the start came here
        std::fprintf(stderr, "boot: fell; the calls there:");
        TellPesCallers();
        void* frames[24];
        for (int i = 2, n = backtrace(frames, int(std::size(frames))); i < n; ++i)
          std::fprintf(stderr, "boot:   pes_match+%#tx\n", static_cast<const char*>(frames[i]) - &__executable_start);
        std::_Exit(3);
      });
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

// Small functions of the game whose code is scrambled, written anew from what their callers expect of them.

// The game's settings (made by 0x14149A350, kept at 0x143704E38): the part before the version's text. What the step `status` sets itself is left
// 0; the picture's size and what follows from it (+0x20 to +0x6F) INF come later, from `render`.
void SettingsDefaults(PesState& s) {
  constexpr uint64_t kBytes = 0xC0;
  const uint64_t settings = s.gpr[RCX];
  std::memset(reinterpret_cast<void*>(settings), 0, kBytes);
  constexpr float kBackground = 19.0f / 30;  // +0x00: two equal numbers in a finished one; INF a colour
  Store(settings + 0x00, kBackground), Store(settings + 0x04, kBackground);
  s.gpr[RAX] = settings;
}
void Nothing(PesState&) {}  // what it set shows nowhere in a finished settings object

// How many archives may be open at once, for the file library's set-up (0x14149AB60). The library keeps 2 * this + 13 + 134 in 0x143707630: 225.
void OpenArchives(PesState& s) {
  constexpr uint64_t kOpenArchives = 39;
  s.gpr[RAX] = kOpenArchives;
}

// The address of entry `ecx` of the list at 0x1437CEBF0 (its count in the first word, its entries behind the pointer at +8).
void ListEntry(PesState& s) {
  constexpr uint64_t kList = 0x1437CEBF0, kEntries = 0x08;
  s.gpr[RAX] = At<uint64_t>(At<uint64_t>(kList) + kEntries) + uint32_t(s.gpr[RCX]) * sizeof(uint64_t);
}

// The clock behind PES's times: Windows' ticks in a second, and a tick in seconds.
void ReadClockRate(PesState&) {
  constexpr uint64_t kTicksPerSecond = 0x1436EDE58, kSecondsPerTick = 0x1436EDE60, kWindowsTicks = 10'000'000;
  Store(kTicksPerSecond, kWindowsTicks);
  Store(kSecondsPerTick, 1.0 / kWindowsTicks);
}

// std::vector's own: room for `rdx` entries of 24 bytes in the empty vector at `rcx` (first, behind the last, end of the room). Answers whether any.
void RoomFor24(PesState& s) {
  constexpr uint64_t kAllocate = 0x1403CF740, kAlign = 0x10, kTag = 0xB0001, kEntryBytes = 24;
  const uint64_t vector = s.gpr[RCX], bytes = s.gpr[RDX] * kEntryBytes;
  if (bytes == 0) return void(s.gpr[RAX] = 0);
  s.gpr[R8] = kTag;
  const uint64_t room = CallBack(s, kAllocate, bytes, kAlign);
  Store(vector, room), Store(vector + 8, room), Store(vector + 16, room + bytes);
  s.gpr[RAX] = 1;
}

// The place before the first entry of the linked list at rcx + 8, for a walk over it: the list, and its first link.
void ListBegin(PesState& s) {
  constexpr uint64_t kList = 0x08, kFirst = 0x28;
  const uint64_t list = s.gpr[RCX] + kList;
  Store(s.gpr[RDX], list), Store(s.gpr[RDX] + 8, At<uint64_t>(list + kFirst));
  s.gpr[RAX] = s.gpr[RDX];
}

// The device of Windows' game pads (0x20 bytes, made by the step `hid`): nobody plays with one here, so it stands without what lies behind it.
void NoPads(PesState& s) {
  constexpr uint64_t kMethods = 0x142ACAA40, kBytes = 0x20;
  std::memset(reinterpret_cast<void*>(s.gpr[RCX]), 0, kBytes);
  Store(s.gpr[RCX], kMethods);
  s.gpr[RAX] = s.gpr[RCX];
}

// By the function's address and by the scrambled place it jumps to.
const struct { uint64_t va; void (*theirs)(PesState&); void (*ours)(PesState&); } kWrittenAnew[] = {  // theirs: null where the layer has none
    {0x1414A1310, pes_fn_1414A1310, SettingsDefaults},
    {0x1449E6DE0, pes_fn_1449E6DE0, SettingsDefaults},
    {0x1414A17A0, pes_fn_1414A17A0, Nothing},
    {0x1449E9030, pes_fn_1449E9030, Nothing},
    {0x1414B0440, pes_fn_1414B0440, Nothing},
    {0x144A14570, pes_fn_144A14570, Nothing},
    {0x141480AA0, pes_fn_141480AA0, OpenArchives},
    {0x14494E5D0, pes_fn_14494E5D0, OpenArchives},
    {0x1415A3800, pes_fn_1415A3800, Nothing},  // sets a variable of the library to 0, which it is
    {0x144B415A0, pes_fn_144B415A0, Nothing},
    {0x141B04830, pes_fn_141B04830, ListEntry},
    {0x15B226E10, pes_fn_15B226E10, ListEntry},
    {0x1403E8890, pes_fn_1403E8890, ReadClockRate},
    {0x143E93650, pes_fn_143E93650, ReadClockRate},
    {0x1403FA490, pes_fn_1403FA490, RoomFor24},
    {0x143EB2190, pes_fn_143EB2190, RoomFor24},
    {0x1403EF410, pes_fn_1403EF410, ListBegin},
    {0x143E9DBA0, pes_fn_143E9DBA0, ListBegin},
    {0x141B57880, pes_fn_141B57880, NoPads},
    {0x15B23E080, pes_fn_15B23E080, NoPads},
    {0x1415CEDB0, pes_fn_1415CEDB0, Nothing},  // the same connection: a switch, given 0
    {0x1415CF190, pes_fn_1415CF190, Nothing},  // the address of a debugger's connection, 127.0.0.1
    {0x144B4D520, pes_fn_144B4D520, Nothing},
    {0x140408D20, pes_fn_140408D20, Nothing},  // puts the picture's settings into words, for the settings window
    {0x1404058D0, pes_fn_1404058D0, Nothing},  // the step `platform`: makes the window
    {0x14040AEC0, pes_fn_14040AEC0, Nothing},  // asks Windows for the screen's modes; `status` takes an empty list
};

}  // namespace

void (*PesStandIn(uint64_t va))(PesState&) {
  for (const auto& written : kWrittenAnew)
    if (written.va == va) return written.ours;
  const auto import = g_imports.find(va);
  if (import == g_imports.end() || RuntimeModel(va)) return nullptr;
  if (import->second.model) return import->second.model;
  std::fprintf(stderr, "boot: %s answers 0\n", import->second.name.c_str());
  return import->second.model = Zero;
}

// The layer's functions call each other directly, so ours have to stand at the entry of theirs. (In a layer made for the start they are PES_REPLACE.)
void PutInOurs() {
  constexpr uint8_t kJump = 0xE9;  // and 32 bits, from behind them
  constexpr uint64_t kPageBytes = 0x1000;
  for (const auto& written : kWrittenAnew) {
    if (!written.theirs) continue;  // PesStandIn answers for it
    const auto theirs = reinterpret_cast<uint64_t>(written.theirs);
    const int32_t way = int32_t(reinterpret_cast<uint64_t>(written.ours) - (theirs + 5));
    const uint64_t page = theirs & ~(kPageBytes - 1);
    if (mprotect(reinterpret_cast<void*>(page), 2 * kPageBytes, PROT_READ | PROT_WRITE | PROT_EXEC) != 0) Die("a function of the layer stays closed", written.va);
    Store(theirs, kJump);
    Store(theirs + 1, way);
  }
}

void BootPes() {
  ReadImports();
  PutInOurs();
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
