// The check build's comparison of a function written by hand with PES's (pes_replace.hpp).
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "pes_replace.hpp"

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

uint64_t ReplacedDiffer() {
  uint64_t n = 0;
  for (const auto& [name, t] : g_tally) n += t.differ;
  return n;
}

void CheckReplaced(PesState& s, const char* name, void (*theirs)(PesState&), void (*ours)(PesState&), std::initializer_list<Written> written,
                   int answer_bytes) {
  static bool inside = false;
  if (inside) return theirs(s);  // called by PES's side of a check
  inside = true;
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
  static std::vector<std::pair<uint64_t, uint8_t>> stores;
  stores.clear();
  s.mem.wlog = &stores;
  theirs(s);
  s.mem.wlog = nullptr;
  inside = false;  // what ours calls is checked in its turn
  for (const auto& [at, value] : stores) {
    bool expected = at - (rsp - kStackBytes) < kStackBytes + kHomeBytes;
    for (const Written& w : written) expected |= at - w.at < w.bytes;
    if (!expected) differ("PES also writes", at, value, 0);
  }
  const Registers their_registers = RegistersOf(s);
  const auto their_memory = Copy(written);

  std::memcpy(s.gpr, before.gpr, sizeof before.gpr);
  std::memcpy(s.xmm, before.xmm, sizeof before.xmm);
  size_t k = 0;
  for (const Written& w : written) std::memcpy(reinterpret_cast<void*>(w.at), memory_before[k++].data(), w.bytes);
  ours(s);

  for (int r : kKeptGpr)
    if (s.gpr[r] != their_registers.gpr[r]) differ("register", r, their_registers.gpr[r], s.gpr[r]);
  if (const uint64_t mask = answer_bytes ? ~uint64_t{0} >> (64 - 8 * answer_bytes) : 0; (s.gpr[0] ^ their_registers.gpr[0]) & mask)
    differ("answer", 0, their_registers.gpr[0] & mask, s.gpr[0] & mask);
  for (int x = kKeptXmmFrom; x < 16; ++x)
    for (int half : {0, 1})
      if (s.xmm[x][half] != their_registers.xmm[x][half]) differ("xmm register", x, their_registers.xmm[x][half], s.xmm[x][half]);
  k = 0;
  for (const Written& w : written) {
    const auto* our_memory = reinterpret_cast<const uint8_t*>(w.at);
    for (uint64_t b = 0; b < w.bytes; ++b)
      if (our_memory[b] != their_memory[k][b]) {
        differ("byte", b, their_memory[k][b], our_memory[b]);
        break;
      }
    ++k;
  }
  tally.differ += differs;
}

}  // namespace pes
