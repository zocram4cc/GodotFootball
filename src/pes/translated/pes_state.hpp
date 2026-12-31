// PesState: the machine the committed translated functions run on.
// Mirrors tools/dev/diffharness/run.py: flat memory (image baked at VAs +
// caller regions), 16 GPRs, 16 XMM as u128, x86 flags. Bit-exact by
// construction: integer ops are width-tagged, float ops are SSE-semantic,
// comparisons set flags like COMISS/UCOMISS (NaN -> ZF=PF=CF=1).
#pragma once
#include <cpuid.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <algorithm>
#include <emmintrin.h>
#include <unistd.h>
#include <utility>

// One SSE instruction on its operands' values (xlate.py emit_sse). The CPU computes the result, so NaN payloads, the RCPPS and
// RSQRTPS approximations and the rounding are the ones PES gets on this machine, which a C++ expression does not promise.
// _K: an immediate alone; _I: a source and an immediate; _G, _GI: the result in a general register; _XG, _XGI: the source in one.
#define PES_SSE(op, d, src) __extension__({ __m128i _x = (d); __asm__(op " %1, %0" : "+x"(_x) : "x"(src)); _x; })
#define PES_SSE_K(op, d, imm) __extension__({ __m128i _x = (d); __asm__(op " %1, %0" : "+x"(_x) : "i"(imm)); _x; })
#define PES_SSE_I(op, d, src, imm) __extension__({ __m128i _x = (d); __asm__(op " %2, %1, %0" : "+x"(_x) : "x"(src), "i"(imm)); _x; })
#define PES_SSE_G(type, op, src) __extension__({ type _g; __asm__(op " %1, %0" : "=r"(_g) : "x"(src)); _g; })
#define PES_SSE_GI(type, op, src, imm) __extension__({ type _g; __asm__(op " %2, %1, %0" : "=r"(_g) : "x"(src), "i"(imm)); _g; })
#define PES_SSE_XG(op, d, src) __extension__({ __m128i _x = (d); __asm__(op " %1, %0" : "+x"(_x) : "r"(src)); _x; })
#define PES_SSE_XGI(op, d, src, imm) __extension__({ __m128i _x = (d); __asm__(op " %2, %1, %0" : "+x"(_x) : "r"(src), "i"(imm)); _x; })

// Snapshot pages for the diff main's snapshot mode. A run is a readable VA range of the snapshot
// with its file offset in mem.bin (maps.txt). A page is copied in 256 KiB blocks on first touch;
// reset() drops the blocks, so every case starts from pristine snapshot memory and the process
// never maps the whole snapshot. Holes and unmapped addresses have no block (at() returns null).
struct SnapView {
  struct Run { uint64_t va, size, off; };
  struct Block { uint64_t va; std::vector<uint8_t> bytes; };
  static constexpr uint64_t kBlock = 0x40000;
  int fd = -1;
  std::vector<Run> runs;              // sorted by va
  mutable std::vector<Block> blocks;  // sorted by va, disjoint
  mutable std::vector<Block> over;  // the call's delta pages (4 KiB each, sorted by va): set per call, read before the runs
  uint8_t* at(uint64_t addr) const {
    uint64_t pg = addr & ~uint64_t(0xFFF);
    auto ob = std::lower_bound(over.begin(), over.end(), pg, [](const Block& b, uint64_t a) { return b.va < a; });
    if (ob != over.end() && ob->va == pg) return ob->bytes.data() + (addr - pg);
    auto by_va = [](uint64_t a, const Block& b) { return a < b.va; };
    auto it = std::upper_bound(blocks.begin(), blocks.end(), addr, by_va);
    if (it != blocks.begin()) {
      --it;
      if (addr < it->va + it->bytes.size()) return it->bytes.data() + (addr - it->va);
    }
    auto r = std::upper_bound(runs.begin(), runs.end(), addr,
                              [](uint64_t a, const Run& x) { return a < x.va; });
    if (r == runs.begin()) return nullptr;
    --r;
    if (addr >= r->va + r->size) return nullptr;
    uint64_t lo = std::max(r->va, addr & ~(kBlock - 1));
    uint64_t hi = std::min(r->va + r->size, lo + kBlock);
    Block nb{lo, std::vector<uint8_t>(hi - lo)};
#ifdef _WIN32
    if (_lseeki64(fd, (int64_t)(r->off + (lo - r->va)), SEEK_SET) < 0 || read(fd, nb.bytes.data(), (unsigned)(hi - lo)) != (int)(hi - lo))
      return nullptr;
#else
    if (pread(fd, nb.bytes.data(), hi - lo, (off_t)(r->off + (lo - r->va))) != (ssize_t)(hi - lo))
      return nullptr;
#endif
    auto pos = std::upper_bound(blocks.begin(), blocks.end(), lo, by_va);
    pos = blocks.insert(pos, std::move(nb));
    return pos->bytes.data() + (addr - lo);
  }
  void reset() const { blocks.clear(); }
};

struct PesMem {
  // Image bytes baked at build time: sorted (va, bytes) runs.
  struct Run { uint64_t va; std::vector<uint8_t> bytes; };
  std::vector<Run> img;
  // Writable scratch: sorted (base, bytes) regions (harness regions).
  struct Seg { uint64_t base; std::vector<uint8_t> bytes; };
  std::vector<Seg> segs;
  // READ_LOG: every address rd() served, appended in order (a read-log diff between PES's own replay and GF's window
  // run; tests). Mutable: rd() is const and the log is diagnostic.
  mutable std::vector<std::pair<uint64_t, unsigned>>* readLog = nullptr;
  // Whole-file flat image view (run.py maps a flat dump: file offset = VA -
  // flat_base). A private copy-on-write mapping in the diff main, so writes
  // persist across cases as in the harness. Null means no image view.
  uint8_t* flat = nullptr;
  uint64_t flat_base = 0, flat_size = 0;
  // Snapshot mode (the diff main's snapshot replay): memory is the snapshot's pages (SnapView); null
  // otherwise. The write log (the diff main) records every byte a store writes, in order; null otherwise.
  SnapView* snap = nullptr;
  std::vector<std::pair<uint64_t, uint8_t>>* wlog = nullptr;
  // With the write log on, what each store is about to overwrite, a byte for every entry of the log (the check build puts it back). Not a
  // field: the layer's units hold PesState's layout.
  static inline std::vector<uint8_t>* wold = nullptr;
  void keep_old(const uint8_t* now, uint64_t n) {
    if (wlog && wold) wold->insert(wold->end(), now, now + n);
  }
  void log_bytes(uint64_t addr, uint64_t v, unsigned n) {
    if (wlog)
      for (unsigned i = 0; i < n; ++i) wlog->push_back({addr + i, (uint8_t)(v >> (8 * i))});
  }
  // A host window onto GF's own memory (no copy): translated code addresses [base, base + size) by VA and
  // reads or writes the bytes in place. `ro` is read-only (writes are dropped); `rw` is writable.
  struct Window { uint64_t base = 0, size = 0; const uint8_t* ro = nullptr; uint8_t* rw = nullptr; };
  Window window;
  bool window_hit(uint64_t addr, unsigned n) const {
    return (window.ro || window.rw) && window.base <= addr && addr + n <= window.base + window.size;
  }
  // GF-owned runtime services the translated code addresses by VA (the native heap's allocator table page and arena,
  // pes_native.hpp). They win over every other source, the snapshot included, so a snapshot replay can run on GF's heap.
  std::vector<Window> services;
  uint8_t* service_at(uint64_t addr, unsigned n) const {
    for (const Window& w : services)
      if (w.rw && w.base <= addr && addr + n <= w.base + w.size) return w.rw + (addr - w.base);
    return nullptr;
  }
  const uint8_t* find(uint64_t addr, unsigned n) const {
    if (uint8_t* p = service_at(addr, n)) return p;
    if (window_hit(addr, n)) return (window.rw ? window.rw : window.ro) + (addr - window.base);
    for (const auto& r : img) {
      if (r.va <= addr && addr + n <= r.va + r.bytes.size())
        return r.bytes.data() + (addr - r.va);
    }
    for (const auto& s : segs) {
      if (s.base <= addr && addr + n <= s.base + s.bytes.size())
        return s.bytes.data() + (addr - s.base);
    }
    if (flat && flat_base <= addr && addr + n <= flat_base + flat_size)
      return flat + (addr - flat_base);
    return nullptr;
  }
  // The host bytes of [addr, addr + n) when one region answers every one of them, else null: find() alone skips a region that holds
  // only a part of the range.
  const uint8_t* ReadRun(uint64_t addr, uint64_t n) const {
    if (snap) return nullptr;
    const auto touches = [&](uint64_t base, uint64_t size) { return base < addr + n && addr < base + size; };
    const auto run = [&](uint64_t base, uint64_t size, const uint8_t* host) {
      return base <= addr && addr + n <= base + size ? host + (addr - base) : nullptr;
    };
    for (const Window& w : services)
      if (w.rw && touches(w.base, w.size)) return run(w.base, w.size, w.rw);
    if ((window.ro || window.rw) && touches(window.base, window.size)) return run(window.base, window.size, window.rw ? window.rw : window.ro);
    for (const auto& r : img)
      if (touches(r.va, r.bytes.size())) return run(r.va, r.bytes.size(), r.bytes.data());
    for (const auto& s : segs)
      if (touches(s.base, s.bytes.size())) return run(s.base, s.bytes.size(), s.bytes.data());
    return flat && touches(flat_base, flat_size) ? run(flat_base, flat_size, flat) : nullptr;
  }
  uint8_t* wfind(uint64_t addr, unsigned n) {
    if (uint8_t* p = service_at(addr, n)) return p;
    if (window_hit(addr, n)) return window.rw ? window.rw + (addr - window.base) : nullptr;
    for (auto& s : segs) {
      if (s.base <= addr && addr + n <= s.base + s.bytes.size())
        return s.bytes.data() + (addr - s.base);
    }
    if (flat && flat_base <= addr && addr + n <= flat_base + flat_size)
      return flat + (addr - flat_base);
    return nullptr;
  }
  // The host pointer wfind(addr, 1) answers, and how many bytes from addr it holds: the same region up to the next region start above
  // addr (every region's start is a boundary, so no byte in the span would resolve to another region). Null: no region takes a write at
  // addr, and the span's bytes take none either. `len` is at least 1 (the span is never empty).
  uint8_t* WriteSpan(uint64_t addr, uint64_t& len) {
    uint64_t next = ~0ULL;   // the first region start above addr
    uint64_t own = ~0ULL;    // the end of the region wfind picks for addr
    uint8_t* hit = nullptr;
    bool picked = false;
    const auto boundary = [&](uint64_t base) { if (base > addr && base < next) next = base; };
    for (const Window& w : services) {
      boundary(w.base);
      if (!picked && w.rw && w.base <= addr && addr < w.base + w.size) {
        picked = true; hit = w.rw + (addr - w.base); own = w.base + w.size;
      }
    }
    boundary(window.base);
    if (window.ro || window.rw) {
      if (!picked && window_hit(addr, 1)) {
        picked = true; hit = window.rw ? window.rw + (addr - window.base) : nullptr; own = window.base + window.size;
      }
    }
    for (auto& s : segs) {
      boundary(s.base);
      if (!picked && s.base <= addr && addr < s.base + s.bytes.size()) {
        picked = true; hit = s.bytes.data() + (addr - s.base); own = s.base + s.bytes.size();
      }
    }
    if (flat) {
      boundary(flat_base);
      if (!picked && flat_base <= addr && addr < flat_base + flat_size) {
        picked = true; hit = flat + (addr - flat_base); own = flat_base + flat_size;
      }
    }
    len = std::min(own, next) - addr;
    return hit;
  }
  // n one-byte writes of the low byte of c from addr (the translated memset): one region lookup per span, not per byte. Each written byte
  // logs exactly as wr(addr + i, c, 1) does (wlog), and a byte no region takes is dropped, as wr drops it. The snapshot mode keeps the
  // per-byte path, which walks the snapshot's pages.
  void wfill(uint64_t addr, uint8_t c, uint64_t n) {
    if (snap) {
      for (uint64_t i = 0; i < n; ++i) wr(addr + i, c, 1);
      return;
    }
    while (n > 0) {
      uint64_t len = 0;
      uint8_t* p = WriteSpan(addr, len);
      const uint64_t k = std::min(len, n);
      if (p) {
        keep_old(p, k);
        std::memset(p, c, k);
        if (wlog)
          for (uint64_t i = 0; i < k; ++i) wlog->push_back({addr + i, c});
      } else if (miss) {
        miss(addr, static_cast<unsigned>(k), true, __builtin_return_address(0));
      }
      addr += k;
      n -= k;
    }
  }
  // An access no region holds: a read returns zero and a write is dropped. PES's own memory has no such hole, so each one is a piece of
  // state GF has not built. Null: silent. Set: called with the address, the width, the direction and the return address into the code
  // that made the access. A GF_PES_SURVEY run lists them (pes_survey.hpp); tests log them (tests/pes_engine_fixture.hpp).
  static inline void (*miss)(uint64_t addr, unsigned n, bool write, const void* site) = nullptr;

  // Remembered spans, one per slot of the address's MiB: a call's accesses find their region with one compare. Every region a write may
  // reach is remembered (a service, a writable window, a segment, the flat image): its host bytes do not move while the state lives, so
  // a segment's vector is never resized once a call has used it. A region added on top of a span already used needs Forget().
  static constexpr unsigned kWidestAccess = 16;
  static constexpr unsigned kSpanSlots = 16;
  struct Span { uint64_t lo = 0, n = 0; uint8_t* host = nullptr; };  // n: the starts from which the widest access still fits
  mutable Span spans[kSpanSlots];
  static unsigned SpanSlot(uint64_t addr) { return ((addr >> 20) ^ (addr >> 32)) % kSpanSlots; }
  uint8_t* Near(uint64_t addr) const {
    const Span& p = spans[SpanSlot(addr)];
    const uint64_t at = addr - p.lo;
    return at < p.n ? p.host + at : nullptr;
  }
  void Forget() { for (Span& p : spans) p = {}; }
  // Remembers the region that answers addr, cut to the addresses no region before it in the lookup order holds.
  void Remember(uint64_t addr) const {
    if (snap) return;
    uint64_t lo = 0, hi = ~0ULL;
    const auto keep = [&](uint64_t base, uint64_t size, uint8_t* host) {
      lo = std::max(lo, base);
      hi = std::min(hi, base + size);
      if (hi - lo >= kWidestAccess) spans[SpanSlot(addr)] = {lo, hi - lo - (kWidestAccess - 1), host + (lo - base)};
    };
    const auto cut = [&](uint64_t base, uint64_t size) {  // false: this region holds addr itself
      if (base > addr) hi = std::min(hi, base);
      else if (base + size <= addr) lo = std::max(lo, base + size);
      else return false;
      return true;
    };
    for (const Window& w : services) {
      if (!w.rw) continue;
      if (!cut(w.base, w.size)) return keep(w.base, w.size, w.rw);
    }
    if ((window.ro || window.rw) && !cut(window.base, window.size)) {
      if (window.rw) keep(window.base, window.size, window.rw);
      return;
    }
    for (const auto& r : img)
      if (!cut(r.va, r.bytes.size())) return;  // read-only: a write there goes to the region below
    for (const Seg& s : segs)
      if (!cut(s.base, s.bytes.size())) return keep(s.base, s.bytes.size(), const_cast<uint8_t*>(s.bytes.data()));
    if (flat && flat_base <= addr && addr - flat_base < flat_size) keep(flat_base, flat_size, flat);
  }

  // n one-byte copies (the translated memcpy and memmove), lowest address first, or highest first when `down`. One block when both sides
  // lie in a remembered region and the order cannot show; else byte by byte.
  void wcopy(uint64_t dst, uint64_t src, uint64_t n, bool down) {
    const bool overtakes = dst > src && dst - src < n;  // an upward copy would read bytes it has written
    if (n > 0 && overtakes == down && !wlog && !readLog && !snap) {
      const auto run = [&](uint64_t addr) -> uint8_t* {
        if (!Near(addr) && find(addr, 1)) Remember(addr);
        const Span& p = spans[SpanSlot(addr)];
        const uint64_t at = addr - p.lo;
        return at < p.n && n <= p.n - at ? p.host + at : nullptr;
      };
      uint8_t* to = run(dst);
      const uint8_t* from = run(src);
      if (to && from) {
        std::memmove(to, from, n);
        return;
      }
    }
    if (down)
      for (uint64_t i = n; i-- > 0;) wr(dst + i, rd(src + i, 1), 1);
    else
      for (uint64_t i = 0; i < n; ++i) wr(dst + i, rd(src + i, 1), 1);
  }

  // One function per width, called and not inlined: the check in line at each of the layer's 362,000 accesses made the layer
  // 71 MB (42 MB before) and its build 518 s of CPU (210 s before). `site` is the access's return address, for a miss.
  template <unsigned N>
  [[gnu::noinline]] uint64_t Read(uint64_t addr) const {
    if (const uint8_t* p = Near(addr); p && !readLog) [[likely]] {
      uint64_t v = 0;
      std::memcpy(&v, p, N);
      return v;
    }
    return ReadAnywhere(addr, N, __builtin_return_address(0));
  }
  template <unsigned N>
  [[gnu::noinline]] void Write(uint64_t addr, uint64_t v) {
    if (uint8_t* p = Near(addr); p && !wlog) [[likely]] {
      std::memcpy(p, &v, N);
      return;
    }
    WriteAnywhere(addr, v, N, __builtin_return_address(0));
  }
  [[gnu::always_inline]] uint64_t rd(uint64_t addr, unsigned n) const {
    return n == 8 ? Read<8>(addr) : n == 4 ? Read<4>(addr) : n == 1 ? Read<1>(addr) : n == 2 ? Read<2>(addr) : ReadAnywhere(addr, n, Here());
  }
  [[gnu::always_inline]] void wr(uint64_t addr, uint64_t v, unsigned n) {
    n == 8 ? Write<8>(addr, v) : n == 4 ? Write<4>(addr, v) : n == 1 ? Write<1>(addr, v) : n == 2 ? Write<2>(addr, v) : WriteAnywhere(addr, v, n, Here());
  }
  [[gnu::noinline]] static const void* Here() { return __builtin_return_address(0); }
  [[gnu::noinline]] uint64_t ReadAnywhere(uint64_t addr, unsigned n, const void* site) const {
    if (readLog) readLog->push_back({addr, n});
    if (const uint8_t* p = service_at(addr, n)) {
      Remember(addr);
      uint64_t v = 0;
      std::memcpy(&v, p, n);
      return v;
    }
    if (snap) {
      uint64_t v = 0;
      for (unsigned i = 0; i < n; ++i)
        if (const uint8_t* b = snap->at(addr + i)) v |= (uint64_t)*b << (8 * i);
      return v;
    }
    const uint8_t* p = find(addr, n);
    uint64_t v = 0;
    if (p) {
      std::memcpy(&v, p, n);
      Remember(addr);
    } else if (miss) {
      miss(addr, n, false, site);
    }
    return v;
  }
  [[gnu::noinline]] void WriteAnywhere(uint64_t addr, uint64_t v, unsigned n, const void* site) {
    if (uint8_t* p = service_at(addr, n)) {
      Remember(addr);
      keep_old(p, n);
      std::memcpy(p, &v, n);
      log_bytes(addr, v, n);
      return;
    }
    if (snap) {
      for (unsigned i = 0; i < n; ++i)
        if (uint8_t* b = snap->at(addr + i)) {
          keep_old(b, 1);
          *b = (uint8_t)(v >> (8 * i));
          log_bytes(addr + i, v >> (8 * i), 1);
        }
      return;
    }
    if (uint8_t* p = wfind(addr, n)) {
      keep_old(p, n);
      std::memcpy(p, &v, n);
      log_bytes(addr, v, n);
      Remember(addr);
    } else if (miss) {
      miss(addr, n, true, site);
    }
  }
  float rdf(uint64_t addr) const {
    uint32_t b = (uint32_t)rd(addr, 4);
    float f;
    std::memcpy(&f, &b, 4);
    return f;
  }
  void wrf(uint64_t addr, float f) {
    uint32_t b;
    std::memcpy(&b, &f, 4);
    wr(addr, b, 4);
  }
  double rdd(uint64_t addr) const {
    uint64_t u = rd(addr, 8);
    double d;
    std::memcpy(&d, &u, 8);
    return d;
  }
  void wrd(uint64_t addr, double d) {
    uint64_t u;
    std::memcpy(&u, &d, 8);
    wr(addr, u, 8);
  }
};

// Read n bytes at offset off of a baked read-only image window of len bytes (build-time bytes of PES's image). A read outside the
// window is a translator defect (the window was sized short of the access), never a value: it aborts naming the table's address,
// the offset, the length and the width. (Round 4: 1403AE220 read 0 this way before its window was sized by its guard.)
static inline uint64_t ro_rd(const uint8_t* t, uint64_t len, uint64_t off, unsigned n) {
  if (!(off <= len && n <= len - off)) {
    std::fprintf(stderr, "PES_RO_OUT_OF_WINDOW: table at %p (%llu bytes): read of %u bytes at offset %llu\n", (const void*)t,
                 (unsigned long long)len, n, (unsigned long long)off);
    std::abort();
  }
  uint64_t v = 0;
  std::memcpy(&v, t + off, n);
  return v;
}

// The registers and flags, and what reads or writes them alone: PesState keeps them for the whole machine, PesRegs (pes_regs.hpp)
// keeps a function's own.
struct PesCpu {
  uint64_t gpr[16] = {};
  // XMM as raw u128: u64[2]; lane views reinterpreted per op.
  uint64_t xmm[16][2] = {};
  bool zf = false, pf = false, cf = false, sf = false, of = false;
  __m128i v(int x) const { return _mm_loadu_si128((const __m128i*)xmm[x]); }
  void setv(int x, __m128i value) { _mm_storeu_si128((__m128i*)xmm[x], value); }
  static __m128i vec(unsigned __int128 value) { return _mm_set_epi64x((long long)(value >> 64), (long long)value); }
  static __m128i vec64(uint64_t value) { return _mm_set_epi64x(0, (long long)value); }
  static __m128i vec32(uint64_t value) { return _mm_set_epi64x(0, (long long)(uint32_t)value); }
  static float f32(uint32_t b) {
    float f;
    std::memcpy(&f, &b, 4);
    return f;
  }
  static uint32_t bits(float f) {
    uint32_t b;
    std::memcpy(&b, &f, 4);
    return b;
  }
  static double f64(uint64_t u) {
    double d;
    std::memcpy(&d, &u, 8);
    return d;
  }
  float x_f32(int x) const {
    uint32_t b = (uint32_t)xmm[x][0];
    return f32(b);
  }
  void set_x_f32(int x, float f) {
    uint32_t b = bits(f);
    xmm[x][0] = (xmm[x][0] & 0xFFFFFFFF00000000ULL) | b;
  }
  double x_f64(int x) const {
    double d;
    uint64_t u = xmm[x][0];
    std::memcpy(&d, &u, 8);
    return d;
  }
  void set_x_f64(int x, double d) {
    uint64_t u;
    std::memcpy(&u, &d, 8);
    xmm[x][0] = u;
  }
  // COMISS/UCOMISS flags (exception behavior ignored; flags are identical).
  // NaN (either side) -> ZF=PF=CF=1.
  void cmp_ss(float a, float b) {
    if (__builtin_isnan(a) || __builtin_isnan(b)) {
      zf = pf = cf = true;
      sf = of = false;
      return;
    }
    zf = (a == b);
    cf = (a < b);
    pf = false;
    sf = of = false;
  }
  // COMISD/UCOMISD flags: the cmp_ss rules on doubles.
  void cmp_sd(double a, double b) {
    if (__builtin_isnan(a) || __builtin_isnan(b)) {
      zf = pf = cf = true;
      sf = of = false;
      return;
    }
    zf = (a == b);
    cf = (a < b);
    pf = false;
    sf = of = false;
  }
  // Packed 32-bit lanes of a 128-bit value: lane i is bits 32i..32i+31.
  static uint32_t lane_u32(unsigned __int128 v, int i) { return (uint32_t)(v >> (32 * i)); }
  static float lane_f32(unsigned __int128 v, int i) { return f32(lane_u32(v, i)); }
  static unsigned __int128 put_u32(unsigned __int128 v, int i, uint32_t x) {
    unsigned __int128 m = (unsigned __int128)0xFFFFFFFFu << (32 * i);
    return (v & ~m) | ((unsigned __int128)x << (32 * i));
  }
  // CVTTSD2SI: truncation; NaN or out of range gives the integer indefinite value.
  static int32_t cvtt_i32(double d) {
    if (!(d > -2147483649.0 && d < 2147483648.0)) return (int32_t)0x80000000u;
    return (int32_t)d;
  }
  // CVTPS2DQ: rounds in the current mode (MXCSR default, nearest-even); NaN or out of range gives the integer indefinite value.
  static int32_t cvt_i32(double d) {
    const double r = __builtin_nearbyint(d);
    if (!(r > -2147483649.0 && r < 2147483648.0)) return (int32_t)0x80000000u;
    return (int32_t)r;
  }
  static int64_t cvtt_i64(double d) {
    if (!(d >= -9223372036854775808.0 && d < 9223372036854775808.0)) return (int64_t)0x8000000000000000ull;
    return (int64_t)d;
  }
  [[gnu::always_inline]] bool cond(const char* cc) const;  // cc is a literal: folds to its flags
};

struct PesState : PesCpu {
  // The GS segment base (the thread environment block). gs:-relative operands read at gs_base + disp. The caller sets
  // it: the snapshot diff main from the same TEB the harness maps; the game's runtime sets the thread's TEB.
  uint64_t gs_base = 0;
  // The native allocator behind the services windows (pes_native.hpp PesHeap::Attach sets it); the dispatch table's
  // native targets (pes_native_heap_*) allocate through it. Null when no heap is attached.
  struct PesHeap* heap = nullptr;
  PesMem mem;
  // Emitted-code memory shorthands (forward to mem).
  uint64_t rd(uint64_t a, unsigned n) const { return mem.rd(a, n); }
  void wr(uint64_t a, uint64_t v, unsigned n) { mem.wr(a, v, n); }
  void fill(uint64_t a, uint8_t c, uint64_t n) { mem.wfill(a, c, n); }
  void copy(uint64_t dst, uint64_t src, uint64_t n, bool down = false) { mem.wcopy(dst, src, n, down); }
  float rdf(uint64_t a) const { return mem.rdf(a); }
  void wrf(uint64_t a, float f) { mem.wrf(a, f); }
  double rdd(uint64_t a) const { return mem.rdd(a); }
  void wrd(uint64_t a, double d) { mem.wrd(a, d); }
  // One lookup when a remembered span holds all 16 bytes; otherwise the two halves, each looked up on its own.
  [[gnu::noinline]] unsigned __int128 rd128(uint64_t a) const {
    if (const uint8_t* p = mem.Near(a); p && !mem.readLog) [[likely]] {
      unsigned __int128 v;
      std::memcpy(&v, p, sizeof v);
      return v;
    }
    const void* site = __builtin_return_address(0);
    return ((unsigned __int128)mem.ReadAnywhere(a + 8, 8, site) << 64) | mem.ReadAnywhere(a, 8, site);
  }
  [[gnu::noinline]] void wr128(uint64_t a, unsigned __int128 v) {
    if (uint8_t* p = mem.Near(a); p && !mem.wlog) [[likely]] {
      std::memcpy(p, &v, sizeof v);
      return;
    }
    const void* site = __builtin_return_address(0);
    mem.WriteAnywhere(a, (uint64_t)v, 8, site);
    mem.WriteAnywhere(a + 8, (uint64_t)(v >> 64), 8, site);
  }
  void wrv(uint64_t a, __m128i value) { wr128(a, (unsigned __int128)value); }
  void push(uint64_t v) { gpr[4] -= 8; wr(gpr[4], v, 8); }
  uint64_t pop() { const uint64_t v = rd(gpr[4], 8); gpr[4] += 8; return v; }
};

// The layout above is what a library of the layer was compiled with, and one made earlier (GF_PES_FRAME_LAYER) may hold another: the
// program would then write beside the fields without a word. So the library holds a name with the layout's number (pes_native.cpp)
// and whatever links it asks for that name (PES_LINKS_THE_LAYER). With an old library the link ends at "pes_layer_layout_N":
// build the library again (cmake --build build --target pes_layer, or tools/build_pes_layer.sh).
// After a change of PesCpu, PesState, PesMem or what they hold: raise the number and set the sizes and offsets below.
#define PES_LAYER_LAYOUT pes_layer_layout_2
extern "C" const char PES_LAYER_LAYOUT;
#define PES_LINKS_THE_LAYER [[gnu::used]] static const char* const kPesLayerLayout = &PES_LAYER_LAYOUT;

// A layer as build_layer.py builds it by default reads and writes PES's addresses themselves: PesMem records nothing and answers no
// window or segment. What needs the record or regions of its own says so here, and then only a library built with --by-lookup links.
extern "C" const char pes_layer_built_with_by_lookup;
#define PES_LINKS_A_LAYER_BY_LOOKUP [[gnu::used]] static const char* const kPesLayerByLookup = &pes_layer_built_with_by_lookup;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"  // PesState has fields of its own and of PesCpu; GCC and clang answer for it
static_assert(sizeof(PesState) == 944 && offsetof(PesState, gpr) == 0 && offsetof(PesState, xmm) == 128 && offsetof(PesState, zf) == 384 &&
                  offsetof(PesState, of) == 388 && offsetof(PesState, gs_base) == 392 && offsetof(PesState, heap) == 400 &&
                  offsetof(PesState, mem) == 408,
              "PesState's layout changed: raise PES_LAYER_LAYOUT and set these");
static_assert(sizeof(PesMem) == 536 && offsetof(PesMem, img) == 0 && offsetof(PesMem, flat) == 56 && offsetof(PesMem, snap) == 80 &&
                  offsetof(PesMem, wlog) == 88 && offsetof(PesMem, window) == 96 && offsetof(PesMem, services) == 128 &&
                  offsetof(PesMem, spans) == 152,
              "PesMem's layout changed: raise PES_LAYER_LAYOUT and set these");
#pragma GCC diagnostic pop

// Canonical translated-function signature. Reads entry gpr/xmm, runs, leaves
// results in gpr[0] (rax) / xmm[0] lane 0, like hardware.
#define PES_FN(va) void pes_fn_##va(PesState& s)
