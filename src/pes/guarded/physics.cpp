// fox::ph, the physics of nets, flags and cloth: what a new world is made of (0x141886F20) and the memory its steps work in.
#include "guarded.hpp"

using namespace pes::guarded;

namespace {
// A list of the physics': its places, how many are used and there, and the bytes they are aligned to (0x141886F20 and Island's 0x1418A8400 show it).
constexpr uint64_t kListAlign = 0x10, kAlignment = 0x10;
} // namespace

// Constructor of fox::ph::CollisionBroad (0x190 bytes, a member of the world at +0x130). Its destructor 0x141887190 names both tables and the lists,
// the captured world the alignments; all lists start empty. The world itself fills +0x70 (itself), +0x138 and +0x180 (its memory) right after.
// Every step calls the function at +0x80: 0x1418A6A70 puts the bodies into islands for the first time, sets +0x78 and leaves 0x1418A7890 there for the
// steps after it. Nothing else in PES names 0x1418A6A70, so it can only be the first value.
PES_GUARDED(1418A5E70) {
  constexpr uint64_t kTable = 0x142A5D4A8, kFilterCache = 0x160, kFilterCacheTable = 0x142A5D498, kBytes = 0x190, kStep = 0x80, kFirstStep = 0x1418A6A70;
  constexpr uint64_t kLists[] = {0x10, 0x28, 0x40, 0x58, 0x90, 0xA8, 0xC0, 0xD8, 0xF0, 0x108, 0x120, 0x168};
  const uint64_t self = s.gpr[RCX];
  std::memset(reinterpret_cast<void*>(self), 0, kBytes);
  At<uint64_t>(self) = kTable;
  At<uint64_t>(self + kFilterCache) = kFilterCacheTable;
  At<uint64_t>(self + kStep) = kFirstStep;
  for (const uint64_t list : kLists) At<uint32_t>(self + list + kListAlign) = kAlignment;
  s.gpr[RAX] = self;
}

// The world works in the memory handed over instead of its own: the three places its constructor points to its own (+0xE8) are those that point to
// the physics system's (+0x48 of fox::ph::Daemon, what 0x141861880 hands over) in the captured world, and no others do.
PES_GUARDED(141888DB0) {
  for (const uint64_t memory : {0x108, 0x268, 0x2B0}) At<uint64_t>(s.gpr[RCX] + memory) = s.gpr[RDX];
}

// Is that memory in order? Its blocks carry a mark (0x62857F00, 0x141876B30); a world's step gives up on "no" (0x141888E70). INF: the marks are what
// it checks. Only a write outside a block could break them, so the answer is yes.
PES_GUARDED(141876C30) { s.gpr[RAX] = 1; }
