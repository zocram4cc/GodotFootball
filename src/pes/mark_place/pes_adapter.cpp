// Between PES's match and place.hpp.
#include <cstddef>

#include "../pes_replace.hpp"
#include "place.hpp"

namespace {

using pes::At;
using pes::mark_place::PlaceMarkers;
using pes::marking::Marking;
using pes::marking::Side;
using pes::carrier::Vec3;

enum Register { RCX = 1, RDX = 2, RAX = 0, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFifth = 0x28;  // the fifth argument, above the return address and the four home slots
constexpr uint64_t kTeamPlaces = 0x584, kTeamSeen = 0x608, kPlacesBytes = 12 * pes::defence::kTeamSize, kSeenBytes = pes::defence::kTeamSize;

// (record, side, team, period, phase)
void Place(PesState& s) {
  constexpr uint64_t kBelow = 0xF8;  // six registers and 0xC8 bytes
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8];
  const uint32_t period = uint32_t(s.gpr[R9]), phase = uint32_t(s.rd(s.gpr[RSP] + kFifth, 4));
  s.gpr[RSP] -= kBelow;
  PlaceMarkers(s, marking, side, team, period, phase);
  s.gpr[RSP] += kBelow;
}
// (record, place, side, team, man) -> place
void ChoosePlace(PesState& s) {
  constexpr uint64_t kBelow = 0x288;  // eight registers and 0x248 bytes
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const uint64_t out = s.gpr[RDX];
  const Side& side = At<const Side>(s.gpr[R8]);
  const uint64_t team = s.gpr[R9];
  const uint32_t man = uint32_t(s.rd(s.gpr[RSP] + kFifth, 4));
  s.gpr[RSP] -= kBelow;
  pes::mark_place::Choose(s, marking, side, team, man, At<Vec3>(out));
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = out;
}
// (record, side, team, man, ahead, rate, flag, x, place x, place z, danger) -> x
void Blend_(PesState& s) {
  constexpr uint64_t kBelow = 0x168;  // one register and 0x160 bytes
  constexpr uint64_t kSlot = 8;
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[R9]);
  const uint64_t stack = s.gpr[RSP];
  const auto real = [&](int n) { return std::bit_cast<float>(uint32_t(s.rd(stack + kFifth + n * kSlot, 4))); };
  const uint64_t ahead = s.rd(stack + kFifth, 8), flag_cell = stack + kFifth + 2 * kSlot;
  const float rate = real(1), spot = real(3), place_x = real(4), place_z = real(5);
  const bool flag = s.rd(flag_cell, 1) != 0;
  s.gpr[RSP] -= kBelow;
  const float x = pes::mark_place::BlendAlong(s, marking, side, team, man, ahead, rate, flag, flag_cell, spot, place_x, place_z);
  s.gpr[RSP] += kBelow;
  s.xmm[0][0] = std::bit_cast<uint32_t>(x);
  s.xmm[0][1] = 0;
}
// (record, side, team, man, target, rate, z, x, z cell, place x, spare, danger)
void Across(PesState& s) {
  constexpr uint64_t kBelow = 0x158;  // four registers and 0x138 bytes
  constexpr uint64_t kSlot = 8;
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[R9]);
  const uint64_t stack = s.gpr[RSP];
  const auto real = [&](int n) { return std::bit_cast<float>(uint32_t(s.rd(stack + kFifth + n * kSlot, 4))); };
  const uint64_t target = s.rd(stack + kFifth, 8);
  float& x = At<float>(s.rd(stack + kFifth + 3 * kSlot, 8));
  float& z_cell = At<float>(s.rd(stack + kFifth + 4 * kSlot, 8));
  const float rate = real(1), z = real(2);
  const bool danger = real(7) != 0;
  s.gpr[RSP] -= kBelow;
  pes::mark_place::BlendAcross(s, marking, side, team, man, target, rate, z, x, z_cell, danger);
  s.gpr[RSP] += kBelow;
}
// (record, side, team, man cell, target cell, frames, spare, danger) -> rate
void Rate_(PesState& s) {
  constexpr uint64_t kBelow = 0x138;  // seven registers and 0x100 bytes
  constexpr uint64_t kSlot = 8;
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8], man = s.gpr[R9], stack = s.gpr[RSP];
  const uint64_t target = s.rd(stack + kFifth, 8);
  float& cell = At<float>(stack + kFifth + kSlot);
  const float frames = cell;
  const bool danger = s.rd(stack + kFifth + 3 * kSlot, 1) != 0;
  s.gpr[RSP] -= kBelow;
  const float rate = pes::mark_place::Rate(s, side, team, man, target, frames, cell, danger);
  s.gpr[RSP] += kBelow;
  s.xmm[0][0] = std::bit_cast<uint32_t>(rate);
  s.xmm[0][1] = 0;
}
// (side, man, target, rate)
void FreeKickRate(PesState& s) {
  constexpr uint64_t kBelow = 0x48;  // one register and 0x40 bytes
  const Side& side = At<const Side>(s.gpr[RCX]);
  const uint32_t man = uint32_t(s.gpr[RDX]), target = uint32_t(s.gpr[R8]);
  float& rate = At<float>(s.gpr[R9]);
  s.gpr[RSP] -= kBelow;
  pes::mark_place::RateAtAFreeKick(s, side, man, target, rate);
  s.gpr[RSP] += kBelow;
}
// (side, target cell, rate)
void ThrowInRate(PesState& s) {
  constexpr uint64_t kBelow = 0x48;  // one register and 0x40 bytes
  const Side& side = At<const Side>(s.gpr[RCX]);
  const uint64_t target = s.gpr[RDX];
  float& rate = At<float>(s.gpr[R8]);
  s.gpr[RSP] -= kBelow;
  pes::mark_place::RateAtAThrowIn(s, side, target, rate);
  s.gpr[RSP] += kBelow;
}
// (record, side, team, man cell, back line x) -> x
void Depth(PesState& s) {
  constexpr uint64_t kBelow = 0x158;  // seven registers and 0x120 bytes
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8], man = s.gpr[R9];
  const float back = std::bit_cast<float>(uint32_t(s.rd(s.gpr[RSP] + kFifth, 4)));
  s.gpr[RSP] -= kBelow;
  const float x = pes::mark_place::FormationDepth(s, side, team, man, back);
  s.gpr[RSP] += kBelow;
  s.xmm[0][0] = std::bit_cast<uint32_t>(x);
  s.xmm[0][1] = 0;
}
// (side) -> x
void BackLine(PesState& s) {
  constexpr uint64_t kBelow = 0x38;  // one register and 0x30 bytes
  const Side& side = At<const Side>(s.gpr[RCX]);
  s.gpr[RSP] -= kBelow;
  const float x = pes::mark_place::BackLineNow(s, side);
  s.gpr[RSP] += kBelow;
  s.xmm[0][0] = std::bit_cast<uint32_t>(x);
  s.xmm[0][1] = 0;
}
// (side) -> whether
void JustTaken(PesState& s) {
  constexpr uint64_t kBelow = 0x28;  // one register and 0x20 bytes
  const Side& side = At<const Side>(s.gpr[RCX]);
  s.gpr[RSP] -= kBelow;
  const bool taken = pes::mark_place::SetKickJustTaken(s, side);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = taken;
}
// (side, man, x, z)
void CornerPlace(PesState& s) {
  constexpr uint64_t kBelow = 0x78;  // one register and 0x70 bytes
  const Side& side = At<const Side>(s.gpr[RCX]);
  const uint32_t man = uint32_t(s.gpr[RDX]);
  float& x = At<float>(s.gpr[R8]);
  float& z = At<float>(s.gpr[R9]);
  s.gpr[RSP] -= kBelow;
  pes::mark_place::PlaceForTheirCornerTaker(s, side, man, x, z);
  s.gpr[RSP] += kBelow;
}
// (record, side, team, man, target) -> whether seen
void See(PesState& s) {
  constexpr uint64_t kBelow = 0x88;  // three registers and 0x70 bytes
  const uint64_t team = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[R9]), target = uint32_t(s.rd(s.gpr[RSP] + kFifth, 4));
  s.gpr[RSP] -= kBelow;
  const bool seen = pes::mark_place::Sees(s, team, man, target);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = seen;
}
// (record, side, k, target, place)
void Keep(PesState& s) {
  constexpr uint64_t kBelow = 0x78;  // one register and 0x70 bytes
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const int k = int(s.gpr[R8]);
  const uint32_t target = uint32_t(s.gpr[R9]);
  const Vec3& place = At<const Vec3>(s.rd(s.gpr[RSP] + kFifth, 8));
  s.gpr[RSP] -= kBelow;
  pes::mark_place::Remember(s, marking, k, target, place);
  s.gpr[RSP] += kBelow;
}
// (record, side, team, man, target)
void Follow(PesState& s) {
  constexpr uint64_t kBelow = 0xA8;  // five registers and 0x80 bytes
  const Marking& marking = At<const Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[R9]), target = uint32_t(s.rd(s.gpr[RSP] + kFifth, 4));
  s.gpr[RSP] -= kBelow;
  pes::mark_place::FollowTheRun(s, marking, side, team, man, target);
  s.gpr[RSP] += kBelow;
}
// (record, side, team, man, target)
void Keeping(PesState& s) {
  constexpr uint64_t kBelow = 0x168;  // seven registers and 0x130 bytes
  const Marking& marking = At<const Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[R9]), target = uint32_t(s.rd(s.gpr[RSP] + kFifth, 4));
  s.gpr[RSP] -= kBelow;
  pes::mark_place::WithTheBall(s, marking, side, team, man, target);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(140628400, Place, {s.gpr[RCX], sizeof(Marking)}, {s.gpr[R8] + kTeamPlaces, kPlacesBytes}, {s.gpr[R8] + kTeamSeen, kSeenBytes})
PES_REPLACE_ANSWERS(140623750, ChoosePlace, 8, {s.gpr[RCX], sizeof(Marking)}, {s.gpr[RDX], sizeof(Vec3)}, {s.gpr[R9] + 0x613, 11},
                    {s.gpr[R9] + 0xB8C4, 11}, {s.gpr[R9] + 0xB834, 44}, {s.gpr[RSP] + kFifth, 4, true})
PES_REPLACE(1406276B0, Across, {s.rd(s.gpr[RSP] + kFifth + 24, 8), 4}, {s.rd(s.gpr[RSP] + kFifth + 32, 8), 4}, {s.gpr[RSP] + kFifth + 16, 4, true},
            {s.gpr[RSP] + kFifth + 32, 8, true})
PES_REPLACE_ANSWERS_A_FLOAT(1406216A0, Rate_, {s.gpr[RSP] + kFifth + 8, 4, true})
PES_REPLACE(1406213B0, FreeKickRate, {s.gpr[R9], 4})
PES_REPLACE(140621550, ThrowInRate, {s.gpr[R8], 4})
PES_REPLACE_ANSWERS_A_FLOAT(140622A80, Depth, {s.gpr[RSP] + kFifth, 4, true})
PES_REPLACE_ANSWERS_A_FLOAT(140625A70, BackLine, )
PES_REPLACE_ANSWERS(140625B60, JustTaken, 1, )
PES_REPLACE(1406228E0, CornerPlace, {s.gpr[R8], 4}, {s.gpr[R9], 4})
PES_REPLACE_ANSWERS_A_FLOAT(140625E00, Blend_, {s.gpr[RSP] + kFifth + 16, 8, true})
PES_REPLACE_ANSWERS(140625BF0, See, 1, {s.gpr[R8] + kTeamSeen, kSeenBytes})
PES_REPLACE(1406291F0, Keep, {s.gpr[RCX], sizeof(Marking)})
// PES uses the place of the last argument up as room of its own.
PES_REPLACE(140628980, Follow, {s.gpr[R8] + kTeamPlaces, kPlacesBytes}, {s.gpr[RSP] + kFifth, 4, true})
PES_REPLACE(140628C80, Keeping, {s.gpr[R8] + kTeamPlaces, kPlacesBytes})
