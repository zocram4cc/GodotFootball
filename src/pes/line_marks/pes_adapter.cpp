// Between PES's match and marks.hpp. 0x140A7B7A0: (record, analysis, events, team records, per-side objects, match, bodies, men).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "marks.hpp"

#define PES_FUNCTIONS(X) X(140A3E880) X(140A62F20) X(140A60300) X(140A4C6E0) X(140A6C270) X(140A6C360)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::line_marks::Vec3;

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kBelow = 0x188;  // four registers and 0x168 bytes
// In that frame: the place, the man's name, whom the event names, and room for the places worked out.
constexpr uint64_t kBestAt = 0x20, kNameAt = 0x30, kEventAt = 0x40, kRoomAt = 0x58, kRoom2At = 0x88;
constexpr uint64_t kTeamForward = 0x254, kTheirLine = 0x44, kLineBytes = 0x14, kOnPitch = 0x1748, kBody = 0x55C, kMasks = 0x4C,
                   kPlaces = 0x6C, kLinesUsed = 0x174;

class Man final : public pes::line_marks::Man {
 public:
  Man(PesState& s, uint64_t slot) : s_(s), slot_(slot) {}
  bool Further(int k, Vec3& best, int8_t forward) override {
    constexpr uint64_t kHeld[] = {196, 112, 148, 160, 0, 0, 0, 0, 124, 136};
    const uint64_t room = s_.gpr[RSP] + (k < 6 ? kRoomAt : kRoom2At);
    const bool worked_out = k >= 4 && k < 8;
    const int which = k & 1;  // of the two of a kind
    auto ahead = [&](uint64_t out) {
      return CallFromPesFrame<uint64_t>(s_, k < 6 ? pes_fn_140A6C270 : pes_fn_140A6C360, At<uint64_t>(slot_), out, uint8_t(which));
    };
    const uint64_t at = worked_out ? ahead(room + which * 24) : At<uint64_t>(slot_) + kHeld[k];
    if (!CallFromPesFrame<bool>(s_, pes_fn_140A4C6E0, pes::shape::AddressOf(best), at, uint8_t(forward), 0.0f)) return false;
    // A place worked out is worked out again to be taken.
    best = At<Vec3>(worked_out ? ahead(room + which * 24 + 12) : At<uint64_t>(slot_) + kHeld[k]);
    return true;
  }

 private:
  PesState& s_;
  const uint64_t slot_;
};

void Marks(PesState& s) {
  const uint64_t record = s.gpr[RCX], analysis = s.gpr[RDX], events = s.gpr[R8], teams = s.gpr[R9];
  const uint64_t sides = s.rd(s.gpr[RSP] + 0x28, 8), match = s.rd(s.gpr[RSP] + 0x30, 8), bodies = s.rd(s.gpr[RSP] + 0x38, 8),
                 men = s.rd(s.gpr[RSP] + 0x40, 8);
  s.gpr[RSP] -= kBelow;
  const uint64_t latest = At<uint64_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A3E880, events));
  const int32_t side = int32_t(latest);
  if (side < 2) {
    const uint8_t forward = At<uint8_t>(At<uint64_t>(teams + int64_t(side) * 8) + kTeamForward);
    if (forward != 0) {
      const int other = uint32_t(side) <= 1 ? side == 0 : 0;
      const float line = At<float>(analysis + kTheirLine + kLineBytes * other);
      At<uint64_t>(s.gpr[RSP] + kEventAt) = latest;
      At<uint64_t>(s.gpr[RSP] + kBelow + 0x38) = bodies - men;  // PES keeps it in its caller's seventh argument slot
      for (int k = 0; k < 11; ++k) {
        const uint32_t man = uint32_t(side * 11 + k);
        const uint64_t object = At<uint64_t>(sides + int64_t(side) * 8);
        At<uint64_t>(s.gpr[RSP] + kNameAt) = CallFromPesFrame<uint64_t>(s, pes_fn_140A62F20, object, man);
        if (CallFromPesFrame<bool>(s, pes_fn_140A60300, s.gpr[RSP] + kNameAt, s.gpr[RSP] + kEventAt)) continue;
        if (man > 21 || At<uint8_t>(match + kOnPitch + int64_t(side) * 11 + k) == 0) continue;
        const int64_t slot = int64_t(side) * 88 + k * 8;
        Vec3& best = At<Vec3>(s.gpr[RSP] + kBestAt);
        Man asked(s, men + slot);
        const Vec3 now = At<Vec3>(At<uint64_t>(bodies + slot) + kBody);
        const auto mark = pes::line_marks::Judge(asked, int8_t(forward), line, now, best);
        if (mark != pes::line_marks::kNone) At<uint32_t>(record + kMasks + (int64_t(side) * 4 + mark) * 4) |= 1u << (man & 31);
        At<Vec3>(record + kPlaces + int64_t(side) * 132 + 12 * k) = best;
      }
      At<float>(record + kLinesUsed + int64_t(side) * 4) = line;
    }
  }
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(140A7B7A0, Marks, {s.gpr[RCX] + kMasks, 0x130}, {s.gpr[RSP] + 0x38, 8})
