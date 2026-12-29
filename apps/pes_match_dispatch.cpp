// Which code a call of PES's runs: the layer asks here (CMakeLists.txt: --wrap of pes_dispatch_lookup), so this program's own
// functions stand before the layer's, and the system's models behind them.
#include <cstdio>
#include <cstdlib>
#include <map>

#include "os/program.hpp"
#include "pes/guarded/guarded.hpp"
#include "pes_match_answered.hpp"
#include "pes_match_answers.hpp"
#include "pes_match_emulate.hpp"
#include "pes_match_light.hpp"
#include "pes_match_boot.hpp"
#include "pes_match_nets.hpp"
#include "pes_match_process.hpp"
#include "pes_match_system.hpp"

#ifdef PES_EMULATE
[[gnu::weak]] void (*PesStandIn(uint64_t va))(PesState&);
#endif

extern "C++" {
#ifdef _WIN32  // an address is a `long long` there
#define ADDRESS_LETTER "y"
#else
#define ADDRESS_LETTER "m"
#endif
PesDispatch __real_lookup(uint64_t va) __asm__("__real__Z19pes_dispatch_lookup" ADDRESS_LETTER);
PesDispatch __wrap_lookup(uint64_t va) __asm__("__wrap__Z19pes_dispatch_lookup" ADDRESS_LETTER);
void __wrap_missing(uint64_t va) __asm__("__wrap__Z20pes_dispatch_missing" ADDRESS_LETTER);
}

namespace {

// Listeners of the frame that talk to the system and hold no part of the match: online client.
constexpr uint64_t kSkippedListeners[] = {0x141217400};
void ReturnZero(PesState& s) { s.gpr[RAX] = 0; }

// What answers only while something holds: asked at every call. No other list below holds these addresses.
PesDispatch WhileItHolds(uint64_t va) {
#ifdef PES_EMULATE
  if (const auto corner = NetCorner(va)) return {corner};
#endif
  if (const auto light = LightService(va)) return {light};
  return {AnswerListener(va)};
}

// What answers the same for as long as the program runs: asked once an address.
PesDispatch ForGood(uint64_t va) {
  if (const auto written = pes::GuardedFunction(va)) return {written};
#ifdef PES_EMULATE
  if (const auto stand_in = PesStandIn ? PesStandIn(va) : nullptr) return {stand_in};
#endif
  if (const auto math = NetMath(va)) return {math};
  for (uint64_t skipped : kSkippedListeners)
    if (va == skipped) return {ReturnZero};
#ifdef PES_EMULATE  // PES_FORGET=ADDRESS: the emulator's own check, functions from there on count as missing
  static const uint64_t forgotten = std::getenv("PES_FORGET") ? std::strtoull(std::getenv("PES_FORGET"), nullptr, 16) : UINT64_MAX;
  if (va >= forgotten && va < kPesCodeHigh) return {nullptr};
#endif
  const PesDispatch d = __real_lookup(va);
  if (d.fn) return d;
  if (const auto runtime = RuntimeModel(va)) return {runtime};
  return {nullptr};
}

AnsweredCalls g_answered;

PesDispatch Known(uint64_t va) {
  if (const PesDispatch d = WhileItHolds(va); d.fn) return d;
  if (const auto kept = g_answered.Find(va)) return {kept};
  const PesDispatch d = ForGood(va);
  if (d.fn) g_answered.Keep(va, d.fn);
  return d;
}

// The stack's words that look like return addresses into PES's code: the way the frame came to a missing function.
void PrintPesCallers() {
  constexpr int kMostShown = 6;
  constexpr uint64_t kTextEnd = 0x142530000;
  int shown = 0;
  for (uint64_t at = g_cpu.gpr[RSP]; shown < kMostShown && at < At<uint64_t>(g_cpu.gs_base + kTebStackBase); at += 8)
    if (const uint64_t from = At<uint64_t>(at); from >= kPesCodeLow && from < kTextEnd) std::fprintf(stderr, " %#llx", static_cast<unsigned long long>(from)), ++shown;
  std::fprintf(stderr, "\n");
}

}  // namespace

void TellPesCallers() { PrintPesCallers(); }

bool LayerHolds(uint64_t va) { return __real_lookup(va).fn != nullptr; }
void (*LayerFunction(uint64_t va))(PesState&) { return __real_lookup(va).fn; }

PesDispatch __wrap_lookup(uint64_t va) {
  if (const PesDispatch d = Known(va); d.fn) return d;
#ifdef PES_EMULATE
  if (va >= kPesCodeLow && va < kPesCodeHigh)  // elsewhere is a system call nobody models, or no address at all
    if (const auto f = PesEmulate(va, [](uint64_t a) { return Known(a).fn; })) return {f};
#endif
  std::fprintf(stderr, "pes_match: frame %d reaches a function the layer does not hold, from pes_match+%#tx (nm -n names it); PES's calls so far:", g_frame_number,
               static_cast<const char*>(__builtin_return_address(0)) - os::ProgramStart());
  PrintPesCallers();
  Die("untranslated", va);
}

// A jump the caller's text calls missing: its target may have been translated after the caller.
void __wrap_missing(uint64_t va) { __wrap_lookup(va).fn(g_cpu); }

#ifdef PES_EMULATE
void PesGuarded(PesState& s, unsigned va) {  // apps of a development build define the functions behind the check that nobody has written out yet with this
  static std::map<unsigned, int> seen;
  if (++seen[va] == 1) {
    const uint64_t from = At<uint64_t>(s.gpr[RSP]);
    std::fprintf(stderr, "guarded: %d %09llX from %llx rcx %llx rdx %llx r8 %llx r9 %llx\n", g_frame_number, 0x100000000ull + va, static_cast<unsigned long long>(from),
                 static_cast<unsigned long long>(s.gpr[RCX]), static_cast<unsigned long long>(s.gpr[RDX]), static_cast<unsigned long long>(s.gpr[R8]),
                 static_cast<unsigned long long>(s.gpr[R9]));
  }
  s.gpr[RAX] = s.gpr[RCX];
}
#endif
