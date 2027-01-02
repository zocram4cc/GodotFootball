// The check build's comparison of a function written by hand with PES's (pes_replace.hpp).
#include <algorithm>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include <execinfo.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <ucontext.h>
#include <unistd.h>

extern "C" const char __executable_start;
#ifdef PES_COUNTS_LINES
extern "C" void __gcov_dump();
#endif

#include "pes_replace.hpp"

PES_LINKS_A_LAYER_BY_LOOKUP  // it compares what PES and ours write

namespace pes {
namespace {

constexpr int kRsp = 4;
constexpr int kKeptGpr[] = {3, kRsp, 5, 6, 7, 12, 13, 14, 15};  // rbx rsp rbp rsi rdi r12-r15: a Windows x64 function keeps them
constexpr int kKeptXmmFrom = 6;                                 // and xmm6 to xmm15
constexpr uint64_t kStackBytes = 1 << 20;                       // no function of the match goes deeper below its caller
constexpr uint64_t kHomeBytes = 0x28;                           // the return address and the callee's own four slots above it
constexpr int kReportsEach = 3;                                  // differences printed of each function

struct Tally {
  uint64_t calls = 0, differ = 0, by_itself = 0;
  uint64_t unset = 0;  // calls that differ only in what PES itself leaves unset (are_unset_by_pes)
  int reported = 0;
  bool traced = false;  // who wrote the first differing byte has been told
};
std::map<std::string, Tally> g_tally;
using Stores = std::vector<std::pair<uint64_t, uint8_t>>;  // (address, byte) of every store of one side, in its order

struct Block {
  uint64_t at, bytes;
  size_t from, to = SIZE_MAX;  // the stores while it was taken
};
struct HeapUse {
  std::vector<Block> blocks;
  std::vector<uint64_t> older;     // blocks given back that were taken before the call
  const Stores* stores = nullptr;  // of the side that is watched
};
// Whether the side's store number n went into a block of the heap that it held at that moment.
bool IntoOwnBlock(const HeapUse& use, uint64_t at, size_t n) {
  for (const Block& b : use.blocks)
    if (at - b.at < b.bytes && n >= b.from && n < b.to) return true;
  return false;
}
// A byte PES's function wrote that neither is named nor lies on a stack or in its own heap: ours has to write it too, with the same value
// at the end.
struct Stray {
  uint64_t at;
  uint8_t before, after;
  bool ours = false;
};
uint8_t& Byte(uint64_t at) { return *reinterpret_cast<uint8_t*>(at); }
HeapUse* g_heap_use = nullptr;  // of the call that is watched
// While the ours of a check runs: what the functions written by hand that it calls are named to write. Theirs stored that through PesMem;
// ours may store it straight through At<T>(), which no log sees.
std::vector<Written>* g_named_below = nullptr;
bool g_in_theirs = false;       // PES's side of a check runs
uint8_t g_soil = 0;  // and again on a stack full of this, to see which bytes it never sets (are_unset_by_pes); 0: not now
uint64_t g_differences = 0;
const char* g_ours_now = nullptr;  // the function of ours that runs

// PES_LEAVE names a file of functions (addresses) that stay PES's: to look at the others while one of ours is known to be wrong.
bool IsLeftToPes(const char* name) {
  static const std::unordered_set<std::string> left = [] {
    std::unordered_set<std::string> names;
    const char* const file = std::getenv("PES_LEAVE");
    std::ifstream in(file ? file : "");
    for (std::string one; in >> one;) names.insert(one);
    return names;
  }();
  return !left.empty() && left.contains(name);
}

struct Known {
  Tally* tally;
  bool is_left;
};
// By the name's own address: every place hands the same one in each time.
Known& KnownBy(const char* name) {
  static std::unordered_map<const char*, Known> known;
  const auto it = known.find(name);
  return it != known.end() ? it->second : known.emplace(name, Known{&g_tally[name], IsLeftToPes(name)}).first->second;
}

// PES_CHECK_FIRST=N, for a quick look: a function's first N calls are compared, then one in so many. A proof compares them all.
constexpr uint64_t kThenOneIn = 16;
uint64_t ComparedInFull() {
  static const uint64_t first = [] {
    const char* const told = std::getenv("PES_CHECK_FIRST");
    return told ? std::strtoull(told, nullptr, 10) : 0;
  }();
  return first;
}

}  // namespace
void TellWhichOfOurs() {
  const char* const name = g_ours_now ? g_ours_now : g_in_theirs ? "PES's side" : "none of ours";
  for (const char* part : {"check: ended in ", name, "\n"})
    if (write(2, part, std::strlen(part)) < 0) break;
  void* frames[40];
  const int depth = backtrace(frames, 40);
  std::fputs("check: at", stderr);
  for (int i = 0; i < depth; ++i) std::fprintf(stderr, " %#lx", static_cast<unsigned long>(static_cast<const char*>(frames[i]) - &__executable_start));  // for addr2line
  std::fputs("\n", stderr);
}
namespace {

// A crash says in which function of ours it was. SIGTERM too, for one that does not come back.
void TellWhere(int signal) {
  TellWhichOfOurs();
  std::signal(signal, SIG_DFL);
  std::raise(signal);
}
const bool g_tells_where = [] {
  static char stack[65536];
  const stack_t other{stack, 0, sizeof stack};
  sigaltstack(&other, nullptr);
  struct sigaction on_end{};
  on_end.sa_handler = TellWhere;
  on_end.sa_flags = SA_ONSTACK | SA_NODEFER;
  for (const int signal : {SIGSEGV, SIGABRT, SIGBUS, SIGFPE, SIGILL, SIGTERM}) sigaction(signal, &on_end, nullptr);
  return true;
}();

void Report() {
  for (const auto& [name, t] : g_tally)
    std::fprintf(stderr, "check %s: %llu calls, %llu differ%s%s\n", name.c_str(), static_cast<unsigned long long>(t.calls), static_cast<unsigned long long>(t.differ),
                 t.by_itself ? ", by itself" : "", t.unset ? (", " + std::to_string(t.unset) + " more only in what PES leaves unset").c_str() : "");
}
// The match's reader ends it by closing the pipe.
const bool g_reports_at_end = (std::signal(SIGPIPE, [](int) { ReportReplaced(); std::_Exit(0); }), std::atexit(Report) == 0);

// An address as seen from the call: its distance from the arguments, the stack pointer and the named ranges, where near; and the eight bytes it lies in, as
// ours left them, by which a pointer or a return address is known. "" for what is no address (a register's number, an answer).
std::string WhereItLies(uint64_t at, const uint64_t* gpr, std::initializer_list<Written> written) {
  constexpr uint64_t kNear = 1 << 18;
  if (at < kNear) return "";
  std::string out;
  char text[64];
  const auto from = [&](const std::string& name, uint64_t base) {
    if (base < kNear || at - base + kNear >= 2 * kNear) return;
    const bool below = at < base;
    std::snprintf(text, sizeof text, "%c%#llx", below ? '-' : '+', static_cast<unsigned long long>(below ? base - at : at - base));
    out += " " + name + text;
  };
  for (const auto& [name, r] : {std::pair{"rcx", 1}, {"rdx", 2}, {"r8", 8}, {"r9", 9}, {"rsp", kRsp}}) from(name, gpr[r]);
  int k = 0;
  for (const Written& w : written) from("named" + std::to_string(k++), w.at);
  uint64_t around;
  std::memcpy(&around, reinterpret_cast<const void*>(at & ~uint64_t{7}), sizeof around);
  std::snprintf(text, sizeof text, ", ours there %#018llx", static_cast<unsigned long long>(around));
  return out + text;
}

// Who in PES writes a byte: its page is shut against writing while PES's side runs once more; at a write of the byte the program's own calls are told (for
// addr2line), every other write of the page is let through one instruction at a time.
uint64_t g_watched = 0;
struct sigaction g_segv_before, g_trap_before;
void Shut(bool shut) { mprotect(reinterpret_cast<void*>(g_watched & ~uint64_t{4095}), 4096, shut ? PROT_READ : PROT_READ | PROT_WRITE); }
void OnWrite(int, siginfo_t* info, void* context) {
  const auto at = reinterpret_cast<uint64_t>(info->si_addr);
  if ((at ^ g_watched) >> 12) {  // a fault of another kind: it comes again, to the handler there was
    sigaction(SIGSEGV, &g_segv_before, nullptr);
    return;
  }
  if (g_watched - at < 64) {  // a copy stores up to 32 bytes at once
    void* frames[12];
    const int depth = backtrace(frames, 12);
    std::fputs("check: written at", stderr);
    for (int i = 0; i < depth; ++i) std::fprintf(stderr, " %#lx", static_cast<unsigned long>(static_cast<const char*>(frames[i]) - &__executable_start));
    std::fputs("\n", stderr);
  }
  Shut(false);
  static_cast<ucontext_t*>(context)->uc_mcontext.gregs[REG_EFL] |= 0x100;  // trap after the write
}
void OnWritten(int, siginfo_t*, void* context) {
  Shut(true);
  static_cast<ucontext_t*>(context)->uc_mcontext.gregs[REG_EFL] &= ~0x100;
}
void Watch(uint64_t at) {
  g_watched = at;
  struct sigaction on{};
  on.sa_flags = SA_SIGINFO;
  on.sa_sigaction = OnWrite;
  sigaction(SIGSEGV, &on, &g_segv_before);
  on.sa_sigaction = OnWritten;
  sigaction(SIGTRAP, &on, &g_trap_before);
  Shut(true);
}
void EndWatch() {
  Shut(false);
  sigaction(SIGSEGV, &g_segv_before, nullptr);
  sigaction(SIGTRAP, &g_trap_before, nullptr);
}

std::vector<std::vector<uint8_t>> Copy(std::initializer_list<Written> written) {
  std::vector<std::vector<uint8_t>> out;
  for (const Written& w : written) {
    const auto* from = reinterpret_cast<const uint8_t*>(w.at);
    out.emplace_back(from, from + w.bytes);
  }
  return out;
}

struct Registers {
  uint64_t gpr[16], xmm[16][2];
};
Registers RegistersOf(const PesState& s) {
  Registers r;
  std::memcpy(r.gpr, s.gpr, sizeof r.gpr);
  std::memcpy(r.xmm, s.xmm, sizeof r.xmm);
  return r;
}

}  // namespace

void HeapTaken(uint64_t at, uint64_t bytes) {
  if (g_heap_use) g_heap_use->blocks.push_back({at, bytes, g_heap_use->stores->size()});
}
void HeapGivenBack(uint64_t at) {
  if (!g_heap_use) return;
  for (Block& b : g_heap_use->blocks)
    if (b.at == at && b.to == SIZE_MAX) {
      b.to = g_heap_use->stores->size();
      return;
    }
  g_heap_use->older.push_back(at);
}

void ReportReplaced() {
  Report();
  KeepLineCounts();
}
void KeepLineCounts() {  // the match and its copies end without the C library's own end
#ifdef PES_COUNTS_LINES
  __gcov_dump();
#endif
}

void StartTallyAnew() {
  for (auto& [name, t] : g_tally) t = {};
}
void ForTallies(const std::function<void(const char*, uint64_t, uint64_t, uint64_t)>& told) {
  for (const auto& [name, t] : g_tally)
    if (t.calls) told(name.c_str(), t.calls, t.differ, t.by_itself);
}

bool g_is_a_copy = false;

uint64_t ReplacedDiffer() {
  uint64_t n = 0;
  for (const auto& [name, t] : g_tally) n += t.differ;
  return n;
}

// A function called by PES's side of a check. What lies below the stack pointer at a call and after it belongs to nobody, so the pattern goes there again:
// a byte an earlier call left, which a later one hands on without setting it, comes out as the pattern.
void RunWithinTheirs(PesState& s, void (*theirs)(PesState&)) {
  constexpr uint64_t kBelow = 1 << 14;
  const auto soil = [&] {
    if (g_soil) std::memset(&Byte(s.gpr[kRsp] - kBelow), g_soil, kBelow);
  };
  soil();
  theirs(s);
  soil();
}

void CheckReplaced(PesState& s, const char* name, void (*theirs)(PesState&), void (*ours)(PesState&), std::initializer_list<Written> written,
                   int answer_bytes) {
  if (g_in_theirs) return RunWithinTheirs(s, theirs);
  if (g_before_call) g_before_call(s, name);
  Known& known = KnownBy(name);
  if (known.is_left) return theirs(s);
  Tally& tally = *known.tally;
  ++tally.calls;
  if (const uint64_t all = ComparedInFull(); all && tally.calls > all && tally.calls % kThenOneIn) {  // ours alone
    if (g_named_below) g_named_below->insert(g_named_below->end(), written.begin(), written.end());
    const char* const outer_name = std::exchange(g_ours_now, name);
    ours(s);
    g_ours_now = outer_name;
    return;
  }
  g_in_theirs = true;
  struct Difference {
    const char* what;
    uint64_t at, theirs, ours;
  };
  std::vector<Difference> differences;
  std::vector<uint64_t> differing_bytes;
  bool is_only_bytes = true;  // both sides wrote the same places and differ in what they wrote there
  const auto differ = [&](const char* what, uint64_t at, uint64_t their_value, uint64_t our_value) {
    if (differences.size() < kReportsEach) differences.push_back({what, at, their_value, our_value});
    is_only_bytes = false;
  };
  const auto differ_in_byte = [&](const char* what, uint64_t said, uint64_t at, uint64_t their_value, uint64_t our_value) {
    const bool still = is_only_bytes;
    differ(what, said, their_value, our_value);
    is_only_bytes = still;
    differing_bytes.push_back(at);
  };

  const Registers before = RegistersOf(s);
  const uint64_t rsp = before.gpr[kRsp];
  const uint64_t host = reinterpret_cast<uint64_t>(__builtin_frame_address(0));
  // What either side leaves on a stack is nobody's business: PES's below the caller, or this program's below the check (a function written
  // by hand hands translated functions its C++ locals).
  const auto on_a_stack = [&](uint64_t at) { return at - (rsp - kStackBytes) < kStackBytes + kHomeBytes || at - (host - kStackBytes) < kStackBytes; };
  const auto named = [&](uint64_t at) {
    for (const Written& w : written)
      if (at - w.at < w.bytes) return true;
    return false;
  };
  const auto memory_before = Copy(written);
  Stores* const outer = s.mem.wlog;  // of the ours of a check around this one
  const auto watched = [&](void (*function)(PesState&), Stores& stores) {
    HeapUse use, *const outer_use = g_heap_use;
    use.stores = &stores;
    g_heap_use = &use;
    s.mem.wlog = &stores;
    function(s);
    s.mem.wlog = outer;
    g_heap_use = outer_use;
    return use;
  };
  Stores their_stores, our_stores;
  std::vector<uint8_t> overwritten;
  s.mem.wold = &overwritten;
  const HeapUse their_heap = watched(theirs, their_stores);
  s.mem.wold = nullptr;
  g_in_theirs = false;  // what ours calls is checked in its turn

  std::vector<Stray> strays;
  for (size_t n = 0; n < their_stores.size(); ++n)
    if (const uint64_t at = their_stores[n].first; !on_a_stack(at) && !named(at) && !IntoOwnBlock(their_heap, at, n)) strays.push_back({at, overwritten[n], 0});
  const auto by_address = [](const Stray& a, const Stray& b) { return a.at < b.at; };
  std::stable_sort(strays.begin(), strays.end(), by_address);  // the first store of an address knows what it held before the call
  strays.erase(std::unique(strays.begin(), strays.end(), [](const Stray& a, const Stray& b) { return a.at == b.at; }), strays.end());
  for (Stray& w : strays) w.after = Byte(w.at);

  const Registers their_registers = RegistersOf(s);
  const auto their_memory = Copy(written);
  struct Kept {
    uint64_t at;
    std::vector<uint8_t> bytes;
  };
  std::vector<Kept> their_kept;
  for (const Block& b : their_heap.blocks)
    if (b.to == SIZE_MAX) their_kept.push_back({b.at, {&Byte(b.at), &Byte(b.at) + b.bytes}});
  if (g_heap_give_back) {  // the heap as it was: in the order that lets ours take the same blocks again
    HeapUse* const outer_use = g_heap_use;
    g_heap_use = nullptr;
    for (size_t i = their_kept.size(); i-- > 0;) g_heap_give_back(their_kept[i].at);
    for (size_t i = their_heap.older.size(); i-- > 0;) g_heap_take_again(their_heap.older[i]);
    g_heap_use = outer_use;
  }

  std::memcpy(s.gpr, before.gpr, sizeof before.gpr);
  std::memcpy(s.xmm, before.xmm, sizeof before.xmm);
  size_t k = 0;
  for (const Written& w : written) std::memcpy(reinterpret_cast<void*>(w.at), memory_before[k++].data(), w.bytes);
  for (const Stray& w : strays) Byte(w.at) = w.before;
  // The stack as PES's side found it: some functions hand on bytes of it they never set, and ours is to find the same ones there.
  for (size_t n = their_stores.size(); n-- > 0;)
    if (const uint64_t at = their_stores[n].first; at - (rsp - kStackBytes) < kStackBytes + kHomeBytes) Byte(at) = overwritten[n];
  std::vector<Written> below, *const outer_below = g_named_below;
  g_named_below = &below;
  const char* const outer_name = std::exchange(g_ours_now, name);
  const uint64_t differences_before = g_differences;
  const HeapUse our_heap = watched(ours, our_stores);
  g_ours_now = outer_name;
  g_named_below = outer_below;
  if (outer_below) {
    outer_below->insert(outer_below->end(), written.begin(), written.end());
    outer_below->insert(outer_below->end(), below.begin(), below.end());
  }
  const auto named_below = [&](uint64_t at) {
    for (const Written& w : below)
      if (at - w.at < w.bytes) return true;
    return false;
  };

  for (size_t n = 0; n < our_stores.size(); ++n) {
    const auto [at, value] = our_stores[n];
    if (on_a_stack(at)) continue;
    const auto stray = std::lower_bound(strays.begin(), strays.end(), Stray{at, 0, 0}, by_address);
    if (stray != strays.end() && stray->at == at) stray->ours = true;
    else if (!named(at) && !IntoOwnBlock(our_heap, at, n)) differ("ours alone writes", at, 0, value);
  }
  for (const Stray& w : strays)
    if (!w.ours && !named_below(w.at)) differ("PES also writes", w.at, w.after, Byte(w.at));
    else if (Byte(w.at) != w.after) differ_in_byte("another value at", w.at, w.at, w.after, Byte(w.at));
  if (outer)  // the check around this one sees what ours stored, but not where only this call could look
    for (size_t n = 0; n < our_stores.size(); ++n)
      if (const uint64_t at = our_stores[n].first; !on_a_stack(at) && !IntoOwnBlock(our_heap, at, n)) outer->push_back(our_stores[n]);
  size_t kept = 0;
  for (const Block& b : our_heap.blocks) {
    if (b.to != SIZE_MAX) continue;
    if (kept >= their_kept.size() || their_kept[kept].at != b.at || their_kept[kept].bytes.size() != b.bytes ||
        std::memcmp(their_kept[kept].bytes.data(), &Byte(b.at), b.bytes) != 0)
      differ("a block ours keeps", b.at, kept < their_kept.size() ? their_kept[kept].at : 0, b.bytes);
    ++kept;
    if (g_heap_use) g_heap_use->blocks.push_back({b.at, b.bytes, outer ? outer->size() : 0});  // the check around this one keeps it too
  }
  if (kept < their_kept.size()) differ("a block PES keeps", their_kept[kept].at, their_kept[kept].bytes.size(), 0);
  if (our_heap.older != their_heap.older || (!g_heap_give_back && !their_heap.older.empty()))
    differ("an older block given back", their_heap.older.empty() ? 0 : their_heap.older[0], their_heap.older.size(), our_heap.older.size());
  for (const uint64_t at : our_heap.older) HeapGivenBack(at);  // the check around this one sees it given back

  for (int r : kKeptGpr)
    if (s.gpr[r] != their_registers.gpr[r]) differ("register", r, their_registers.gpr[r], s.gpr[r]);
  if (const uint32_t theirs_f = uint32_t(their_registers.xmm[0][0]), ours_f = uint32_t(s.xmm[0][0]); answer_bytes == kAnswersAFloat && theirs_f != ours_f)
    differ("answer, a float", 0, theirs_f, ours_f);
  if (const uint64_t mask = answer_bytes > 0 ? ~uint64_t{0} >> (64 - 8 * answer_bytes) : 0; (s.gpr[0] ^ their_registers.gpr[0]) & mask)
    differ("answer", 0, their_registers.gpr[0] & mask, s.gpr[0] & mask);
  for (int x = kKeptXmmFrom; x < 16; ++x)
    for (int half : {0, 1})
      if (s.xmm[x][half] != their_registers.xmm[x][half]) differ("xmm register", x, their_registers.xmm[x][half], s.xmm[x][half]);
  k = 0;
  for (const Written& w : written) {
    const auto* our_memory = reinterpret_cast<const uint8_t*>(w.at);
    for (uint64_t b = 0; b < w.bytes && !w.scratch; ++b)
      if (our_memory[b] != their_memory[k][b]) differ_in_byte("byte", w.at + b, w.at + b, their_memory[k][b], our_memory[b]);
    ++k;
  }
  // Some of PES's functions hand on bytes they never set: what an earlier call left on the stack. Ours leaves other things there. To tell those from mistakes,
  // PES's side runs again on a stack full of a pattern, laid anew at every call it makes: a byte that comes out differently then was never set. Two patterns,
  // for what lay there in the first run may by chance be one of them. The bytes that came out the same each time are told in place of the others.
  const auto are_unset_by_pes = [&](uint64_t watch) {  // watch: only tell who writes that byte
    if (!is_only_bytes || !their_heap.blocks.empty() || !their_heap.older.empty() || !our_heap.blocks.empty() || !our_heap.older.empty()) return false;
    constexpr uint64_t kBelow = 1 << 16;  // as far as the pattern goes
    const Registers ours_after = RegistersOf(s);
    const auto our_memory_after = Copy(written);
    std::vector<uint8_t> our_bytes;
    for (const Stray& w : strays) our_bytes.push_back(Byte(w.at));
    uint8_t* const below_rsp = &Byte(rsp - kBelow);
    const std::vector<uint8_t> our_stack(below_rsp, below_rsp + kBelow);
    size_t n = 0;
    std::vector<uint8_t> first;
    for (const uint64_t at : differing_bytes) {
      const auto stray = std::lower_bound(strays.begin(), strays.end(), Stray{at, 0, 0}, by_address);
      if (stray != strays.end() && stray->at == at) {
        first.push_back(stray->after);
        continue;
      }
      n = 0;
      for (const Written& w : written) {
        if (at - w.at < w.bytes) first.push_back(their_memory[n][at - w.at]);
        if (at - w.at < w.bytes) break;
        ++n;
      }
    }
    bool all = first.size() == differing_bytes.size();
    std::vector<bool> unset(differing_bytes.size());
    for (const uint8_t pattern : {0xA5, 0x5A}) {
      if (!all) break;
      n = 0;
      for (const Written& w : written) std::memcpy(reinterpret_cast<void*>(w.at), memory_before[n++].data(), w.bytes);
      for (const Stray& w : strays) Byte(w.at) = w.before;
      std::memset(below_rsp, pattern, kBelow);
      std::memcpy(s.gpr, before.gpr, sizeof before.gpr);
      std::memcpy(s.xmm, before.xmm, sizeof before.xmm);
      Stores again;
      g_in_theirs = true, g_soil = pattern;
      if (watch) Watch(watch);
      const HeapUse heap_again = watched(theirs, again);
      if (watch) EndWatch();
      g_in_theirs = false, g_soil = 0;
      all = heap_again.blocks.empty() && heap_again.older.empty();
      // What a run wrote elsewhere, on the strength of another unset byte, would stay: then it is no matter of bytes alone.
      for (const auto& [at, value] : again)
        if (!on_a_stack(at) && !named(at) && !std::binary_search(strays.begin(), strays.end(), Stray{at, 0, 0}, by_address)) all = false;
      for (size_t i = 0; i < unset.size() && i < first.size(); ++i)
        if (Byte(differing_bytes[i]) != first[i]) unset[i] = true;
      if (watch || std::find(unset.begin(), unset.end(), false) == unset.end()) break;
    }
    n = 0;
    for (const Written& w : written) std::memcpy(reinterpret_cast<void*>(w.at), our_memory_after[n++].data(), w.bytes);
    for (size_t i = 0; i < strays.size(); ++i) Byte(strays[i].at) = our_bytes[i];
    std::memcpy(below_rsp, our_stack.data(), kBelow);
    std::memcpy(s.gpr, ours_after.gpr, sizeof ours_after.gpr);
    std::memcpy(s.xmm, ours_after.xmm, sizeof ours_after.xmm);
    if (watch) return false;
    if (all && std::find(unset.begin(), unset.end(), false) == unset.end()) return true;
    if (all) {  // tell the bytes PES does set
      differences.clear();
      for (size_t i = 0; i < unset.size() && differences.size() < kReportsEach; ++i)
        if (!unset[i]) differences.push_back({"another value at", differing_bytes[i], first[i], Byte(differing_bytes[i])});
    }
    return false;
  };
  bool differs = !differences.empty();
  if (differs && are_unset_by_pes(0)) differs = false, ++tally.unset;
  if (differs && !tally.traced && !differing_bytes.empty()) {
    tally.traced = true;
    std::fprintf(stderr, "check %s, call %llu: who writes %#llx:\n", name, static_cast<unsigned long long>(tally.calls), static_cast<unsigned long long>(differing_bytes[0]));
    are_unset_by_pes(differing_bytes[0]);
  }
  for (const Difference& d : differences)
    if (differs && tally.reported++ < kReportsEach)
      std::fprintf(stderr, "check %s, call %llu: %s %#llx: PES %#llx, ours %#llx%s\n", name, static_cast<unsigned long long>(tally.calls), d.what,
                   static_cast<unsigned long long>(d.at), static_cast<unsigned long long>(d.theirs), static_cast<unsigned long long>(d.ours),
                   WhereItLies(d.at, before.gpr, written).c_str());
  tally.differ += differs;
  if (differs && g_differences == differences_before) ++tally.by_itself;  // not because of one it called
  g_differences += differs;
}

namespace {

// PES_CHECK_ORDERS=N: so many calls of each function that gives orders are compared (kOrdersEach without it, none with 0).
constexpr uint64_t kOrdersEach = 200;
constexpr unsigned kCopyLimit_s = 600;
// How a copy of the match ends, so that no other end is taken for one: kCompared and what it found.
constexpr int kCompared = 64, kDiffers = 1, kByItself = 2, kUnset = 4;

uint64_t OrdersCompared() {
  static const uint64_t each = [] {
    const char* const told = std::getenv("PES_CHECK_ORDERS");
    const uint64_t n = told ? std::strtoull(told, nullptr, 10) : kOrdersEach;
    return ComparedInFull() ? std::min(n, ComparedInFull()) : n;  // beyond that CheckReplaced leaves calls out
  }();
  return each;
}

// Orders (a message, a film, the next step) cannot be given twice in the match. In a copy of it they can: it runs PES's side and ours on this very call
// and is thrown away. What goes to other threads or out of the program is not seen.
void CompareInACopy(PesState& s, const char* name, void (*theirs)(PesState&), void (*ours)(PesState&), std::initializer_list<Written> written, int answer_bytes) {
  Tally& tally = *KnownBy(name).tally;
  std::fflush(stderr);
  const pid_t copy = fork();
  if (copy == 0) {
    g_is_a_copy = true;
    g_before_call = nullptr;
    std::signal(SIGALRM, SIG_DFL);
    alarm(kCopyLimit_s);
    const Tally before = tally;
    CheckReplaced(s, name, theirs, ours, written, answer_bytes);
    std::fflush(stderr);
    KeepLineCounts();
    _exit(kCompared | (tally.differ > before.differ ? kDiffers : 0) | (tally.by_itself > before.by_itself ? kByItself : 0) | (tally.unset > before.unset ? kUnset : 0));
  }
  if (copy < 0) return;
  int ended = 0;
  while (waitpid(copy, &ended, 0) < 0) {}
  ++tally.calls;
  const int found = WIFEXITED(ended) ? WEXITSTATUS(ended) : 0;
  if (!(found & kCompared)) {
    std::fprintf(stderr, "check %s, call %llu: ENDED in its copy, %s %d\n", name, static_cast<unsigned long long>(tally.calls), WIFSIGNALED(ended) ? "signal" : "with",
                 WIFSIGNALED(ended) ? WTERMSIG(ended) : found);
    ++tally.differ, ++tally.by_itself;
    return;
  }
  tally.unset += (found & kUnset) != 0;
  if (!(found & kDiffers)) return;
  ++tally.differ, ++tally.reported;
  tally.by_itself += (found & kByItself) != 0;
}

}  // namespace

// A function that gives orders: compared in a copy of the match, call by call; in a copy already, like any other.
void CheckNothing(PesState& s, void (*theirs)(PesState&), void (*ours)(PesState&), const char* name, std::initializer_list<Written> written,
                  int answer_bytes) {
  if (g_in_theirs) return RunWithinTheirs(s, theirs);
  if (g_before_call) g_before_call(s, name);  // a made-up case may wait for a function that gives orders
  const Known& known = KnownBy(name);
  if (known.is_left) return theirs(s);
  if (g_is_a_copy) return CheckReplaced(s, name, theirs, ours, written, answer_bytes);
  if (known.tally->calls < OrdersCompared()) CompareInACopy(s, name, theirs, ours, written, answer_bytes);
  if (g_named_below) g_named_below->insert(g_named_below->end(), written.begin(), written.end());
  const char* const outer_name = std::exchange(g_ours_now, name);
  ours(s);
  g_ours_now = outer_name;
}

}  // namespace pes
