// For adapters of functions written by hand: PES's memory at an address, and calls of PES's functions that are still translated.
#pragma once
#include <bit>
#include <cstdint>
#include <type_traits>

#include "translated/pes_state.hpp"

namespace pes {

template <typename T>
T& At(uint64_t address) {
  return *reinterpret_cast<T*>(address);
}

// Calls a translated function with integers, addresses or floats, as Windows x64 passes them, on the stack below the caller's. Result: void, an
// integer (as many bytes of rax as it has) or a float (xmm0).
template <typename Result = void, typename... Arguments>
Result Call(PesState& s, void (*function)(PesState&), Arguments... arguments) {
  static_assert(((std::is_integral_v<Arguments> || std::is_same_v<Arguments, float>) && ...));
  constexpr int kRsp = 4, kArgument[] = {1, 2, 8, 9};  // rcx rdx r8 r9, or xmm0 to xmm3 for a float
  constexpr int kInRegisters = 4;
  constexpr uint64_t kSlot = sizeof(uint64_t);
  constexpr uint64_t kHomeBytes = kInRegisters * kSlot;  // the callee's own slots; the fifth argument lies above them
  constexpr uint64_t kOnStack = sizeof...(Arguments) > kInRegisters ? sizeof...(Arguments) - kInRegisters : 0;
  const uint64_t rsp = s.gpr[kRsp], frame = (rsp - kHomeBytes - kOnStack * kSlot) & ~uint64_t{15};  // aligned at the call
  int n = 0;
  const auto pass = [&](auto argument) {
    const int k = n++;
    uint64_t bits;
    if constexpr (std::is_same_v<decltype(argument), float>) bits = std::bit_cast<uint32_t>(argument);
    else bits = uint64_t(argument);
    if (k >= kInRegisters) s.wr(frame + kHomeBytes + (k - kInRegisters) * kSlot, bits, kSlot);
    else if constexpr (std::is_same_v<decltype(argument), float>) s.xmm[k][0] = bits, s.xmm[k][1] = 0;
    else s.gpr[kArgument[k]] = bits;
  };
  (pass(arguments), ...);
  s.gpr[kRsp] = frame - kSlot;  // the return address
  function(s);
  s.gpr[kRsp] = rsp;
  if constexpr (std::is_same_v<Result, float>) return s.x_f32(0);
  else if constexpr (std::is_same_v<Result, bool>) return uint8_t(s.gpr[0]) != 0;  // al alone: PES leaves other bits above it
  else if constexpr (!std::is_void_v<Result>) return Result(s.gpr[0]);
}

}  // namespace pes
