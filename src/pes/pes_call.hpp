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
#ifdef PES_CHECK
  // An argument left out, or handed over as the wrong kind, must show: PES's function then finds this and not what happened to be there.
  constexpr uint64_t kNotGiven = 0xDEADBEEFDEADBEEF;  // no address, and no sensible number
  for (int k = 0; k < kInRegisters; ++k) s.gpr[kArgument[k]] = s.xmm[k][0] = s.xmm[k][1] = kNotGiven;
#endif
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


// As Call, for a function written by hand that keeps PES's stack: s.gpr[rsp] is what PES's is at its call, and the callee runs where PES's would.
// What a translated function leaves on the stack is read again by some that do not set all of a record before they use it.
template <typename Result = void, typename... Arguments>
Result CallFromPesFrame(PesState& s, void (*function)(PesState&), Arguments... arguments) {
  constexpr int kRsp = 4, kInRegisters = 4;
  constexpr uint64_t kBelow = (kInRegisters + (sizeof...(Arguments) > kInRegisters ? sizeof...(Arguments) - kInRegisters : 0)) * sizeof(uint64_t);
  s.gpr[kRsp] += kBelow;  // Call lays the home slots and the further arguments below the pointer
  if constexpr (std::is_void_v<Result>) {
    Call(s, function, arguments...);
    s.gpr[kRsp] -= kBelow;
  } else {
    const Result answer = Call<Result>(s, function, arguments...);
    s.gpr[kRsp] -= kBelow;
    return answer;
  }
}

// PES's own room on the stack for a function written by hand, while this stands: its pushes and what it takes off rsp. PES's functions called meanwhile run
// where they do in PES. That matters twice: with seven arguments or more, which would otherwise lie where the function's own caller keeps its numbers, and
// because some of PES's functions hand on bytes they never set, which are what an earlier call left there (tools/dev/translate/check_depth.py).
class StackRoom {
 public:
  StackRoom(PesState& s, uint64_t bytes) : s_(s), bytes_(bytes) { s_.gpr[kRsp] -= bytes_; }
  ~StackRoom() { s_.gpr[kRsp] += bytes_; }
  StackRoom(const StackRoom&) = delete;
  StackRoom& operator=(const StackRoom&) = delete;

  // The call PES makes by a jump, as its last act: the room is given back before, and the callee stands where this function stood.
  template <typename Result = void, typename... Arguments>
  Result JumpTo(void (*function)(PesState&), Arguments... arguments) {
    s_.gpr[kRsp] += bytes_;
    bytes_ = -kReturnAddress;  // put back by the destructor
    s_.gpr[kRsp] += kReturnAddress;
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

 private:
  static constexpr int kRsp = 4;
  static constexpr uint64_t kReturnAddress = 8;
  PesState& s_;
  uint64_t bytes_;
};

}  // namespace pes
