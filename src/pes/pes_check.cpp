// The check build's comparison of a function written by hand with PES's (pes_replace.hpp).
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "pes_replace.hpp"

PES_LINKS_A_LAYER_BY_LOOKUP  // it compares what PES and ours write

namespace pes {
namespace {

constexpr int kRsp = 4;
constexpr int kKeptGpr[] = {3, kRsp, 5, 6, 7, 12, 13, 14, 15};  // rbx rsp rbp rsi rdi r12-r15: a Windows x64 function keeps them
constexpr int kKeptXmmFrom = 6;                                 // and xmm6 to xmm15
constexpr uint64_t kStackBytes = 1 << 20;                       // no function of the match goes deeper below its caller
constexpr uint64_t kHomeBytes = 0x28;                           // the return address and the callee's own four slots above it
constexpr int kReportsMax = 20;

struct Tally {
  uint64_t calls = 0, differ = 0;
};
std::map<std::string, Tally> g_tally;
int g_reports = 0;
std::vector<std::pair<uint64_t, uint8_t>> g_stores;  // what PES's function wrote, in its order

struct Block {
  uint64_t at, bytes;
  size_t from, to = SIZE_MAX;  // the stores while it was taken
};
struct HeapUse {
  std::vector<Block> blocks;
  uint64_t not_its_own = 0;  // a block given back that was taken before the call
};
HeapUse* g_heap_use = nullptr;  // of the call that is watched
bool g_in_theirs = false;       // PES's side of a check runs

void Report() {
  for (const auto& [name, t] : g_tally)
    std::fprintf(stderr, "check %s: %llu calls, %llu differ\n", name.c_str(), static_cast<unsigned long long>(t.calls), static_cast<unsigned long long>(t.differ));
}
// The match's reader ends it by closing the pipe.
const bool g_reports_at_end = (std::signal(SIGPIPE, [](int) { Report(); std::_Exit(0); }), std::atexit(Report) == 0);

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
  if (g_heap_use) g_heap_use->blocks.push_back({at, bytes, g_stores.size()});
}
void HeapGivenBack(uint64_t at) {
  if (!g_heap_use) return;
  for (Block& b : g_heap_use->blocks)
    if (b.at == at && b.to == SIZE_MAX) {
      b.to = g_stores.size();
      return;
    }
  g_heap_use->not_its_own = at;
}

uint64_t ReplacedDiffer() {
  uint64_t n = 0;
  for (const auto& [name, t] : g_tally) n += t.differ;
  return n;
}

void CheckReplaced(PesState& s, const char* name, void (*theirs)(PesState&), void (*ours)(PesState&), std::initializer_list<Written> written,
                   int answer_bytes) {
  if (g_in_theirs) return theirs(s);  // called by PES's side of a check
  g_in_theirs = true;
  Tally& tally = g_tally[name];
  ++tally.calls;
  bool differs = false;
  const auto differ = [&](const char* what, uint64_t at, uint64_t their_value, uint64_t our_value) {
    differs = true;
    if (g_reports++ < kReportsMax)
      std::fprintf(stderr, "check %s, call %llu: %s %#llx: PES %#llx, ours %#llx\n", name, static_cast<unsigned long long>(tally.calls), what,
                   static_cast<unsigned long long>(at), static_cast<unsigned long long>(their_value), static_cast<unsigned long long>(our_value));
  };

  const Registers before = RegistersOf(s);
  const uint64_t rsp = before.gpr[kRsp];
  const auto memory_before = Copy(written);
  const auto watched = [&](void (*function)(PesState&)) {
    HeapUse use, *const outer = g_heap_use;
    g_heap_use = &use;
    function(s);
    g_heap_use = outer;
    return use;
  };
  g_stores.clear();
  s.mem.wlog = &g_stores;
  const HeapUse their_heap = watched(theirs);
  s.mem.wlog = nullptr;
  g_in_theirs = false;  // what ours calls is checked in its turn
  for (size_t n = 0; n < g_stores.size(); ++n) {
    const auto [at, value] = g_stores[n];
    bool expected = at - (rsp - kStackBytes) < kStackBytes + kHomeBytes;
    for (const Written& w : written) expected |= at - w.at < w.bytes;
    for (const Block& b : their_heap.blocks) expected |= at - b.at < b.bytes && n >= b.from && n < b.to;
    if (!expected) differ("PES also writes", at, value, 0);
  }
  const Registers their_registers = RegistersOf(s);
  const auto their_memory = Copy(written);

  std::memcpy(s.gpr, before.gpr, sizeof before.gpr);
  std::memcpy(s.xmm, before.xmm, sizeof before.xmm);
  size_t k = 0;
  for (const Written& w : written) std::memcpy(reinterpret_cast<void*>(w.at), memory_before[k++].data(), w.bytes);
  const HeapUse our_heap = watched(ours);
  for (const HeapUse* use : {&their_heap, &our_heap}) {
    for (const Block& b : use->blocks)
      if (b.to == SIZE_MAX) differ("a block kept", b.at, use == &their_heap ? b.bytes : 0, use == &our_heap ? b.bytes : 0);
    if (use->not_its_own) differ("a block given back", use->not_its_own, use == &their_heap, use == &our_heap);
  }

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
      if (our_memory[b] != their_memory[k][b]) {
        differ("byte", b, their_memory[k][b], our_memory[b]);
        break;
      }
    ++k;
  }
  tally.differ += differs;
}

void CheckNothing(PesState& s, void (*theirs)(PesState&), void (*ours)(PesState&), const char*, std::initializer_list<Written>) {
  g_in_theirs ? theirs(s) : ours(s);
}

}  // namespace pes
