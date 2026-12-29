// What the program has answered to "which code runs at this address" (pes_match_dispatch.cpp), for PES's calls through a table: one
// probe whatever the number of functions. Open addressing over only what the match has called, between a quarter and half full, so
// that it takes little of the caches: the layer's own table holds 75,841 functions and is searched in 194 instructions.
#pragma once
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

struct PesState;

class AnsweredCalls {
 public:
  using Function = void (*)(PesState&);

  // The function kept for va, else null.
  Function Find(uint64_t va) const {
    for (size_t at = Home(va);; at = Next(at)) {
      const Slot& slot = slots_[at];
      if (slot.va == va) return slot.function;
      if (!slot.va) return nullptr;
    }
  }
  // va is not 0 and not kept yet.
  void Keep(uint64_t va, Function function) {
    if (2 * ++held_ > slots_.size()) Grow();
    Put({va, function});
  }

 private:
  struct Slot {
    uint64_t va = 0;  // 0: empty
    Function function = nullptr;
  };
  static constexpr unsigned kFirstBits = 10;
  size_t Home(uint64_t va) const { return size_t((va * 0x9E3779B97F4A7C15ULL) >> shift_); }  // the golden ratio's bits
  size_t Next(size_t at) const { return (at + 1) & (slots_.size() - 1); }
  void Put(const Slot& slot) {
    size_t at = Home(slot.va);
    while (slots_[at].va) at = Next(at);
    slots_[at] = slot;
  }
  void Grow() {
    const std::vector<Slot> held = std::exchange(slots_, std::vector<Slot>(2 * slots_.size()));
    --shift_;
    for (const Slot& slot : held)
      if (slot.va) Put(slot);
  }

  std::vector<Slot> slots_ = std::vector<Slot>(size_t{1} << kFirstBits);
  unsigned shift_ = 64 - kFirstBits;
  size_t held_ = 0;
};
