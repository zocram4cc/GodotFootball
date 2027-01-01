// The point in PES's memory: stands for the translated 0x140A6C360.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "limb_point.hpp"

void pes_fn_140A93070(PesState& s);

namespace {

using namespace pes;
using namespace pes::limb_point;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kHeight = 0x58, kJoints = 0x94, kTurns = 0xFC, kTurnSize = 16, kFrame = 8 + 80;

class Reader {
 public:
  Reader(PesState& s, uint64_t body) : s_(s), body_(body) {}
  float Height() const { return At<float>(body_ + kHeight); }
  carrier::Vec3 Joint(bool second) const { return At<carrier::Vec3>(body_ + kJoints + second * sizeof(carrier::Vec3)); }
  carrier::Vec3 TurnedAsTheLimb(bool second, carrier::Vec3 offset) {
    carrier::Vec3 room{};
    return At<carrier::Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A93070, body_ + kTurns + second * kTurnSize,
                                                        carrier::AddressOf(room), carrier::AddressOf(offset)));
  }

 private:
  PesState& s_;
  uint64_t body_;
};

// (the man's body, room for the point, which of the two); answers the room
void PlaceThePoint(PesState& s) {
  const uint64_t body = s.gpr[RCX], out = s.gpr[RDX], entry = s.gpr[RSP];
  const bool second = uint8_t(s.gpr[R8]) != 0;
  s.gpr[RSP] = entry - kFrame;
  Reader he(s, body);
  At<carrier::Vec3>(out) = PointOnTheLimb(he, Numbers{}, second);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(140A6C360, PlaceThePoint, 8, {s.gpr[RDX], 12})
