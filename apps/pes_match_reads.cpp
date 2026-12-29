// Every access to a guarded page faults: it is noted, the page opened for that one instruction (the processor's trap flag), and guarded again.
// A page that has shown nothing new for a while stays open until the next round.
//
// FILE: the header, then one Access after another in the order they happened, each word of the state at most once a round of its first kind.
// What an access covers beyond its first byte is in its instruction, which the reader decodes.
#include "pes_match_reads.hpp"

#include <signal.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "pes_match_process.hpp"
#include "pes_match_state.hpp"

extern "C" const char __executable_start, etext;  // the linker's: this program's code lies between them

PES_LINKS_A_LAYER_BY_LOOKUP  // it reads PesMem's record of reads

namespace {

constexpr uint64_t kWord = 4;                     // accesses are told apart to this many bytes
constexpr uint64_t kWordsPerPage = kPage / kWord;
constexpr uint16_t kQuietAccesses = 400;          // so many accesses to a page without a new word, and it stays open
constexpr greg_t kTrapFlag = 0x100;               // EFLAGS
constexpr greg_t kWriteFault = 0x2;               // the page fault's error code
constexpr int kOpenAtOnce = 8;                    // the pages one instruction can touch: two operands, each across a border, and some to spare
constexpr size_t kBuffered = 1 << 16;
constexpr int kStackSearched = 256;               // words of the stack looked through for the functions that called
constexpr uint8_t kCallNear = 0xE8;               // the instruction before a return address: call rel32
constexpr uint64_t kCallNearBytes = 5;

constexpr int kCallers = 4;

struct Header { uint64_t guard_state; };          // where GuardState lies in this process: the reader finds the functions by it
struct Access { uint64_t va, instruction; int32_t frame; uint32_t writes; uint64_t callers[kCallers]; };

struct Page { uint8_t read[kWordsPerPage / 8], written[kWordsPerPage / 8]; uint16_t quiet; };
struct Area { uint64_t va, size; Page* pages; };

std::vector<Area> g_areas;
uint64_t g_open[kOpenAtOnce];
int g_open_count = 0;
FILE* g_log = nullptr;
int g_every = 0;
Access g_buffer[kBuffered];
size_t g_buffered = 0;
struct sigaction g_other_faults;

void Flush() {
  if (std::fwrite(g_buffer, sizeof(Access), g_buffered, g_log) != g_buffered) Die("the list of reads cannot be written");
  std::fflush(g_log);
  g_buffered = 0;
}

Page* PageOf(uint64_t va) {
  auto after = std::upper_bound(g_areas.begin(), g_areas.end(), va, [](uint64_t at, const Area& area) { return at < area.va; });
  if (after == g_areas.begin()) return nullptr;
  const Area& area = *--after;
  return va < area.va + area.size ? &area.pages[(va - area.va) / kPage] : nullptr;
}

// Whether the access is the first of its kind to its word.
bool IsNew(Page& page, uint64_t va, bool writes) {
  const uint64_t word = va % kPage / kWord;
  uint8_t& seen = (writes ? page.written : page.read)[word / 8];
  const uint8_t bit = uint8_t(1u << word % 8);
  if (seen & bit) return false;
  seen |= bit;
  return true;
}

// The return addresses of direct calls on this program's own stack, innermost first.
void FindCallers(const greg_t* registers, uint64_t* callers) {
  const uint64_t first = reinterpret_cast<uint64_t>(&__executable_start) + kCallNearBytes, last = reinterpret_cast<uint64_t>(&etext);
  const uint64_t* const stack = reinterpret_cast<const uint64_t*>(registers[REG_RSP]);
  int found = 0;
  for (int i = 0; i < kStackSearched && found < kCallers; ++i)
    if (stack[i] >= first && stack[i] < last && *reinterpret_cast<const uint8_t*>(stack[i] - kCallNearBytes) == kCallNear) callers[found++] = stack[i];
}

void OnAccess(int signal, siginfo_t* info, void* context) {
  const uint64_t va = reinterpret_cast<uint64_t>(info->si_addr), at = va & ~(kPage - 1);
  Page* const page = PageOf(va);
  greg_t* const registers = static_cast<ucontext_t*>(context)->uc_mcontext.gregs;
  if (!page || g_open_count == kOpenAtOnce || std::find(g_open, g_open + g_open_count, at) != g_open + g_open_count) {
    g_other_faults.sa_sigaction(signal, info, context);
    return;
  }
  const bool writes = registers[REG_ERR] & kWriteFault;
  if (IsNew(*page, va, writes)) {
    page->quiet = 0;
    Access& access = g_buffer[g_buffered++] = {va, uint64_t(registers[REG_RIP]), g_frame_number, writes, {}};
    FindCallers(registers, access.callers);
    if (g_buffered == kBuffered) Flush();
  } else {
    ++page->quiet;
  }
  mprotect(reinterpret_cast<void*>(at), kPage, PROT_READ | PROT_WRITE);
  if (page->quiet >= kQuietAccesses) return;
  g_open[g_open_count++] = at;
  registers[REG_EFL] |= kTrapFlag;
}

void OnStep(int, siginfo_t*, void* context) {
  static_cast<ucontext_t*>(context)->uc_mcontext.gregs[REG_EFL] &= ~kTrapFlag;
  while (g_open_count) mprotect(reinterpret_cast<void*>(g_open[--g_open_count]), kPage, PROT_NONE);
}

void GuardAll() {
  for (const Area& area : g_areas) {
    for (uint64_t i = 0; i < area.size / kPage; ++i)
      if (area.pages[i].quiet) area.pages[i].quiet = 0;
    if (mprotect(reinterpret_cast<void*>(area.va), area.size, PROT_NONE)) Die("a range of the state cannot be guarded", area.va);
  }
}

}  // namespace

void GuardState() {
  const char* wish = std::getenv("PES_READS");
  char path[512];
  if (!wish || std::sscanf(wish, "%511s %d", path, &g_every) != 2 || g_every < 1) Die("PES_READS=\"FILE FRAMES\" is needed");
  if (!(g_log = std::fopen(path, "wb"))) Die("the list of reads cannot be opened");
  const Header header{reinterpret_cast<uint64_t>(&GuardState)};
  std::fwrite(&header, sizeof header, 1, g_log);
  for (const auto& [va, size] : StateRanges()) {
    const uint64_t bytes = size / kPage * sizeof(Page);
    void* const pages = mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (pages == MAP_FAILED) Die("no memory for the list of reads");
    g_areas.push_back({va, size, static_cast<Page*>(pages)});
  }
  std::sort(g_areas.begin(), g_areas.end(), [](const Area& a, const Area& b) { return a.va < b.va; });
  struct sigaction on_access{}, on_step{};
  on_access.sa_sigaction = OnAccess;
  on_step.sa_sigaction = OnStep;
  on_access.sa_flags = on_step.sa_flags = SA_SIGINFO;
  sigaction(SIGSEGV, &on_access, &g_other_faults);
  sigaction(SIGTRAP, &on_step, nullptr);
  signal(SIGALRM, SIG_IGN);  // a frame may take minutes here
  GuardAll();
}

void GuardStateAgain() {
  Flush();
  static int since = 0;
  if (++since < g_every) return;
  since = 0;
  GuardAll();
}
