// For adapters of functions written by hand: PES's memory at an address, and calls of PES's functions that are still translated.
#pragma once
#include <cstdint>
#include <type_traits>

#include "translated/pes_state.hpp"

namespace pes {

template <typename T>
T& At(uint64_t address) {
  return *reinterpret_cast<T*>(address);
}

// Calls a translated function with integers or addresses, as Windows x64 passes them, on the stack below the caller's. Result: void, an integer
// (as many bytes of rax as it has) or a float (xmm0).
template <typename Result = void, typename... Arguments>
Result Call(PesState& s, void (*function)(PesState&), Arguments... arguments) {
  static_assert(sizeof...(Arguments) <= 4 && (std::is_integral_v<Arguments> && ...));
  constexpr int kRsp = 4, kArgument[] = {1, 2, 8, 9};  // rcx rdx r8 r9
  constexpr uint64_t kHomeBytes = 0x20;                // the callee's own four slots
  const uint64_t rsp = s.gpr[kRsp];
  int n = 0;
  ((s.gpr[kArgument[n++]] = uint64_t(arguments)), ...);
  s.gpr[kRsp] = ((rsp - kHomeBytes) & ~uint64_t{15}) - sizeof(uint64_t);  // aligned at the call; then the return address
  function(s);
  s.gpr[kRsp] = rsp;
  if constexpr (std::is_same_v<Result, float>) return s.x_f32(0);
  else if constexpr (std::is_same_v<Result, bool>) return uint8_t(s.gpr[0]) != 0;  // al alone: PES leaves other bits above it
  else if constexpr (!std::is_void_v<Result>) return Result(s.gpr[0]);
}

}  // namespace pes
