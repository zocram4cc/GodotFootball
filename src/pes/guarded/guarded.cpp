#include "guarded.hpp"

#include <map>

namespace pes {
namespace {
std::map<uint64_t, void (*)(PesState&)>& Functions() {
  static std::map<uint64_t, void (*)(PesState&)> functions;
  return functions;
}
uint64_t JumpTarget(uint64_t va) {  // PES's image is mapped at its own addresses by now
  constexpr uint8_t kJump = 0xE9;
  constexpr uint64_t kJumpBytes = 5;
  return guarded::At<uint8_t>(va) == kJump ? va + kJumpBytes + int64_t(guarded::At<int32_t>(va + 1)) : va;
}
}  // namespace

Guarded::Guarded(uint64_t va, void (*function)(PesState&)) { Functions()[va] = function; }

void (*GuardedFunction(uint64_t va))(PesState&) {
  static const auto by_entry = [] {
    auto all = Functions();
    for (const auto& [address, function] : Functions()) all[JumpTarget(address)] = function;
    return all;
  }();
  const auto found = by_entry.find(va);
  return found == by_entry.end() ? nullptr : found->second;
}
}  // namespace pes
