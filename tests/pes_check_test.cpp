// The comparison of pes_match_check (src/pes/pes_check.cpp). A function written by hand calls translated functions that keep caches and scratch of
// their own: what PES's side stores beyond the named memory must not count against ours when ours stores the same, and must when it does not.
#include <gtest/gtest.h>

#include <vector>

#include "pes/pes_replace.hpp"

extern "C" const char pes_layer_built_with_by_lookup = 0;  // no layer is linked
extern "C" const char PES_LAYER_LAYOUT = 0;

namespace {

uint32_t answer, cache, untouched;  // what the function is for, a count a callee of PES's keeps, and memory PES's never writes

uint64_t AddressOf(const void* at) { return reinterpret_cast<uint64_t>(at); }
void Store(PesState& s, uint32_t& to, uint32_t value) { s.wr(AddressOf(&to), value, sizeof to); }

void Theirs(PesState& s) {
  Store(s, cache, cache + 1);
  Store(s, answer, cache * 10);
}
void LeavesTheCacheOut(PesState& s) { Store(s, answer, (cache + 1) * 10); }
void KeepsAnotherValue(PesState& s) {
  Store(s, cache, cache + 2);
  Store(s, answer, (cache - 1) * 10);
}
void WritesMore(PesState& s) {
  Theirs(s);
  Store(s, untouched, 1);
}
void UsesALocal(PesState& s) {
  uint32_t local = 0;  // as a function written by hand gives a translated callee a place for its answer
  Store(s, local, 1);
  Theirs(s);
}
void CallsAChecked(PesState& s) { pes::CheckReplaced(s, "inner", Theirs, Theirs, {{AddressOf(&answer), sizeof answer}}); }
// The same by hand, straight into what each is named to write: no log sees it.
void ByHand(PesState&) {
  cache += 1;
  answer = cache * 10;
}
void CallsOneByHand(PesState& s) {
  pes::CheckReplaced(s, "by hand", Theirs, ByHand, {{AddressOf(&answer), sizeof answer}, {AddressOf(&cache), sizeof cache}});
}

// The calls that differed in one check of `ours` against Theirs, with `answer` alone named.
uint64_t Differ(const char* name, void (*ours)(PesState&)) {
  static std::vector<uint8_t> stack(2 << 20);  // PES's: the check takes the 1 MiB below the stack pointer for it
  PesState s{};
  s.mem.flat = reinterpret_cast<uint8_t*>(1);
  s.mem.flat_base = 1;
  s.mem.flat_size = ~uint64_t{0} >> 1;
  s.gpr[4] = AddressOf(stack.data() + stack.size() - 0x100);
  answer = untouched = 0;
  cache = 5;
  const uint64_t before = pes::ReplacedDiffer();
  pes::CheckReplaced(s, name, Theirs, ours, {{AddressOf(&answer), sizeof answer}});
  return pes::ReplacedDiffer() - before;
}

TEST(PesCheck, TakesAStoreBeyondTheNamedMemoryThatOursMakesToo) {
  EXPECT_EQ(Differ("same", Theirs), 0u);
  EXPECT_EQ(cache, 6u);  // PES's count was put back before ours ran: counted once
  EXPECT_EQ(Differ("local", UsesALocal), 0u);
  EXPECT_EQ(Differ("nested", CallsAChecked), 0u);
  EXPECT_EQ(Differ("nested by hand", CallsOneByHand), 0u);
}

TEST(PesCheck, ReportsAStoreOursLeavesOut) { EXPECT_EQ(Differ("left out", LeavesTheCacheOut), 1u); }
TEST(PesCheck, ReportsAnotherValueLeftThere) { EXPECT_EQ(Differ("another value", KeepsAnotherValue), 1u); }
TEST(PesCheck, ReportsAStorePesDoesNotMake) { EXPECT_EQ(Differ("more", WritesMore), 1u); }

}  // namespace
