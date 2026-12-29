// The native heap seam. Translated PES code that allocates calls PES's allocator 0x1403FB410, which reads the pool's
// heap object from the table at [0x1436EF2C8] and calls its vtable +0x10; the live vtable targets (0x1403FBC10,
// 0x141B34CB0) are not in the layer. PesHeap puts the same object graph in GF memory and the generated
// dispatch table routes those VAs to pes_native_heap_*. These tests run the translated allocator, the vector growth,
// the push and the FixDemo condition evaluator on a state whose only heap is PesHeap.
//
// Expectations come from the decompiles of the PES functions (docs/ports/pes-port-NativeSeam.md), not from the code:
//   0x141F4D2F0 evaluator(ctx, out vector<u32>*, cond, p4, flag): out.end = out.begin, then for cond 0x3F00 with flag
//     clear pushes 0x3F00 when ctx+0x2A22 is 0 and 0x3F01 otherwise; with flag set it returns without a push.
//   0x14047BE40 push_back(vector<u32>*, const u32*): grows through 0x1403FB410 when end == cap.
//   0x1403FB410 allocator(uint* pool, size, align): pool 0 is pool 1; an empty pool answers 0.

#include <gtest/gtest.h>
#include <sys/mman.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <random>
#include <vector>

#include "pes_native.hpp"
#include "pes_state.hpp"

PES_LINKS_THE_LAYER

// Of the layer (tools/build_pes_layer.sh).
void pes_fn_1403FB410(PesState& s);
void pes_fn_1403FB5B0(PesState& s);
void pes_fn_14047BE40(PesState& s);
void pes_fn_141F4D2F0(PesState& s);

namespace {

constexpr uint64_t kStackVa = 0x10000000, kStackBytes = 0x20000;
constexpr uint64_t kCtxVa = 0x20000000, kCtxBytes = 0x6000;   // the FixDemo ctx the evaluator reads (+0x2A22 ...)
constexpr uint64_t kScratchVa = 0x20400000, kScratchBytes = 0x1000;
constexpr uint64_t kVecVa = kScratchVa, kValVa = kScratchVa + 0x40, kPoolIdVa = kScratchVa + 0x80;
constexpr uint64_t kCtxFlagOff = 0x2A22;
constexpr uint64_t kShadowBytes = 0x20;  // the Win64 home area: stack argument 5 is at entry rsp + 0x28 (+8: return address)

// The stack, ctx and scratch lie at their addresses in this process, zeroed for each machine: a layer built with plain loads reads
// them there, one built to look memory up finds them as windows.
void LayAt(PesState& s, uint64_t va, uint64_t bytes) {
  void* const there = mmap(reinterpret_cast<void*>(va), bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
  if (there != reinterpret_cast<void*>(va)) std::abort();
  s.mem.services.push_back({va, bytes, nullptr, static_cast<uint8_t*>(there)});
}

// One machine: that memory plus the heap's windows. Translated functions are called as the dispatch does: a return address pushed
// (the callee's [rsp] is it).
struct Machine {
  PesHeap heap;
  PesState s;
  explicit Machine(uint64_t arenaBytes = PesHeap::kDefaultArenaBytes) : heap(arenaBytes) {
    heap.Attach(s);
    LayAt(s, kStackVa, kStackBytes);
    LayAt(s, kCtxVa, kCtxBytes);
    LayAt(s, kScratchVa, kScratchBytes);
    s.gpr[4] = kStackVa + kStackBytes - 0x100;
  }
  void Call(void (*fn)(PesState&)) {
    s.gpr[4] -= 8;
    s.wr(s.gpr[4], 0, 8);
    fn(s);
    s.gpr[4] += 8;
  }
  // Calls the allocator for `pool` (a uint stored in scratch) as 0x1403FB410's callers do.
  uint64_t Alloc(uint32_t pool, uint64_t size, uint64_t align) {
    s.wr(kPoolIdVa, pool, 4);
    s.gpr[1] = kPoolIdVa;
    s.gpr[2] = size;
    s.gpr[8] = align;
    Call(&pes_fn_1403FB410);
    return s.gpr[0];
  }
  void Free(uint32_t pool, uint64_t ptr) {
    s.wr(kPoolIdVa, pool, 4);
    s.gpr[1] = kPoolIdVa;
    s.gpr[2] = ptr;
    Call(&pes_fn_1403FB5B0);
  }
  void Push(uint32_t v) {
    s.wr(kValVa, v, 4);
    s.gpr[1] = kVecVa;
    s.gpr[2] = kValVa;
    Call(&pes_fn_14047BE40);
  }
  // The vector<u32> at kVecVa: its elements, read through the machine.
  std::vector<uint32_t> Vec() const {
    const uint64_t begin = s.rd(kVecVa, 8), end = s.rd(kVecVa + 8, 8);
    std::vector<uint32_t> out;
    for (uint64_t p = begin; p < end; p += 4) out.push_back(static_cast<uint32_t>(s.rd(p, 4)));
    return out;
  }
  // Runs the evaluator for cond 0x3F00: out vector at kVecVa, flag (the fifth argument) as given.
  void Evaluate(uint32_t cond, uint8_t flag) {
    s.gpr[1] = kCtxVa;
    s.gpr[2] = kVecVa;
    s.gpr[8] = cond;
    s.gpr[9] = 0;
    s.wr(s.gpr[4] + kShadowBytes, flag, 1);  // the fifth argument, at entry rsp + 0x28 once the call pushes its return address
    Call(&pes_fn_141F4D2F0);
  }
};

bool InArena(const PesHeap&, uint64_t va, uint64_t bytes) {
  return va >= PesHeap::kArenaVa && va + bytes <= PesHeap::kArenaVa + PesHeap::kDefaultArenaBytes;
}

TEST(NativeHeap, EvaluatorPushesThroughPesAllocatorOntoGfMemory) {
  Machine m;
  m.Evaluate(0x3F00, 0);
  EXPECT_EQ(m.Vec(), std::vector<uint32_t>{0x3F00});
  EXPECT_EQ(m.heap.Allocs(), 1u);  // the empty vector grew once, through the allocator
  const uint64_t begin = m.s.rd(kVecVa, 8);
  EXPECT_TRUE(InArena(m.heap, begin, 4)) << std::hex << begin;  // the elements live in GF's arena, 16-byte aligned
  EXPECT_EQ(begin % PesHeap::kMinAlign, 0u);
  EXPECT_TRUE(m.heap.Owns(begin));
}

TEST(NativeHeap, EvaluatorReusesTheVectorsCapacityAndFollowsTheCtx) {
  Machine m;
  m.s.wr(kCtxVa + kCtxFlagOff, 1, 1);
  m.Evaluate(0x3F00, 0);
  EXPECT_EQ(m.Vec(), std::vector<uint32_t>{0x3F01});
  const uint64_t begin = m.s.rd(kVecVa, 8);
  m.s.wr(kCtxVa + kCtxFlagOff, 0, 1);
  m.Evaluate(0x3F00, 0);  // end resets to begin, the push fits the capacity: no second block
  EXPECT_EQ(m.Vec(), std::vector<uint32_t>{0x3F00});
  EXPECT_EQ(m.s.rd(kVecVa, 8), begin);
  EXPECT_EQ(m.heap.Allocs(), 1u);
  m.Evaluate(0x3F00, 1);  // flag set: no push, and still no allocation
  EXPECT_TRUE(m.Vec().empty());
  EXPECT_EQ(m.heap.Allocs(), 1u);
}

TEST(NativeHeap, VectorGrowthKeepsElementsAndFreesTheOldBlocks) {
  Machine m;
  std::vector<uint32_t> want;
  for (uint32_t i = 0; i < 200; ++i) {
    m.Push(0xA000 + i);
    want.push_back(0xA000 + i);
  }
  EXPECT_EQ(m.Vec(), want);
  EXPECT_GE(m.heap.Allocs(), 3u);               // the buffer grew several times
  EXPECT_EQ(m.heap.Live(), 1u);                 // every outgrown buffer went back through 0x1403FB5B0
  EXPECT_EQ(m.heap.Frees(), m.heap.Allocs() - 1);
}

TEST(NativeHeap, EveryOccupiedPoolAllocatesAndTheEmptyOnesAnswerNull) {
  Machine m;
  for (uint32_t pool : {0u, 1u, 2u, 4u, 6u, 9u, 0xAu, 0x19u, 0x28u}) {  // heap pools, pool 0 (= 1) and forwarders
    const uint64_t p = m.Alloc(pool, 0x40, 0x10);
    EXPECT_NE(p, 0u) << "pool " << pool;
    EXPECT_TRUE(m.heap.Owns(p)) << "pool " << pool;
  }
  EXPECT_EQ(m.Alloc(3, 0x40, 0x10), 0u);    // empty pools (PES's table has nothing there)
  EXPECT_EQ(m.Alloc(0x29, 0x40, 0x10), 0u);
  EXPECT_EQ(m.heap.Live(), 9u);
}

TEST(NativeHeap, FreeThroughEitherPoolKindReturnsTheBlock) {
  Machine m;
  const uint64_t a = m.Alloc(2, 0x30, 0x10), b = m.Alloc(0x19, 0x30, 0x10);  // heap pool, forwarder pool
  ASSERT_NE(a, 0u);
  ASSERT_NE(b, 0u);
  EXPECT_NE(a, b);
  m.Free(2, a);
  m.Free(0x19, b);
  EXPECT_EQ(m.heap.Live(), 0u);
  EXPECT_EQ(m.heap.Frees(), 2u);
}

// Pool 0 frees by scanning every pool (0x1403FB5B0): the pools' owns slot (+0x30) answers, then the first occupied
// pool frees. A null free is a no-op.
TEST(NativeHeap, PoolZeroFreesThroughTheOwnsScan) {
  Machine m;
  const uint64_t a = m.Alloc(2, 0x30, 0x10);
  ASSERT_NE(a, 0u);
  m.Free(0, a);
  EXPECT_EQ(m.heap.Live(), 0u);
  EXPECT_EQ(m.heap.Frees(), 1u);
  m.Free(2, 0);
  EXPECT_EQ(m.heap.Frees(), 1u);
}

TEST(NativeHeap, AlignmentSizeZeroAndFailureFollowTheAllocationContract) {
  Machine m(1u << 16);
  ASSERT_NE(m.Alloc(2, 0x10, 0x10), 0u);  // leaves the bump offset off any larger alignment
  const uint64_t a = m.Alloc(2, 100, 0x40);
  EXPECT_EQ(a % 0x40, 0u);
  const uint64_t b = m.Alloc(2, 8, 0x100);
  EXPECT_EQ(b % 0x100, 0u);
  EXPECT_EQ(m.Alloc(2, ~0ULL - 7, 0x10), 0u);
  const uint64_t z = m.Alloc(2, 0, 4);
  EXPECT_NE(z, 0u);  // a zero size still gets a block
  EXPECT_EQ(z % PesHeap::kMinAlign, 0u);
  EXPECT_NE(z, a);
  const uint64_t z2 = m.Alloc(2, 0, 4);
  EXPECT_NE(z2, z);  // two zero-size blocks are two blocks
  // A request the arena cannot hold: the allocator trims (native no-op), retries, finds no handler and answers 0.
  EXPECT_EQ(m.Alloc(2, 1u << 20, 0x10), 0u);
  // A request under the arena's size but past what is left of it fails the same way, and a smaller one still fits.
  EXPECT_EQ(m.Alloc(2, (1u << 16) - 0x1000, 0x10), 0u);
  EXPECT_NE(m.Alloc(2, 0x100, 0x10), 0u);
  EXPECT_EQ(m.heap.Live(), 6u);  // the failed calls left nothing allocated
}

TEST(NativeHeapDeathTest, FreeingAPointerTheHeapNeverGaveOutAborts) {
  PesHeap heap;
  EXPECT_DEATH(heap.Free(PesHeap::kArenaVa + 0x2000), "PES_NATIVE_HEAP");
}

TEST(NativeHeap, ABlockIsReusedAfterItsFreeAndComesBackZeroed) {
  Machine m;
  const uint64_t a = m.Alloc(2, 0x30, 0x10);
  m.s.wr(a, 0xDEADBEEFCAFEF00DULL, 8);
  m.Free(2, a);
  const uint64_t b = m.Alloc(2, 0x30, 0x10);
  EXPECT_EQ(b, a);
  EXPECT_EQ(m.s.rd(b, 8), 0u);
}
// PesWorld's FillTemplate lends the trap world's windows (LendExternals), then the heap attaches to the same state. Attach replaces
// only the heap's own windows: a window the caller lent stays mapped, so a read of it answers the lent bytes (the pad manager's
// vtable, read by FUN_141B52380 after the allocator's entry, was zero when Attach dropped the lent windows).
TEST(NativeHeap, AttachKeepsTheWindowsTheCallerLent) {
  constexpr uint64_t kLentVa = 0x21000000ULL;
  std::vector<uint8_t> lent(0x100, 0xAB);
  PesHeap heap;
  PesState s;
  s.mem.services.push_back({kLentVa, lent.size(), nullptr, lent.data()});
  heap.Attach(s);
  EXPECT_EQ(s.rd(kLentVa, 1), 0xABu);
}

// 0x14159F8B0 (native spin_lock, decode in stubs.json): word 0 is taken; a word that is neither 0 nor -1 is not the lock.
TEST(NativeSpinLock, TakesAFreeWordAndWritesNothingBeside) {
  Machine m;
  const uint64_t lock = kScratchVa + 0x200;
  m.s.wr(lock, 0, 4);
  m.s.wr(lock + 4, 0x5A5A, 4);
  m.s.gpr[1] = lock;
  pes_native_spin_lock(m.s);
  EXPECT_EQ(m.s.rd(lock, 4), 0xFFFFFFFFu);
  EXPECT_EQ(m.s.rd(lock + 4, 4), 0x5A5Au);
}

TEST(NativeSpinLock, OtherWordIsLeftAloneAndItsOwnerIsWrittenToTheThreadBlock) {
  Machine m;
  const uint64_t lock = kScratchVa + 0x200, teb = kScratchVa + 0x400, tlsArray = kScratchVa + 0x500, block = kScratchVa + 0x600;
  m.s.mem.img.push_back({0x1437067A0, {0, 0, 0, 0}});     // __tls_index = 0
  m.s.mem.img.push_back({0x14350B358, {0x7A, 0, 0, 0}});  // the owner id the wrapper stores
  m.s.gs_base = teb;
  m.s.wr(teb + 0x58, tlsArray, 8);
  m.s.wr(tlsArray, block, 8);
  m.s.wr(lock, 0x80000002u, 4);
  m.s.gpr[1] = lock;
  pes_native_spin_lock(m.s);
  EXPECT_EQ(m.s.rd(lock, 4), 0x80000002u);
  EXPECT_EQ(m.s.rd(block + 0x84, 4), 0x7Au);
}

TEST(NativeSpinLockDeathTest, AMinusOneWordIsAWaitTheSingleThreadCannotEnd) {
  Machine m;
  const uint64_t lock = kScratchVa + 0x200;
  m.s.wr(lock, 0xFFFFFFFFu, 4);
  m.s.gpr[1] = lock;
  EXPECT_DEATH(pes_native_spin_lock(m.s), "PES_NATIVE_HEAP");
}

// PES's own words in the page survive the attach: the packer's spin word is PES's; the table and the init count are GF's.
// PesMem answers most accesses from a remembered span (one compare). Random regions of every kind, close together and overlapping, and
// random accesses at their edges: what is read, where a write lands and what counts as a miss are those of the lookup order (services,
// window, read-only runs, segments, image) worked out here region by region. A write never lands in a read-only run.
TEST(PesMemSpans, EveryAccessIsAnsweredByTheRegionTheLookupOrderNames) {
  static int misses;
  constexpr uint64_t kBase = 0x140000000ULL, kRange = 0x400;
  constexpr int kLayouts = 400, kAccesses = 400, kServices = 3, kSegs = 2;
  std::mt19937_64 rng(20261222);
  PesMem::miss = [](uint64_t, unsigned, bool, const void*) { ++misses; };
  for (int layout = 0; layout < kLayouts; ++layout) {
    struct Region { uint64_t base; std::vector<uint8_t> model; bool readOnly = false; };
    std::vector<Region> order;  // in lookup order, with the bytes each must hold
    std::vector<std::vector<uint8_t>> host;
    host.reserve(kServices + 2);
    PesState s;
    const auto region = [&](uint64_t base, uint64_t size) {
      std::vector<uint8_t> bytes(size);
      for (uint8_t& b : bytes) b = static_cast<uint8_t>(rng());
      order.push_back({base, bytes});
      return bytes;
    };
    for (int i = 0; i < kServices; ++i) {
      host.push_back(region(kBase + rng() % kRange, 1 + rng() % 200));
      s.mem.services.push_back({order.back().base, host.back().size(), nullptr, host.back().data()});
    }
    host.push_back(region(kBase + rng() % kRange, 1 + rng() % 100));
    s.mem.window = {order.back().base, host.back().size(), nullptr, host.back().data()};
    std::vector<uint8_t> run = region(kBase + rng() % kRange, 1 + rng() % 100);
    order.back().readOnly = true;
    s.mem.img.push_back({order.back().base, std::move(run)});
    for (int i = 0; i < kSegs; ++i) {
      std::vector<uint8_t> bytes = region(kBase + rng() % kRange, 1 + rng() % 100);
      s.mem.segs.push_back({order.back().base, std::move(bytes)});
    }
    host.push_back(region(kBase, kRange));
    s.mem.flat = host.back().data();
    s.mem.flat_base = kBase;
    s.mem.flat_size = kRange;

    const auto holder = [&](uint64_t addr, unsigned n, bool write) -> uint8_t* {
      for (Region& r : order)
        if (!(write && r.readOnly) && r.base <= addr && addr + n <= r.base + r.model.size()) return r.model.data() + (addr - r.base);
      return nullptr;
    };
    for (int access = 0; access < kAccesses; ++access) {
      const uint64_t addr = kBase - 32 + rng() % (kRange + 300);
      const unsigned widths[] = {1, 2, 4, 8, 16}, n = widths[rng() % 5];
      const bool write = rng() % 2 != 0;
      const unsigned __int128 value = (static_cast<unsigned __int128>(rng()) << 64) | rng();
      unsigned __int128 want = 0;
      int wantMisses = 0;
      misses = 0;
      for (unsigned part = 0; part < n; part += 8) {  // 16 bytes are two accesses of 8
        const unsigned bytes = std::min(n, 8u);
        const uint64_t half = static_cast<uint64_t>(value >> (8 * part));
        uint8_t* p = holder(addr + part, bytes, write);
        if (p == nullptr) { ++wantMisses; continue; }
        uint64_t read = 0;
        if (write) std::memcpy(p, &half, bytes);
        else std::memcpy(&read, p, bytes);
        want |= static_cast<unsigned __int128>(read) << (8 * part);
      }
      unsigned __int128 got = 0;
      if (write && n == 16) s.wr128(addr, value);
      else if (write) s.wr(addr, static_cast<uint64_t>(value), n);
      else got = n == 16 ? s.rd128(addr) : s.rd(addr, n);
      ASSERT_TRUE(got == want) << "layout " << layout << " read of " << n << " at +0x" << std::hex << addr - kBase;
      ASSERT_EQ(misses, wantMisses) << "layout " << layout << " access of " << n << " at +0x" << std::hex << addr - kBase;
    }
    // A block copy leaves what the same copy byte by byte leaves, overlaps and region borders included.
    for (int i = 0; i < kAccesses; ++i) {
      const uint64_t dst = kBase - 32 + rng() % (kRange + 100), src = kBase - 32 + rng() % (kRange + 100), n = rng() % 80;
      const bool down = dst > src && dst < src + n && rng() % 2 != 0;
      for (uint64_t k = 0; k < n; ++k) {
        const uint64_t at = down ? n - 1 - k : k;
        const uint8_t* from = holder(src + at, 1, false);
        if (uint8_t* to = holder(dst + at, 1, true)) *to = from ? *from : 0;
      }
      s.copy(dst, src, n, down);
    }
    // A run is offered only when its bytes are those of the single-byte reads.
    for (int i = 0; i < kAccesses; ++i) {
      const uint64_t addr = kBase - 32 + rng() % (kRange + 100), n = 1 + rng() % 120;
      if (const uint8_t* p = s.mem.ReadRun(addr, n))
        for (uint64_t at = 0; at < n; ++at) ASSERT_EQ(p[at], s.rd(addr + at, 1)) << "layout " << layout << " run at +0x" << std::hex << addr - kBase;
    }
    // Every byte every region holds, so that a write that landed elsewhere shows.
    const std::vector<const std::vector<uint8_t>*> held = {&host[0], &host[1], &host[2], &host[3], &s.mem.img[0].bytes,
                                                           &s.mem.segs[0].bytes, &s.mem.segs[1].bytes, &host[4]};
    for (std::size_t r = 0; r < order.size(); ++r) ASSERT_EQ(*held[r], order[r].model) << "layout " << layout << " region " << r;
  }
  PesMem::miss = nullptr;
}

TEST(NativeHeapPage, AttachCopiesPesWordsAndKeepsTheModelledSlots) {
  PesState s;
  s.mem.img.push_back({PesHeap::kPageVa + 0x2B0, {0x02, 0x00, 0x00, 0x80}});
  PesHeap heap;
  heap.Attach(s);
  EXPECT_EQ(s.rd(0x1436EF2B0, 4), 0x80000002u);
  EXPECT_EQ(s.rd(PesHeap::kTableSlotVa, 8), PesHeap::kTableVa);
  EXPECT_EQ(s.rd(PesHeap::kInitCountVa, 8), 1u);
}

}  // namespace

