// What the match program answers a call through a table with (pes_match_answered.hpp), over every address of the layer, and what
// PES_REFUSED writes about accesses no memory holds (pes_match_refused.hpp).
#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <string>
#include <unordered_set>
#include <vector>

#include "pes_match_answered.hpp"
#include "pes_match_refused.hpp"
#include "pes_state.hpp"

namespace {

std::vector<uint64_t> LayerAddresses() {
  std::ifstream list(PES_LAYER_ADDRESSES);
  std::vector<uint64_t> all;
  for (std::string line; std::getline(list, line);)
    if (!line.empty() && line[0] != '#') all.push_back(std::stoull(line, nullptr, 16));
  return all;
}

// A function pointer of its own for every address, never called.
AnsweredCalls::Function Own(uint64_t va) { return reinterpret_cast<AnsweredCalls::Function>(va + 1); }

TEST(AnsweredCalls, EveryAddressOfTheLayerKeepsItsOwnFunctionAndNoOtherOneHasAny) {
  const std::vector<uint64_t> addresses = LayerAddresses();
  ASSERT_GT(addresses.size(), 70000u);
  AnsweredCalls kept;
  for (const uint64_t va : addresses) {
    ASSERT_EQ(kept.Find(va), nullptr) << std::hex << va;  // not before it is kept
    kept.Keep(va, Own(va));
  }
  for (const uint64_t va : addresses) ASSERT_EQ(kept.Find(va), Own(va)) << std::hex << va;
  const std::unordered_set<uint64_t> listed(addresses.begin(), addresses.end());
  for (const uint64_t va : addresses)
    if (!listed.count(va + 1)) ASSERT_EQ(kept.Find(va + 1), nullptr) << std::hex << va + 1;
  EXPECT_EQ(kept.Find(0), nullptr);
  EXPECT_EQ(kept.Find(~0ULL), nullptr);
}

uint64_t g_address_held = 0x1122334455667788;
RefusedAccesses* g_noted;

TEST(RefusedAccesses, NamesWhatNoMemoryHoldsAndHowOften) {
  RefusedAccesses noted;
  g_noted = &noted;
  PesMem::miss = [](uint64_t address, unsigned bytes, bool write, const void*) { g_noted->Add(address, bytes, write, 0x40, 7); };
  PesState s;  // as pes_match sets it up: every address is itself
  s.mem.flat = reinterpret_cast<uint8_t*>(1);
  s.mem.flat_base = 1;
  s.mem.flat_size = ~0ULL >> 1;
  EXPECT_EQ(s.rd(reinterpret_cast<uint64_t>(&g_address_held), 8), g_address_held);
  for (int i = 0; i < 3; ++i) EXPECT_EQ(s.rd(0, 8), 0u);
  s.wr(0, 5, 4);
  PesMem::miss = nullptr;
  const std::string path = testing::TempDir() + "pes_refused.txt";
  noted.Write(path.c_str());
  std::ifstream file(path);
  std::vector<std::string> lines;
  for (std::string line; std::getline(file, line);)
    if (line[0] != '#') lines.push_back(line);
  std::remove(path.c_str());
  EXPECT_EQ(lines, (std::vector<std::string>{"r 8 0 0x40 7 3", "w 4 0 0x40 7 1"}));
}

}  // namespace
