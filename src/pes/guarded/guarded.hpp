// Functions whose bodies PES runs only behind a check outside its image. They are not run and not translated: what each does is worked out from
// its callers, its readable neighbours and the records of a captured match, and written here by hand (docs/ports/pes-port-KickOff.md).
#pragma once
#include <cstdint>
#include <cstring>

#include "../translated/pes_state.hpp"

namespace pes {

// PES enters such a function through a jump at its address, and a caller may have that jump compiled in: both addresses lead to ours.
void (*GuardedFunction(uint64_t va))(PesState&);  // nullptr: not one of them

struct Guarded {
  Guarded(uint64_t va, void (*function)(PesState&));
};

namespace guarded {
enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
template <typename T>
T& At(uint64_t address) {
  return *reinterpret_cast<T*>(address);
}
}  // namespace guarded

}  // namespace pes

// PES_GUARDED(address) { the function's body, on the registers of `s` }: the layer's build makes the generated one weak.
#define PES_GUARDED(va)                                       \
  void pes_fn_##va(PesState& s);                              \
  static const pes::Guarded kGuarded_##va(0x##va, pes_fn_##va); \
  void pes_fn_##va(PesState& s)
