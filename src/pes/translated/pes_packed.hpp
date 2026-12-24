// pes_packed.hpp: how the packer's code (.impdata) goes on and returns. Only the functions that need it include this header.
//
// The packer jumps with `push target; ... ret` and calls with `push back; push target; ret`: the word at [rsp] is an address of the code it chose, and
// that may lie behind a call instruction like a return address does. What tells them apart is the depth: a word below the slot of the function's own
// return address is never its return. The function is cut into pieces that jump to one another, so that slot is handed on from piece to piece.
#pragma once
#include <utility>

#include "pes_dispatch.hpp"

inline constexpr uint64_t kPesPackedLow = 0x143D14000;  // to kPesCodeHigh: xlate.COMPUTED_RET_RANGES

// The return slot of the function whose piece is being jumped to; 0 when a piece is entered by a call.
inline uint64_t pes_packed_slot = 0;

inline uint64_t pes_packed_enter(const PesState& s) {
  const uint64_t slot = std::exchange(pes_packed_slot, 0);
  return slot ? slot : s.gpr[4];
}
// Before a jump to `to`. Plain code does not ask for the slot, so it is not told.
inline void pes_packed_jump(uint64_t to, uint64_t slot) {
  if (to >= kPesPackedLow && to < kPesCodeHigh) pes_packed_slot = slot;
}
// Is `t`, the word at [rsp], the return address of a translated CALL? At the slot itself a word that is no code counts too: a root call from GF leaves
// a stale one.
inline bool pes_packed_returns(const PesState& s, uint64_t t, uint64_t slot) {
  if (s.gpr[4] < slot) return false;
  // GF's own states hold PES's data, not its code: nothing can be read behind `t` there, and the depth alone ends the chain.
  const bool code = t >= kPesCodeLow && t < kPesCodeHigh && s.rd(t - 8, 8) != 0;
  return code ? pes_behind_call(s, t) : t == 0 || s.gpr[4] == slot;
}
// `ret` and `ret drop`: runs what it enters, and what that returns to in turn, until the function's return address is on top. A target the layer lacks is
// named, not taken for a return.
inline void pes_packed_return(PesState& s, uint64_t slot, uint64_t drop = 0) {
  for (;; drop = 0) {
    const uint64_t t = s.rd(s.gpr[4], 8);
    s.gpr[4] += drop;
    if (pes_packed_returns(s, t, slot + drop)) {
      if (drop) s.wr(s.gpr[4], t, 8);
      return;
    }
    s.gpr[4] += 8;
    pes_packed_jump(t, slot);
    const PesDispatch d = pes_dispatch_lookup(t);
    if (!d.fn) return pes_dispatch_missing(t);
    d.fn(s);
  }
}
