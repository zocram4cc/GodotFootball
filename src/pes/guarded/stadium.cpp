// The parts of draw::Stadium that are objects of their own: constructors. Each sets its class's table (its destructor beside it does the same) and
// no renderer object yet (+8), which a call right after it fills in. Godot draws the stadium; PES's match only wants the objects there.
#include "guarded.hpp"

using namespace pes::guarded;

namespace {

void Construct(PesState& s, uint64_t table, uint64_t bytes) {
  const uint64_t object = s.gpr[RCX];
  std::memset(reinterpret_cast<void*>(object), 0, bytes);
  At<uint64_t>(object) = table;
  s.gpr[RAX] = object;
}

}  // namespace

PES_GUARDED(141ED2AE0) { Construct(s, 0x142B900D8, 0x18); }  // draw::BigFlag; destructor 0x141ED2B00
PES_GUARDED(141EC23E0) { Construct(s, 0x142B8C130, 0x20); }  // draw::StandsObject; destructor 0x141EC2400
PES_GUARDED(141EADC50) {                                     // draw::GoalNet, one behind each goal
  constexpr uint64_t kState = 0x18;
  constexpr uint32_t kAsCaptured = 2;  // INF: 2 in both nets of the captured match, and nothing seen sets it
  Construct(s, 0x142B66E28, 0x20);
  At<uint32_t>(s.gpr[RCX] + kState) = kAsCaptured;
}
