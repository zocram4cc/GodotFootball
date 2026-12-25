// What every part of pes_match shares: PES's memory, at the addresses it had in the game, and calls into PES's functions.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>

#include "pes_state.hpp"

constexpr uint64_t kPage = 0x1000;
constexpr uint64_t kImageBase = 0x140000000;
constexpr uint64_t kTebStackBase = 0x08, kTebStackLimit = 0x10;          // NT_TIB: the thread's stack range
enum Register { RAX, RCX, RDX, RBX, RSP, RBP, RSI, RDI, R8, R9 };

// Says what went wrong and at which address or value, and ends the program.
[[noreturn]] void Die(const char* what, unsigned long long at = 0);

template <class T>
T At(uint64_t va) {
  T v;
  std::memcpy(&v, reinterpret_cast<const void*>(va), sizeof v);
  return v;
}
template <class T>
void Store(uint64_t va, const T& v) {
  std::memcpy(reinterpret_cast<void*>(va), &v, sizeof v);
}
inline const char* Text(uint64_t va) { return reinterpret_cast<const char*>(va); }
// A std::string of MSVC's at `string` into `to`, cut to fit and filled up with zeros.
void CopyText(uint64_t string, char* to, size_t room);

struct CapturedContext {  // native_ctx.bin: the processor as it was when the state was taken
  uint64_t entry, ret, teb, flags, mxcsr;
  uint64_t gpr[16];
  uint64_t xmm[16][2];
};

extern CapturedContext g_capture;
extern PesState g_cpu;         // the processor PES's functions run on
extern int g_frame_number;     // the logic frame being computed, counted from 1
extern uint64_t g_seed;        // what a match loaded in this run is seeded with

// A call of a PES function from outside any other: rcx, rdx and, where it takes a float, xmm1.
struct Call {
  uint64_t va, rcx, rdx;
  float seconds = 0;
};
void Run(const Call& call);
// The same with up to four whole-number arguments, and what comes back in rax.
uint64_t CallPes(uint64_t va, std::initializer_list<uint64_t> arguments);
// A function of PES's, called from inside one of the system's.
uint64_t CallBack(PesState& s, uint64_t va, uint64_t rcx, uint64_t rdx);
