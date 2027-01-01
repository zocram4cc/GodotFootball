// Defence's small functions no match reaches: one-field setters, the order of two candidates and the nine-fold setters.
#include "made_up.hpp"

using pes::made_up::Case;
using pes::At;

namespace {

constexpr uint64_t kSelfBytes = 0x100;
constexpr uint64_t kGridBytes = 0x8000;
constexpr int kOfATeam = 11;

// A settings object whose every byte is a number a man of a team can have.
uint64_t Numbered(Case& c) {
  const uint64_t object = c.Room(kGridBytes);
  for (uint64_t b = 0; b < kGridBytes; ++b) At<uint8_t>(object + b) = uint8_t(c.Int(1, kOfATeam));
  return object;
}
uint64_t Word(Case& c, int32_t value) {
  const uint64_t at = c.Room(8);
  c.Poke(at, value);
  return at;
}
// Two candidates that often agree in a field, so that the later ones decide too.
uint64_t Candidate(Case& c) {
  const uint64_t entry = c.Room(0x40, 0);
  for (int b = 0; b < 0x40; ++b) At<uint8_t>(entry + b) = uint8_t(c.Int(0, 2));
  return entry;
}

}  // namespace

MADE_UP(14050F570) { c.Call(c.Room(kSelfBytes)); }
MADE_UP(140510950) { c.Call(c.Room(kSelfBytes)); }
MADE_UP(140510960) { c.Call(c.Room(kSelfBytes)); }
MADE_UP(1405109A0) { c.Call(c.Room(kSelfBytes)); }
MADE_UP(140520390) { c.Call(Candidate(c), Candidate(c)); }
MADE_UP(1405FCDA0) { c.Call(Numbered(c), Word(c, int32_t(c.Int(0, kOfATeam - 1))), c.Int(0, 100), c.Int(0, 100)); }
MADE_UP(1405FD640) { c.Call(Numbered(c), Word(c, int32_t(c.Int(0, kOfATeam - 1))), Word(c, int32_t(c.Int(0, kOfATeam - 1))), c.Int(0, 100)); }
MADE_UP(1405FD950) { c.Call(Numbered(c), Word(c, int32_t(c.Int(0, kOfATeam - 1)))); }
MADE_UP(1405FDA20) { c.Call(Numbered(c), Word(c, int32_t(c.Int(0, kOfATeam - 1))), c.Int(0, 100)); }
