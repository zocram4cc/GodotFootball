// Between PES's match and rules.hpp: 0x140678F10, asked by 0x140677700.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(140A57720) X(14046F230) X(140A76240) X(140A4D350) X(140A57450) X(1404A53E0) X(140A6CF70) X(140A8FF10) X(140A3E190)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Vec3;
using namespace pes::meet_code;

enum { RAX = 0, RCX = 1, RSP = 4 };

constexpr uint64_t kAboutMan = 0x0, kAboutBody = 0x8, kAboutTeamOfSide = 0x18, kAboutAngles = 0x40, kAboutUnknown48 = 0x48, kAboutBall = 0x58,
                   kAboutPlayer = 0x60, kAboutLate = 0x64;
constexpr uint64_t kAngleOfMan = 0x247D4, kTeamSwitch = 0x255, kBodyKind = 0x20, kBodyPlace = 0x55C, kAction = 0x5D0, kStateByte = 0x40;

uint32_t Code(PesState& s, uint64_t about) {
  const int32_t player = At<int32_t>(about + kAboutPlayer);
  const uint64_t team = At<uint64_t>(about + kAboutTeamOfSide + (player >= kTeamSize && player < kPlayers ? 8 : 0));
  const uint64_t angles = At<uint64_t>(about + kAboutAngles), ball = At<uint64_t>(about + kAboutBall);
  const uint64_t unknown48 = At<uint64_t>(about + kAboutUnknown48), man = At<uint64_t>(about + kAboutMan);
  const uint64_t body = At<uint64_t>(about + kAboutBody);
  uint32_t code = At<uint8_t>(team + kTeamSwitch) ? kNumbers.with_switch : kNumbers.without_switch;
  const float angle = At<float>(angles + int64_t(player) * 4 + kAngleOfMan);

  float room[4] = {};
  CallFromPesFrame(s, pes_fn_14046F230, CallFromPesFrame<uint64_t>(s, pes_fn_140A57720, ball), AddressOf(room));
  if (Against(room[0], angle)) code |= kNumbers.from_behind_bit;

  if (At<uint32_t>(man + kAction) == 5) {
    const uint64_t spot = CallFromPesFrame<uint64_t>(s, pes_fn_140A76240, man);
    const uint32_t frame = CallFromPesFrame<uint32_t>(s, pes_fn_140A4D350, ball, spot);
    Vec3 a{};
    const uint64_t velocity = CallFromPesFrame<uint64_t>(s, pes_fn_140A57450, ball, AddressOf(a), frame);
    const float heading =
        At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_1404A53E0, AddressOf(room), velocity));
    const uint64_t at = CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, frame);
    if (CallFromPesFrame<bool>(s, pes_fn_140A8FF10, man + kBodyPlace, at, heading, kNumbers.behind_share, kNumbers.reach, kNumbers.reach))
      code |= kNumbers.on_the_way_bit;
  }

  code |= BitsOfKind(At<int32_t>(body + kBodyKind));
  const uint64_t state = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, unknown48, 0u);
  code = BitsOfState(code, At<uint8_t>(state + kStateByte));
  if (At<uint8_t>(about + kAboutLate)) code |= kNumbers.late_bit;
  return code;
}

void Ask(PesState& s) {
  constexpr uint64_t kBelow = 0x98;  // two registers and 0x88 bytes
  const uint64_t about = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  const uint32_t code = Code(s, about);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = code;
}

}  // namespace

PES_REPLACE_ANSWERS(140678F10, Ask, 4)
