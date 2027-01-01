// Between PES's match and rotate.hpp: the buffered rotate (0x140A78BB0).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "rotate.hpp"

#define PES_FUNCTIONS(X) X(140A79B90) X(1408C8220) X(140227930) X(140C6A100) X(140A79180)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x88;  // PES's stack below its caller's: what it calls runs there
// Where on it PES builds what the copy is told, and what it answers.
constexpr uint64_t kTold = 0x20, kDone = 0x48;
constexpr uint64_t kRoomVector = 0x20;

class Room {
 public:
  Room(PesState& s, uint64_t room, uint64_t stack) : s_(s), room_(room), stack_(stack) {}
  int64_t Holds() { return CallFromPesFrame<int64_t>(s_, pes_fn_140A79B90, room_); }
  void Take(uint64_t from, uint64_t to) {
    const uint64_t list = At<uint64_t>(room_ + kRoomVector);
    At<uint64_t>(list + 8) = At<uint64_t>(list);  // emptied
    std::memset(reinterpret_cast<void*>(stack_ + kTold), 0, 0x20);
    At<uint64_t>(stack_ + kTold + 0x20) = list;
    CallFromPesFrame(s_, pes_fn_1408C8220, stack_ + kDone, from, to, stack_ + kTold);
    if (const uint64_t left = At<uint64_t>(stack_ + kDone)) CallFromPesFrame(s_, pes_fn_140227930, left);
  }
  void Move(uint64_t from, uint64_t to, uint64_t into) { CallFromPesFrame(s_, pes_fn_140C6A100, from, to, into); }
  void MoveBytes(uint64_t into, uint64_t from, uint64_t bytes) {
    std::memmove(reinterpret_cast<void*>(into), reinterpret_cast<const void*>(from), bytes);
  }
  uint64_t PutBefore(uint64_t end) {
    const uint64_t list = At<uint64_t>(room_ + kRoomVector), from = At<uint64_t>(list), bytes = At<uint64_t>(list + 8) - from;
    MoveBytes(end - bytes, from, bytes);
    return end - bytes;
  }
  uint64_t PutAt(uint64_t into) {
    const uint64_t list = At<uint64_t>(room_ + kRoomVector), from = At<uint64_t>(list), bytes = At<uint64_t>(list + 8) - from;
    MoveBytes(into, from, bytes);
    return bytes;
  }
  uint64_t RotateWithout(uint64_t first, uint64_t mid, uint64_t last) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A79180, first, mid, last, 0); }

 private:
  PesState& s_;
  const uint64_t room_, stack_;
};

// (first, mid, last, the count before mid, the count after, the side room) -> where the old first is
void Rotate(PesState& s) {
  const uint64_t entry = s.gpr[RSP], first = s.gpr[RCX], mid = s.gpr[RDX], last = s.gpr[R8];
  const int64_t front = int64_t(s.gpr[R9]), back = At<int64_t>(entry + 0x28);
  s.gpr[RSP] = entry - kFrame;
  Room room(s, back && front ? At<uint64_t>(entry + 0x30) : 0, entry - kFrame);
  const uint64_t at = pes::buffered_rotate::Rotate(first, mid, last, front, back, room);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = at;
}

}  // namespace

PES_REPLACE_ANSWERS(140A78BB0, Rotate, 8, {s.gpr[RCX], uint32_t(s.gpr[R8] - s.gpr[RCX])})
