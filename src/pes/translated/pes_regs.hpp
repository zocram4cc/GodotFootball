// PesRegs: a translated function's registers and flags as its own locals (xlate.py --locals, off by default). The compiler then
// keeps them in the processor's registers and drops the flags nothing reads. What the function changed goes back into the PesState
// before every call and at its return, and all of them are read again behind a call: PES's code does not hold to the Windows x64
// rule everywhere (0x140A92D40 keeps xmm4 and xmm5 over its call of 0x140A92DC0), so no register is taken for dead or for kept.
//
// PES_IDENTITY_MEMORY (build_layer.py --identity-memory): every access is a plain load or store at PES's address. Only for a program
// whose memory lies at PES's addresses (pes_match, pes_match_emulate). No write log and no miss report then, so not pes_match_check,
// and an access to address 0 ends the program where PesMem reads 0.
#pragma once
#include <cstddef>
#include <cstdio>
#include <utility>

#include "pes_state.hpp"

struct PesRegs : PesCpu {
  PesState& state;
  PesCpu taken;  // as last read from the state: a register the compiler can show to be unchanged since is not written back
  const uint64_t gs_base;

  [[gnu::always_inline]] explicit PesRegs(PesState& s) : PesCpu(s), state(s), taken(s), gs_base(s.gs_base) {}
  [[gnu::always_inline]] ~PesRegs() { out(); }

  // Only for a value the compiler proves equal to the one read: everything else is stored. `before` follows what is stored, so that
  // it stays what the state holds: a call that does not load a stored register again may be followed by the old value returning.
  template <class T>
  [[gnu::always_inline]] static void keep(T& to, T now, T& before) {
    if (__builtin_constant_p(now == before) && now == before) return;
    to = before = now;
  }
  template <size_t... I>
  [[gnu::always_inline]] void out_numbered(std::index_sequence<I...>) {
    (keep(state.gpr[I], gpr[I], taken.gpr[I]), ...);
    ((keep(state.xmm[I][0], xmm[I][0], taken.xmm[I][0]), keep(state.xmm[I][1], xmm[I][1], taken.xmm[I][1])), ...);
  }
  [[gnu::always_inline]] void out() {
    out_numbered(std::make_index_sequence<16>{});
    keep(state.zf, zf, taken.zf);
    keep(state.pf, pf, taken.pf);
    keep(state.cf, cf, taken.cf);
    keep(state.sf, sf, taken.sf);
    keep(state.of, of, taken.of);
  }
  [[gnu::always_inline]] void in() {
    static_cast<PesCpu&>(*this) = state;
    taken = state;
  }
  // The sets of a call (regsets.py): bits 0-15 the general registers, 16-31 the XMM registers, 32-36 zf pf cf sf of.
  static constexpr uint64_t kAll = (uint64_t(1) << 37) - 1;
  template <uint64_t M, size_t... I>
  [[gnu::always_inline]] void store(std::index_sequence<I...>) {
    ((M >> I & 1 ? keep(state.gpr[I], gpr[I], taken.gpr[I]) : void()), ...);
    ((M >> (16 + I) & 1 ? (keep(state.xmm[I][0], xmm[I][0], taken.xmm[I][0]), keep(state.xmm[I][1], xmm[I][1], taken.xmm[I][1])) : void()), ...);
  }
  template <uint64_t M, size_t... I>
  [[gnu::always_inline]] void load(std::index_sequence<I...>) {
    ((M >> I & 1 ? void(taken.gpr[I] = gpr[I] = state.gpr[I]) : void()), ...);
    ((M >> (16 + I) & 1 ? void((taken.xmm[I][0] = xmm[I][0] = state.xmm[I][0], taken.xmm[I][1] = xmm[I][1] = state.xmm[I][1])) : void()), ...);
  }
#ifdef PES_REGS_POISON
  // The proof of the sets: what a call does not store holds rubbish while it runs, and what it does not load again must come back
  // as it was. A callee that reads more gives other frames; one that writes more ends the program here.
  uint64_t held_gpr[16], held_xmm[16][2];
  bool held_flags[5];
  static constexpr uint64_t kRubbish = 0xDEADBEEF7FA00000ULL;
  bool* flag(int i) { return i == 0 ? &state.zf : i == 1 ? &state.pf : i == 2 ? &state.cf : i == 3 ? &state.sf : &state.of; }
  void poison(uint64_t stored, uint64_t loaded) {
    for (int i = 0; i < 16; ++i) {
      if (!(stored >> i & 1)) state.gpr[i] = kRubbish;
      if (!(loaded >> i & 1)) held_gpr[i] = state.gpr[i];
      if (!(stored >> (16 + i) & 1)) state.xmm[i][0] = state.xmm[i][1] = kRubbish;
      if (!(loaded >> (16 + i) & 1)) held_xmm[i][0] = state.xmm[i][0], held_xmm[i][1] = state.xmm[i][1];
    }
    for (int i = 0; i < 5; ++i) {
      if (!(stored >> (32 + i) & 1)) *flag(i) = !*flag(i);
      if (!(loaded >> (32 + i) & 1)) held_flags[i] = *flag(i);
    }
  }
  void unpoison(uint64_t stored, uint64_t loaded) {
    const auto written = [](int slot) {
      std::fprintf(stderr, "PES_REGS_POISON: a callee wrote slot %d, which its set does not hold\n", slot);
      __builtin_trap();
    };
    for (int i = 0; i < 16; ++i) {
      if (!(loaded >> i & 1)) {
        if (state.gpr[i] != held_gpr[i]) written(i);
        if (!(stored >> i & 1)) state.gpr[i] = taken.gpr[i];
      }
      if (!(loaded >> (16 + i) & 1)) {
        if (state.xmm[i][0] != held_xmm[i][0] || state.xmm[i][1] != held_xmm[i][1]) written(16 + i);
        if (!(stored >> (16 + i) & 1)) state.xmm[i][0] = taken.xmm[i][0], state.xmm[i][1] = taken.xmm[i][1];
      }
    }
    const bool before[5] = {taken.zf, taken.pf, taken.cf, taken.sf, taken.of};
    for (int i = 0; i < 5; ++i)
      if (!(loaded >> (32 + i) & 1)) {
        if (*flag(i) != held_flags[i]) written(32 + i);
        if (!(stored >> (32 + i) & 1)) *flag(i) = before[i];
      }
  }
#endif
  // The state as an argument of anything that takes it: what the callee may need is stored first, what it may change is loaded at
  // the end of the statement that lent it. A call without sets moves everything.
  template <uint64_t Stored, uint64_t Loaded>
  struct Lent {
    PesRegs* regs;
    [[gnu::always_inline]] ~Lent() {
#ifdef PES_REGS_POISON
      regs->unpoison(Stored, Loaded);
#endif
      if constexpr (Loaded == kAll) {
        regs->in();
      } else {
        regs->template load<Loaded>(std::make_index_sequence<16>{});
        if constexpr (Loaded >> 32 & 1) regs->zf = regs->taken.zf = regs->state.zf;
        if constexpr (Loaded >> 33 & 1) regs->pf = regs->taken.pf = regs->state.pf;
        if constexpr (Loaded >> 34 & 1) regs->cf = regs->taken.cf = regs->state.cf;
        if constexpr (Loaded >> 35 & 1) regs->sf = regs->taken.sf = regs->state.sf;
        if constexpr (Loaded >> 36 & 1) regs->of = regs->taken.of = regs->state.of;
      }
    }
    [[gnu::always_inline]] operator PesState&() const { return regs->state; }
  };
  template <uint64_t Stored = kAll, uint64_t Loaded = kAll>
  [[gnu::always_inline]] Lent<Stored, Loaded> lend() {
    if constexpr (Stored == kAll) {
      out();
    } else {
      store<Stored>(std::make_index_sequence<16>{});
      if constexpr (Stored >> 32 & 1) keep(state.zf, zf, taken.zf);
      if constexpr (Stored >> 33 & 1) keep(state.pf, pf, taken.pf);
      if constexpr (Stored >> 34 & 1) keep(state.cf, cf, taken.cf);
      if constexpr (Stored >> 35 & 1) keep(state.sf, sf, taken.sf);
      if constexpr (Stored >> 36 & 1) keep(state.of, of, taken.of);
    }
#ifdef PES_REGS_POISON
    poison(Stored, Loaded);
#endif
    return {this};
  }

#ifdef PES_IDENTITY_MEMORY
  [[gnu::always_inline]] static uint64_t rd(uint64_t a, unsigned n) {
    uint64_t v = 0;
    __builtin_memcpy(&v, reinterpret_cast<const void*>(a), n);
    return v;
  }
  [[gnu::always_inline]] static void wr(uint64_t a, uint64_t v, unsigned n) { __builtin_memcpy(reinterpret_cast<void*>(a), &v, n); }
  [[gnu::always_inline]] static unsigned __int128 rd128(uint64_t a) {
    unsigned __int128 v;
    __builtin_memcpy(&v, reinterpret_cast<const void*>(a), sizeof v);
    return v;
  }
  [[gnu::always_inline]] static void wr128(uint64_t a, unsigned __int128 v) { __builtin_memcpy(reinterpret_cast<void*>(a), &v, sizeof v); }
#else
  uint64_t rd(uint64_t a, unsigned n) const { return state.mem.rd(a, n); }
  void wr(uint64_t a, uint64_t v, unsigned n) { state.mem.wr(a, v, n); }
  unsigned __int128 rd128(uint64_t a) const { return state.rd128(a); }
  void wr128(uint64_t a, unsigned __int128 v) { state.wr128(a, v); }
#endif
  [[gnu::always_inline]] float rdf(uint64_t a) const { return f32(uint32_t(rd(a, 4))); }
  [[gnu::always_inline]] void wrf(uint64_t a, float f) { wr(a, bits(f), 4); }
  [[gnu::always_inline]] double rdd(uint64_t a) const { return f64(rd(a, 8)); }
  [[gnu::always_inline]] void wrd(uint64_t a, double d) { wr(a, __builtin_bit_cast(uint64_t, d), 8); }
  [[gnu::always_inline]] void wrv(uint64_t a, __m128i value) { wr128(a, (unsigned __int128)value); }
  // The string instructions' helpers keep PesMem's order of single bytes, which shows where the ranges overlap.
  void fill(uint64_t a, uint8_t c, uint64_t n) { state.mem.wfill(a, c, n); }
  void copy(uint64_t dst, uint64_t src, uint64_t n, bool down = false) { state.mem.wcopy(dst, src, n, down); }
  [[gnu::always_inline]] void push(uint64_t v) {
    gpr[4] -= 8;
    wr(gpr[4], v, 8);
  }
  [[gnu::always_inline]] uint64_t pop() {
    const uint64_t v = rd(gpr[4], 8);
    gpr[4] += 8;
    return v;
  }
};
