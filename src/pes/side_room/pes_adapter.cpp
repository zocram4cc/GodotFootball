// Between PES's match and sides.hpp.
#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "sides.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140439E50) X(140A48A10) X(140A489F0) X(140A4DB20)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::AddressOf;
using pes::carrier::Main;
using pes::carrier::Vec3;
using namespace pes::side_room;

constexpr uint64_t kField = 0x2AA8, kBodyPlace = 0x55C, kTarget = 0x12B0;
constexpr uint64_t kTeamKind = 0x6EC, kTeamForward = 0x254, kTeamLines = 0x87D0, kTeamLineMen = 0x8768;
constexpr uint64_t kAskMan = 0, kAskSpot = 4, kAskLine = 0x10, kAskFirst = 0x1C, kAskSecond = 0x28, kAskMarked = 0x36;
constexpr uint64_t kEntryBelow = 0x108;  // seven registers and 0xD0 bytes

// (context, asked, flags) -> the open sides
void OpenSides(PesState& s) {
  enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
  const Numbers& n = kPes;
  const uint64_t context = s.gpr[RCX], asked = s.gpr[RDX];
  const uint8_t flags = uint8_t(s.gpr[R8]);
  s.gpr[RSP] -= kEntryBelow;

  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(context + 0x10));
  const int32_t man = At<int32_t>(asked + kAskMan), asked_line = At<int32_t>(asked + kAskLine);
  const uint32_t player = uint32_t(At<int32_t>(context + 0x10) * 11 + man);
  const uint8_t marked = At<uint8_t>(asked + kAskMarked);
  uint8_t sides = ByPlaceInLine(At<int32_t>(team + kTeamLines + 8 * int64_t(man)), asked_line, At<uint8_t>(team + kTeamLines + 4 + 8 * int64_t(man)),
                                At<uint8_t>(team + kTeamLineMen + 20 * int64_t(asked_line)), At<int32_t>(team + kTeamKind) == 2, marked != 0);

  const int8_t forward = At<int8_t>(team + kTeamForward);
  const float toward = float(forward);
  const Vec3 spot{toward * At<float>(asked + kAskSpot), toward * At<float>(asked + kAskSpot + 4), toward * At<float>(asked + kAskSpot + 8)};
  const Vec3 goal{-At<float>(At<uint64_t>(Main() + kField)), 0.0f, 0.0f};
  float bearing[4] = {};
  CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, AddressOf(bearing), AddressOf(goal), AddressOf(spot));
  sides = BySpot(n, sides, bearing[0], spot.z, flags);

  if (asked_line != 0 || marked != 0) {
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
    const uint64_t plan = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), player);
    float to_target[4] = {};
    const uint64_t way = CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, AddressOf(to_target), body + kBodyPlace, plan + kTarget);
    Going going{};
    going.way = At<float>(way);
    CallFromPesFrame<uint64_t>(s, pes_fn_140A4DB20, AddressOf(bearing), uint32_t(uint8_t(forward)));
    going.team_way = bearing[0];
    const Vec3 target = At<Vec3>(plan + kTarget);
    going.target_x = target.x * toward;
    going.target_z = target.z * toward;
    going.from_target_x = At<float>(body + kBodyPlace) - At<float>(plan + kTarget);
    going.from_target_z = At<float>(body + kBodyPlace + 8) - At<float>(plan + kTarget + 8);
    sides = ByTarget(n, sides, going, At<float>(asked + kAskFirst), At<float>(asked + kAskFirst + 8), At<float>(asked + kAskSecond),
                     At<float>(asked + kAskSecond + 8), flags);
  }
  s.gpr[RSP] += kEntryBelow;
  s.gpr[RAX] = sides;
}

}  // namespace

PES_REPLACE_ANSWERS(14062F8C0, OpenSides, 1)
