#include "pes/officials/draw.hpp"

#include <algorithm>
#include <utility>

namespace pes {

namespace {

// PES's groups of five in the order it lines them up (0x141551DFC): 16 to 20, 1 to 5, 6 to 10, 21 to 25, 31 to 35.
constexpr std::array<uint32_t, 5> kFirstOfGroup = {16, 1, 6, 21, 31};
constexpr uint32_t kGroup = 5;
using Pool = std::array<uint32_t, kFirstOfGroup.size() * kGroup>;

// The program's generator, an xorshift128 (0x141587690).
class Generator {
 public:
  explicit Generator(const GeneratorState& state) : x_(state[0]), y_(state[1]), z_(state[2]), w_(state[3]) {}
  uint32_t Next() {
    const uint32_t t = x_ ^ (x_ << 11);
    x_ = y_, y_ = z_, z_ = w_;
    return w_ = (w_ >> 19) ^ (t >> 8) ^ w_ ^ t;
  }
  // 0 to count - 1, each as likely: what would favour the low ones is drawn again.
  uint32_t Below(uint32_t count) {
    constexpr uint32_t kMost = UINT32_MAX;
    for (;;)
      if (const uint32_t drawn = Next(); drawn / count < kMost / count || kMost % count == count - 1) return drawn % count;
  }

 private:
  uint32_t x_, y_, z_, w_;
};

// Visual C++'s std::shuffle (0x1412722D0); another library's draws in another order.
Pool Shuffled(const GeneratorState& state) {
  Pool pool;
  for (uint32_t i = 0; i < pool.size(); ++i) pool[i] = kFirstOfGroup[i / kGroup] + i % kGroup;
  Generator generator(state);
  for (uint32_t i = 1; i < pool.size(); ++i) std::swap(pool[i], pool[generator.Below(i + 1)]);
  return pool;
}

// PES's generator has run a while when it draws the officials. Fresh from a seed, with its three usual constants, it leaves some men out for ever: so all
// four words come from the match's seed, by splitmix64.
GeneratorState StateOf(uint64_t seed) {
  GeneratorState state;
  for (uint32_t& word : state) {
    uint64_t mixed = seed += 0x9E3779B97F4A7C15;
    mixed = (mixed ^ (mixed >> 30)) * 0xBF58476D1CE4E5B9;
    mixed = (mixed ^ (mixed >> 27)) * 0x94D049BB133111EB;
    word = uint32_t(mixed ^ (mixed >> 31));
  }
  return state;
}

}  // namespace

OfficialsOfMatch DrawOfficials(const GeneratorState& state) {
  const Pool pool = Shuffled(state);
  OfficialsOfMatch out;
  std::copy_n(pool.begin(), out.size(), out.begin());
  return out;
}

OfficialsOfMatch ChooseOfficials(uint64_t seed, const std::array<uint32_t, 3>& asked) {
  const Pool pool = Shuffled(StateOf(seed));
  auto next = pool.begin();
  OfficialsOfMatch out;
  for (size_t i = 0; i < out.size(); ++i) {
    if (i < asked.size() && asked[i] != kRandomOfficial) {
      out[i] = asked[i];
      continue;
    }
    while (std::find(asked.begin(), asked.end(), *next) != asked.end()) ++next;
    out[i] = *next++;
  }
  return out;
}

}  // namespace pes
