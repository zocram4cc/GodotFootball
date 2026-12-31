// PES's heap, on memory of our own beside the state's blocks: every allocator of PES's and of the C runtime ends here.
#pragma once
#include <cstdio>
#include <map>
#include <vector>

#include "pes_native.hpp"

// PES's heap methods, on memory of our own beside the state's blocks. A block's size is kept in the 16 bytes before it.
// ponytail: freed blocks are reused for the same size only, and a block the state brought along is never reused: a state that runs for
// hours would need PES's own coalescing.
class Heap {
 public:
  void Reserve();
  uint64_t Alloc(uint64_t size, uint64_t align);  // a block of zeros, as PesHeap::Alloc's contract has it
  uint64_t Resize(uint64_t va, uint64_t size);
  void Free(uint64_t va);                         // a block of the state's is left alone
  void TakeAgain(uint64_t va);                    // the last Free of this block undone (the check build)
  static bool Holds(uint64_t va) { return va >= PesHeap::kArenaVa && va < PesHeap::kArenaVa + kBytes; }
  uint64_t Used() const { return next_ - PesHeap::kArenaVa; }
  void Write(FILE* to) const;  // heap.txt of a saved state: where it ends, then the free blocks
  void Read(FILE* from);

 private:
  static constexpr uint64_t kBytes = 4ULL << 30;
  static constexpr uint64_t kUnit = PesHeap::kMinAlign;
  uint64_t next_ = PesHeap::kArenaVa;
  std::map<uint64_t, std::vector<uint64_t>> free_;
};

extern Heap g_heap;
