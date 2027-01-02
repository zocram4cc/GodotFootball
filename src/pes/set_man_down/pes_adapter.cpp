// Between PES's match and down.hpp: 0x1409232C0, (his motion object, a place or none, a heading or a negative number).
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "down.hpp"

#define PES_FUNCTIONS(X)                                                                                                    \
  X(140A48A30) X(140931F90) X(140921B20) X(140A57800) X(140922590) X(1417B2A20) X(141B55B10) X(140A76270) X(141EB5B30)      \
  X(141EB56D0) X(1409F2620) X(1406EE6A0) X(140A6CA60) X(141EBD7E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::set_man_down;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x88, kBallAt = 0x40, kDirectionByte = 0x90;  // from its stack pointer
constexpr uint64_t kNumberAbove = 0x20;                                  // in its caller's room
constexpr uint64_t kMan = 0x18, kPlaceGiven = 0x624, kPlaceKept = 0x630, kPlaceReckoned = 0xACA0, kHeading = 0x61C, kHeadingKept = 0x620,
                   kHeadingOther = 0x6AC, kIsLeft = 0xC76D, kDone = 0x95C, kPart = 0x4BE0, kParts = 0x5490, kPartBytes = 0x19E0,
                   kNumber = 0xACC4, kUnknown7D8 = 0x7D8, kUnknown7E0 = 0x7E0, kBody = 0xC8, kClearedByte = 0xACD0, kClearedOne = 0x960,
                   kClearedOther = 0xA364, kTail = 0x1A280, kTeamDirection = 0x254, kMatchOnPitch = 0x1748, kMatchState = 0x1775;

template <typename Result = void, typename... Arguments>
Result Ask(PesState& s, void (*function)(PesState&), Arguments... arguments) {
  return CallFromPesFrame<Result>(s, function, arguments...);
}

void SetDown(PesState& s, uint64_t self, uint64_t given, float heading, uint64_t entry, uint64_t match, uint64_t team) {
  const uint64_t stack = entry - kFrame;
  At<uint8_t>(self + kDone) = 1;
  Ask(s, pes_fn_140931F90, self + kPart, 1);
  for (int nth = 0; nth < 3; ++nth) Ask(s, pes_fn_140921B20, self + kParts + nth * kPartBytes);
  Vec3& place = At<Vec3>(self + kPlaceGiven);
  if (given != 0) {
    place = At<Vec3>(given);
  } else {
    place = At<Vec3>(self + kPlaceReckoned);
    const int32_t man = At<int32_t>(self + kMan);
    if (!(uint32_t(man) <= 21 && At<uint8_t>(match + int64_t(man) + kMatchOnPitch) != 0)) place = PlaceOffThePitch(man);
  }
  At<Vec3>(self + kPlaceKept) = place;

  float& kept = At<float>(self + kHeading);
  if (0 > heading) {
    At<float>(entry + kNumberAbove) = At<float>(self + kNumber);
    At<uint8_t>(stack + kDirectionByte) = At<uint8_t>(team + kTeamDirection);
    const uint64_t other = At<uint64_t>(self + kUnknown7E0);
    const uint64_t ball_place = Ask<uint64_t>(s, pes_fn_140A57800, At<uint64_t>(stack + kBallAt));
    kept = At<float>(Ask<uint64_t>(s, pes_fn_140922590, stack + kBallAt, self + kMan, stack + kDirectionByte, self + kPlaceGiven, ball_place,
                                   entry + kNumberAbove, other));
  } else {
    kept = OnceAround(heading);
  }
  At<float>(self + kHeadingKept) = kept;
  if (At<uint8_t>(match + kMatchState) == kPes.held_state) {
    Ask(s, pes_fn_1417B2A20, stack + kDirectionByte);
    kept = 0;
    At<float>(self + kHeadingKept) = kept;
    Ask(s, pes_fn_141B55B10, stack + kDirectionByte);
  }
  At<float>(self + kHeadingOther) = kept;
  Ask(s, pes_fn_140A76270, self + kBody);
  if (At<uint64_t>(self + kUnknown7D8) != 0) {
    Ask(s, pes_fn_141EB5B30, At<uint64_t>(self + kUnknown7D8), self + kPlaceGiven, 0);
    Ask(s, pes_fn_141EB56D0, At<uint64_t>(self + kUnknown7D8), self + kHeading, 0);
    const uint64_t one = At<uint64_t>(self + kUnknown7E0), body = At<uint64_t>(self + kUnknown7D8);
    const uint32_t made = Ask<uint32_t>(s, pes_fn_1409F2620, one, self + kMan, 1);
    Ask(s, pes_fn_1406EE6A0, body, made);
    Ask(s, pes_fn_140A6CA60, self + kBody, At<float>(At<uint64_t>(self + kUnknown7D8) + 0x960));
  }
  At<uint8_t>(self + kClearedByte) = 0;
}

void SetTheManDown(PesState& s) {
  const uint64_t entry = s.gpr[RSP], self = s.gpr[RCX], given = s.gpr[RDX];
  const float heading = s.x_f32(2);
  s.gpr[RSP] = entry - kFrame;
  At<uint64_t>(entry - kFrame + kBallAt) = At<uint64_t>(Main() + kMainBall);
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const int32_t man = At<int32_t>(self + kMan);
  const uint64_t team = Ask<uint64_t>(s, pes_fn_140A48A30, Main(), uint32_t(man >= 11 && man < 22));
  if (At<uint8_t>(self + kIsLeft) == 0) SetDown(s, self, given, heading, entry, match, team);
  At<int32_t>(self + kClearedOne) = 0;
  At<int32_t>(self + kClearedOther) = 0;
  s.gpr[RSP] = entry;
  s.gpr[RCX] = self + kTail;  // PES jumps to it
  pes_fn_141EBD7E0(s);
}

}  // namespace

PES_REPLACE_ORDERS(1409232C0, SetTheManDown, {s.gpr[RCX] + kHeading, 0x20}, {s.gpr[RCX] + kHeadingOther, 4}, {s.gpr[RCX] + kDone, 1}, {s.gpr[RCX] + kClearedOne, 4},
                   {s.gpr[RCX] + kClearedOther, 4}, {s.gpr[RCX] + kClearedByte, 1})
