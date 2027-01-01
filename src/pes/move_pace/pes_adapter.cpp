// Between PES's match and pace.hpp: 0x1406B8E40 (the object, room for two numbers and a third) answers a byte.
#include <cstdint>
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "pace.hpp"

#define PES_FUNCTIONS(X) \
  X(140439E50) X(1406B0ED0) X(1406BA6C0) X(1407007B0) X(1407028A0) X(141794410) X(141E532D0) X(141EB50B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::move_pace;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x168;  // PES's stack below its caller's; the locals below lie where PES has them
constexpr uint64_t kShows = 0x3725, kMover = 0xAB8, kMoverData = 0xAC0, kPlayer = 0x3530, kOwnFrame = 0x20;
constexpr uint64_t kWhole = 0x2780, kDone = 0x277C, kValueA = 0x27C0, kValueB = 0x27C4;
constexpr uint64_t kAskKind = 0x20, kAskGroup = 0x28;  // of the mover's table of functions
constexpr uint64_t kFourOnes = 0x1425DE000;            // 16 bytes of the program

uint64_t Ask(PesState& s, uint64_t object, uint64_t which) {
  return CallFromPesFrame<uint64_t>(s, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(object) + which)).fn, object);
}

class Move {
 public:
  Move(PesState& s, uint64_t self, uint64_t first, uint64_t second, uint64_t third, uint64_t frame)
      : s_(s), self_(self), first_(first), second_(second), third_(third), frame_(frame) {}

  void LookAtItsVector() { vector_ = CallFromPesFrame<uint64_t>(s_, pes_fn_141EB50B0, self_, frame_ + 0x60, 1); }
  float VectorLength() const {
    float v[3];
    std::memcpy(v, reinterpret_cast<const void*>(vector_), sizeof(v));
    return Length(v[0], v[1], v[2]);
  }
  float TicksPerSecond() { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  void SetFirst(float v) { At<float>(first_) = v; }
  void SetSecond(float v) { At<float>(second_) = v; }
  float SetValueA() const { return At<float>(self_ + kValueA); }
  float SetValueB() const { return At<float>(self_ + kValueB); }
  float Whole() const { return At<float>(self_ + kWhole); }
  float Done() const { return At<float>(self_ + kDone); }
  void AddNothing() {
    At<float>(first_) = At<float>(first_) + 0.f;
    At<float>(second_) = At<float>(second_) + 0.f;
  }
  void SetThird() { At<uint32_t>(third_) = At<uint32_t>(self_ + kOwnFrame); }

 private:
  PesState& s_;
  const uint64_t self_, first_, second_, third_, frame_;
  uint64_t vector_ = 0;
};

bool Nothing(uint64_t first, uint64_t second) {
  At<uint32_t>(first) = 0;
  At<uint32_t>(second) = 0;
  return false;
}

// The object is showing its movement (+0x3725): PES hands it to its player, which fills the two numbers itself.
bool ByThePlayer(PesState& s, uint64_t entry, uint64_t frame, uint64_t self, uint64_t first, uint64_t second) {
  const uint64_t mover = self + kMover;
  const uint64_t data = CallFromPesFrame<uint64_t>(s, pes_fn_1406B0ED0, self);
  const uint64_t fifth = At<uint32_t>(entry + 0x28), sixth = At<uint64_t>(entry + 0x30), seventh = At<uint64_t>(entry + 0x38);
  At<uint64_t>(frame + 0x70) = mover;
  At<uint64_t>(frame + 0x80) = self;
  At<uint64_t>(frame + 0x78) = self + kMoverData;
  std::memset(reinterpret_cast<void*>(frame + 0xA0), 0, 16);
  At<uint64_t>(frame + 0x88) = data;
  At<uint16_t>(frame + 0x90) = 0;
  At<uint64_t>(frame + 0x94) = 0;
  At<uint32_t>(frame + 0x9C) = 0;
  At<uint64_t>(frame + 0xB4) = 0;
  At<uint32_t>(frame + 0xBC) = 0;
  CallFromPesFrame(s, pes_fn_1406BA6C0, frame + 0x90, mover, data, self + kMoverData);
  At<uint32_t>(frame + 0xB0) = At<uint32_t>(self + kOwnFrame);
  At<uint32_t>(frame + 0xC0) = 0;
  At<uint64_t>(frame + 0xC4) = 1;
  At<uint64_t>(frame + 0xCC) = 0;
  At<uint32_t>(frame + 0xD4) = 0;
  const float angle = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, entry + 8, seventh, sixth));
  CallFromPesFrame(s, pes_fn_1407028A0, frame + 0x70, fifth, 0, 1, angle, angle, 1.f, seventh);
  std::memcpy(reinterpret_cast<void*>(frame + 0xE0), reinterpret_cast<const void*>(kFourOnes), 16);
  At<uint32_t>(frame + 0xF0) = 0;
  At<uint32_t>(frame + 0xF4) = 1;
  At<uint64_t>(frame + 0xF8) = 10;
  At<uint64_t>(frame + 0x50) = 0;
  At<uint32_t>(frame + 0x58) = 1;
  At<uint64_t>(frame + 0x40) = 0;
  At<uint32_t>(frame + 0x48) = 1;
  CallFromPesFrame(s, pes_fn_1407007B0, self + kPlayer, frame + 0x60, frame + 0x70, frame + 0x50, frame + 0x40, frame + 0xE0);
  CallFromPesFrame(s, pes_fn_141794410, self + kPlayer, frame + 0x70, frame + 0x60, first, second, 0);
  return true;
}

void MovePaceReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP], frame = entry - kFrame;
  const uint64_t self = s.gpr[RCX], first = s.gpr[RDX], second = s.gpr[R8], third = s.gpr[R9];
  s.gpr[RSP] = frame;
  bool got;
  if (At<uint8_t>(self + kShows)) {
    got = ByThePlayer(s, entry, frame, self, first, second);
  } else {
    const uint64_t mover = self + kMover;
    const uint8_t kind = At<uint8_t>(Ask(s, mover, kAskKind));  // it answers with where the kind stands
    // PES asks the group anew for each it compares with
    const bool known = int32_t(Ask(s, mover, kAskGroup)) == kNumbers.group_a || int32_t(Ask(s, mover, kAskGroup)) == kNumbers.group_b ||
                       int32_t(Ask(s, mover, kAskGroup)) == kNumbers.group_c;
    if (known && kind < kNumbers.kinds) {
      Move move(s, self, first, second, third, frame);
      Reckon(move, kind);
      got = true;
    } else {
      got = Nothing(first, second);
    }
  }
  s.gpr[RSP] = entry;
  s.gpr[RAX] = got;
}

}  // namespace

PES_REPLACE_ANSWERS(1406B8E40, MovePaceReplaced, 1, {s.gpr[RDX], 4}, {s.gpr[R8], 4}, {s.gpr[R9], 4})
