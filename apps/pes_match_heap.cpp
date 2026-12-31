#include "pes_match_heap.hpp"

#include <algorithm>
#include <cstring>

#include "os/fixed_memory.hpp"
#include "pes/pes_replace.hpp"
#include "pes_match_process.hpp"

Heap g_heap;

void Heap::Reserve() {
  if (!os::LayZeros(PesHeap::kArenaVa, kBytes)) Die("the heap's range is taken in this process", PesHeap::kArenaVa);
  pes::g_heap_give_back = [](uint64_t va) { g_heap.Free(va); };
  pes::g_heap_take_again = [](uint64_t va) { g_heap.TakeAgain(va); };
}

uint64_t Heap::Alloc(uint64_t size, uint64_t align) {
  size = (std::max<uint64_t>(size, 1) + kUnit - 1) & ~(kUnit - 1);
  uint64_t to = kUnit;
  while (to < align) to *= 2;
  std::vector<uint64_t>& free = free_[size];
  for (size_t i = free.size(); i-- > 0;)
    if (free[i] % to == 0) {
      const uint64_t va = free[i];
      free[i] = free.back();
      free.pop_back();
      std::memset(reinterpret_cast<void*>(va), 0, size);
      pes::HeapTaken(va, size);
      return va;
    }
  const uint64_t va = (next_ + kUnit + to - 1) & ~(to - 1);
  if (va + size > PesHeap::kArenaVa + kBytes) Die("the heap is full; bytes asked", size);
  next_ = va + size;
  Store(va - kUnit, size);
  pes::HeapTaken(va, size);
  return va;
}

uint64_t Heap::Resize(uint64_t va, uint64_t size) {
  if (va && !Holds(va)) Die("realloc of a block the state brought along", va);
  const uint64_t to = Alloc(size, kUnit);
  if (va) std::memcpy(reinterpret_cast<void*>(to), reinterpret_cast<const void*>(va), std::min(size, At<uint64_t>(va - kUnit)));
  Free(va);
  return to;
}

void Heap::TakeAgain(uint64_t va) {
  if (!Holds(va)) return;
  std::vector<uint64_t>& free = free_[At<uint64_t>(va - kUnit)];
  for (size_t i = free.size(); i-- > 0;)
    if (free[i] == va) {
      free.erase(free.begin() + i);
      return;
    }
}

void Heap::Free(uint64_t va) {
  if (va) pes::HeapGivenBack(va);
  if (Holds(va)) free_[At<uint64_t>(va - kUnit)].push_back(va);
}

void Heap::Write(FILE* to) const {
  std::fprintf(to, "%llx\n", static_cast<unsigned long long>(next_));
  for (const auto& [size, blocks] : free_)
    for (uint64_t va : blocks) std::fprintf(to, "%llx %llx\n", static_cast<unsigned long long>(size), static_cast<unsigned long long>(va));
}

void Heap::Read(FILE* from) {
  unsigned long long size, va;
  if (std::fscanf(from, "%llx", &va) != 1) Die("the state's heap.txt is empty");
  next_ = va;
  while (std::fscanf(from, "%llx %llx", &size, &va) == 2) free_[size].push_back(va);
}

// The linker sends the layer's calls of PES's allocator here (CMakeLists.txt: --wrap).
extern "C++" {
void __wrap_alloc(PesState& s) __asm__("__wrap__Z21pes_native_heap_allocR8PesState");
void __wrap_free(PesState& s) __asm__("__wrap__Z20pes_native_heap_freeR8PesState");
void __real_region_free(PesState& s) __asm__("__real__Z16pes_fn_14038E6F0R8PesState");
void __wrap_region_free(PesState& s) __asm__("__wrap__Z16pes_fn_14038E6F0R8PesState");
}

uint64_t pes_native_block(PesState&, uint64_t bytes, uint64_t align) { return g_heap.Alloc(bytes, align); }  // for the services that make an object of PES's themselves
void __wrap_alloc(PesState& s) { s.gpr[RAX] = g_heap.Alloc(s.gpr[RDX], s.gpr[R8]); }
void __wrap_free(PesState& s) {
  g_heap.Free(s.gpr[RDX]);
  s.gpr[RAX] = 1;
}
// PES's own allocator, asked past the entries above: strings of the match's sounds come from them and are given back here. Its cache of free
// blocks took them for its own, and the next match was the first to fall over it.
void __wrap_region_free(PesState& s) {
  if (Heap::Holds(s.gpr[RCX])) g_heap.Free(s.gpr[RCX]);
  else __real_region_free(s);
}
