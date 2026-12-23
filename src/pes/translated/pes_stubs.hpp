// Stub models for out-of-set PES callees (mirrors tools/dev/translate/stubs.py).
// Each model is the callee's observable effect on its caller.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

#include "pes_state.hpp"

// sqrt_xmm0: xmm0 = sqrtf(xmm0). IEEE-754 sqrt is correctly rounded, so
// std::sqrt(float) gives the same bits as sqrtss. Negative input yields the
// x86 default NaN (sign set), which the caller's float compare observes.
static inline float pes_model_sqrtf(float x) { return std::sqrt(x); }

// logf_xmm0 / powf_xmm0: xmm0 = logf(xmm0) / powf(xmm0, xmm1), the host C library. Every special value (zero,
// negative, NaN, infinity, denormal arguments; exact powers; overflow and underflow) returns the bits the PES-loaded
// ucrtbase returns (tools/dev/translate/test_libm_models.py, run against the snapshot's ucrtbase code).
// ponytail: an ordinary argument can differ from ucrtbase by one ulp (test_libm_models.py's fixed sample: 28 of 8,013
// logf inputs, 10 of 6,551 powf inputs, among them powf results next to the smallest denormal that ucrtbase rounds to
// 0). The removal is ucrtbase's own double-precision algorithm and tables, read from the user's ucrtbase module.
static inline float pes_model_logf(float x) { return std::log(x); }
static inline float pes_model_powf(float x, float y) { return std::pow(x, y); }

// isnan_xmm0: rax = ucrtbase's _isnan(double xmm0): 1 when the magnitude bits exceed the infinity's, else 0 (exact; the
// export's own integer test). floorf_xmm0: xmm0 = floorf(xmm0), exact in every libm.
static inline uint64_t pes_model_isnan(double x) {
  uint64_t b;
  std::memcpy(&b, &x, 8);
  return (b & 0x7FFFFFFFFFFFFFFFULL) > 0x7FF0000000000000ULL ? 1 : 0;
}
static inline float pes_model_floorf(float x) { return std::floor(x); }

// sinf / cosf / tanf / asinf / atan2f (xmm0, xmm1 for atan2f): the host C library, reached through the thunks 0x1415A1792 /
// 0x1415A178C / 0x1415A17D4 / 0x1415A179E / 0x1415A17A4.
// ponytail: an ordinary argument can differ from ucrtbase's bits by one ulp: against Microsoft's ucrtbase, over a million arguments
// each, sinf 1.4%, cosf 1.2%, acosf 2.0%, asinf 6.5%, tanf 0.02%, atanf and atan2f under 0.001%. Wine's ucrtbase, which the captures
// ran, agrees with Microsoft's on sinf and cosf (under 0.001%) and not on tanf (14%), atanf (4%) and atan2f (16%). The removal is
// Microsoft's algorithm; every record that reaches a thunk is then proven again. Special values follow C99 Annex F.
static inline float pes_model_sinf(float x) { return std::sin(x); }
static inline float pes_model_cosf(float x) { return std::cos(x); }
static inline float pes_model_tanf(float x) { return std::tan(x); }
static inline float pes_model_asinf(float x) { return std::asin(x); }
static inline float pes_model_atanf(float x) { return std::atan(x); }
static inline float pes_model_acosf(float x) { return std::acos(x); }
static inline float pes_model_atan2f(float y, float x) { return std::atan2(y, x); }

// vsprintf_s: ucrtbase's __stdio_common_vsprintf_s, the import model of tools/dev/translate/vsprintf_model.s register for register
// where the caller can see it: the character count in rax, the output with its NUL, the stack bytes the model's pushes leave
// (rbx, rsi, rdi, then each number's digits, least significant first, 8 bytes each) and the scratch registers it leaves
// (rcx, rdx, r8 = the last writable byte, r9, r10 = the buffer, r11 = the va_list cursor: callers spill them, and snapdiff
// compares every written byte; flags are not mirrored). Win64: rdx = buffer, r8 = count, r9 = format, [rsp + 0x30] at the
// model's entry = the va_list (a pointer to 8-byte argument slots). Anything the model does not support is a trap, as its
// int3 is.
static inline void pes_model_stdio_format(PesState& s, uint64_t fmt, uint64_t va_slot, uint64_t r9_entry) {
  const uint64_t rsp0 = s.gpr[4];  // the model's entry rsp: [rsp] is the return address
  s.wr(rsp0 - 8, s.gpr[3], 8);
  s.wr(rsp0 - 16, s.gpr[6], 8);
  s.wr(rsp0 - 24, s.gpr[7], 8);
  const uint64_t buf = s.gpr[2], count = s.gpr[8];
  uint64_t va = s.rd(va_slot, 8), out = buf;
  uint64_t rcx = s.gpr[1], rdx = buf, r9 = r9_entry;  // the model's scratch registers, tracked where it writes them
  if (count == 0) __builtin_trap();
  const uint64_t last = buf + count - 1;
  auto put = [&](uint8_t c) {
    if (out >= last) __builtin_trap();
    s.wr(out++, c, 1);
  };
  auto next = [&]() { return (uint8_t)s.rd(fmt++, 1); };
  for (uint8_t c = next(); c != 0; c = next()) {
    if (c != '%') {
      put(c);
      continue;
    }
    uint32_t flags = 0;  // the model's ebx: bit 8 = the zero flag, the low byte = the width
    c = next();
    if (c == '%') {
      put('%');
      continue;
    }
    if (c == '0') {
      flags = 0x100;
      c = next();
    }
    for (;; c = next()) {  // wloop: ecx = c - '0'; a digit makes edx the new width
      rcx = (uint32_t)(c - '0');
      if (rcx > 9) break;
      rdx = (uint32_t)((flags & 0xFF) * 10 + rcx);
      flags = (flags & 0x100) | (uint32_t)rdx;
    }
    bool wide = false;  // %lld, %I64d: a 64-bit argument
    if (c == 'l' || c == 'I') {
      if (c == 'l' ? next() != 'l' : next() != '6' || next() != '4') __builtin_trap();
      wide = true;
      c = next();
    }
    if (c == 's') {
      if (wide || (flags & 0xFF)) __builtin_trap();
      uint64_t p = s.rd(va, 8);
      va += 8;
      if (p == 0) __builtin_trap();
      for (uint8_t ch; (ch = (uint8_t)s.rd(p, 1)) != 0; ++p) put(ch);
      r9 = p;
      continue;
    }
    if (c != 'd' && c != 'i' && c != 'u' && c != 'x') __builtin_trap();
    const bool is_signed = c == 'd' || c == 'i';
    uint64_t v = s.rd(va, wide ? 8 : 4);
    if (is_signed && !wide) v = (uint64_t)(int64_t)(int32_t)v;
    va += 8;
    if (is_signed && (int64_t)v < 0) {
      put('-');
      v = 0 - v;
      if (flags & 0xFF) {
        if (!(flags & 0x100)) __builtin_trap();
        --flags;
      }
    }
    const uint32_t base = c == 'x' ? 16 : 10;
    r9 = base;
    uint32_t n = 0;
    uint64_t sp = rsp0 - 24;
    do {
      uint32_t d = (uint32_t)(v % base);
      v /= base;
      sp -= 8;
      rdx = d < 10 ? d + '0' : d + 'a' - 10;
      s.wr(sp, rdx, 8);
      ++n;
    } while (v != 0);
    const uint32_t pad = (flags & 0xFF) > n ? (flags & 0xFF) - n : 0;
    if (pad != 0) rdx = flags & 0x100 ? '0' : ' ';  // mov dl, pad char: the low byte only; the rest of rdx is zero
    for (uint32_t k = pad; k != 0; --k) put(flags & 0x100 ? '0' : ' ');
    for (; n != 0; --n, sp += 8) put((uint8_t)s.rd(sp, 8));
    rcx = 0;  // ecx counted the digits down to zero
  }
  s.wr(out, 0, 1);
  s.gpr[0] = out - buf;
  s.gpr[1] = rcx; s.gpr[2] = rdx; s.gpr[8] = last; s.gpr[9] = r9; s.gpr[10] = buf; s.gpr[11] = va;
}

// vsprintf_s(options, buf, count, fmt, locale, args): the format is r9, the va_list is the sixth argument ([rsp+0x30] at entry).
static inline void pes_model_vsprintf_s(PesState& s) {
  const uint64_t rsp0 = s.gpr[4];
  pes_model_stdio_format(s, s.gpr[9], rsp0 + 0x30, s.gpr[9]);
}

// vsnprintf_s(options, buf, size, count, fmt, locale, args): the format is the fifth argument ([rsp+0x28] at entry), the
// va_list the seventh ([rsp+0x38]); r9 holds count (the _TRUNCATE -1 in the recorded call) and is the model's initial r9.
static inline void pes_model_vsnprintf_s(PesState& s) {
  const uint64_t rsp0 = s.gpr[4];
  pes_model_stdio_format(s, s.rd(rsp0 + 0x28, 8), rsp0 + 0x38, s.gpr[9]);
}

// strncmp(s1 = rcx, s2 = rdx, n = r8): the import model of import_stubs.json (strncmp_model.s) register for register: rax =
// s1 - s2 for the first bytes that differ (unsigned), else 0; rcx and rdx advance over the bytes that agree, r8 is the count
// left, r9 the last byte of s2 read (zero-extended). A count of 0 leaves r9 as it was.
static inline void pes_model_strncmp(PesState& s) {
  uint64_t rcx = s.gpr[1], rdx = s.gpr[2], r8 = s.gpr[8], r9 = s.gpr[9];
  uint32_t eax = 0;
  bool differ = false;
  if (r8 != 0) {
    for (;;) {
      eax = (uint32_t)s.rd(rcx, 1);
      r9 = (uint32_t)s.rd(rdx, 1);
      if (eax != (uint32_t)r9) {
        eax = eax - (uint32_t)r9;
        differ = true;
        break;
      }
      if (eax == 0) break;
      ++rcx;
      ++rdx;
      if (--r8 == 0) break;
    }
  }
  if (!differ) eax = 0;
  s.gpr[0] = eax;
  s.gpr[1] = rcx;
  s.gpr[2] = rdx;
  s.gpr[8] = r8;
  s.gpr[9] = r9;
}

// strlen(s = rcx): the import model of import_stubs.json (strlen_model.s) register for register: rax = the count of bytes before
// the NUL; rcx unchanged, nothing written.
static inline void pes_model_strlen(PesState& s) {
  uint64_t n = 0;
  while (s.rd(s.gpr[1] + n, 1) != 0) ++n;
  s.gpr[0] = n;
}

// toupper(c = ecx): the import model of import_stubs.json (toupper_model.s) register for register: rax = c - 0x20 for c in
// 'a'..'z', else c (zero-extended, as the 32-bit result); rdx = c - 'a' (the range test's scratch, zero-extended).
static inline void pes_model_toupper(PesState& s) {
  const uint32_t c = (uint32_t)s.gpr[1];
  const uint32_t d = c - 0x61u;
  s.gpr[2] = d;
  s.gpr[0] = d <= 25u ? (uint64_t)(c - 0x20u) : (uint64_t)c;
}

// memcmp: VCRUNTIME140.dll!memcmp, the import model of import_stubs.json (code_hex) register for register where a caller can
// see it: rax = -1, 0 or 1, and the scratch registers the code leaves (rcx advanced to the differing byte or qword, or the
// byte-swapped differing qword of b; rdx = b - a; r8 = the bytes left; r9 = the block counter). A caller spills these (the
// registry find's stack frame holds them), and snapdiff compares every written byte. Flags are not mirrored (no caller reads
// them after a call). No memory write.
static inline void pes_model_memcmp(PesState& s) {
  uint64_t a = s.gpr[1], n = s.gpr[8], r9 = s.gpr[9];
  const uint64_t d = s.gpr[2] - s.gpr[1];
  auto by = [&](uint64_t p) { return (uint8_t)s.rd(p, 1); };
  auto qw = [&](uint64_t p) { return s.rd(p, 8); };
  auto fin = [&](int32_t res, uint64_t rcx) {
    s.gpr[0] = (uint32_t)res; s.gpr[1] = rcx; s.gpr[2] = d; s.gpr[8] = n; s.gpr[9] = r9;
  };
  auto byte_diff = [&]() { fin(by(a) < by(a + d) ? -1 : 1, a); };
  auto qword_diff = [&](uint64_t off) {
    a += off;
    const uint64_t x = __builtin_bswap64(qw(a)), y = __builtin_bswap64(qw(a + d));
    fin(x < y ? -1 : 1, y);
  };
  if (n >= 8) {
    if ((a & 7) != 0) {
      do {
        if (by(a) != by(a + d)) { byte_diff(); return; }
        ++a; --n;
      } while ((a & 7) != 0);
    }
    r9 = n >> 3;
    if (r9 != 0) {
      r9 >>= 2;
      if (r9 != 0) {
        do {
          for (uint64_t k = 0; k < 4; ++k)
            if (qw(a + 8 * k) != qw(a + d + 8 * k)) { qword_diff(8 * k); return; }
          a += 0x20; --r9;
        } while (r9 != 0);
        n &= 0x1F;
      }
      r9 = n >> 3;
      if (r9 != 0) {
        do {
          if (qw(a) != qw(a + d)) { qword_diff(0); return; }
          a += 8; --r9;
        } while (r9 != 0);
        n &= 7;
      }
    }
  }
  for (; n != 0; ++a, --n)
    if (by(a) != by(a + d)) { byte_diff(); return; }
  fin(0, a);
}

// GF services (stubs.json kind "gf-service"): a direct call to one of PES's file-system API functions (the CRI Fs layer under the file
// handle's reader FUN_1414A9280) runs GF's implementation (pes_native.cpp) over the same registers and stack, in place of the call.
void pes_service_fs_stat(PesState& s);
void pes_service_fs_op_create(PesState& s);
void pes_service_fs_op_callback(PesState& s);
void pes_service_fs_op_read(PesState& s);
void pes_service_fs_op_status(PesState& s);
void pes_service_fs_op_destroy(PesState& s);
// The anime singleton's creation (stubs.json gf-service 0x141AEB7C0; pes_native.cpp): GF builds the object by meaning.
void pes_service_anime_singleton(PesState& s);
// Stand-ins for the packer's virtualized functions 0x143E98DA0 (a pool's set-max-size) and 0x143DFA780 (lua_atpanic): stubs.json gf-service.
void pes_service_packer_pool_set_max(PesState& s);
void pes_service_packer_lua_atpanic(PesState& s);
void pes_service_packer_lua_setallocf(PesState& s);  // 0x143DFCCE0
void pes_service_packer_array_ctor_a(PesState& s);   // 0x1444CE440: 16 objects at the array in rcx
void pes_service_packer_array_ctor_b(PesState& s);   // 0x1444C7960: 20 objects at the array in rcx
// 0x141957C60: no graphics device, the allocation fails (rax = 0). Inline: the proof builds (snapdiff, prove_bounded) link no pes_native.cpp, and the GF side uses this same definition.
inline void pes_service_gfx_device_alloc(PesState& s) { s.gpr[0] = 0; }
// The same call from the five places that write into the answer whatever it is (stubs.json "blocks"): a block in the OS arena's first page,
// past its next-address word and below its first chunk. Nothing reads it.
inline constexpr uint64_t kPesGfxBlockVa = 0x3000001000ULL;
inline void pes_service_gfx_device_block(PesState& s) { s.gpr[0] = kPesGfxBlockVa; }
