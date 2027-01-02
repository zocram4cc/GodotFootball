// 0x14092E7E0 against PES's match. Only this file knows PES's calling convention and addresses.
#include "../ball_flight/pes_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

// PES's functions this calls.
#define PES_FUNCTIONS(X)                                                                                                          \
  X(140A48A30) X(1409F5530) X(140A3C8F0) X(1423E7FD0) X(140A43180) X(140A44070) X(140A60F00) X(140A610B0) X(140A43170) X(1405D06C0) \
  X(1406B4470) X(1408B4560) X(1406B44F0) X(1406B3F70) X(1406B3DB0) X(1406B3E40) X(1406B3EE0) X(1406B43E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

namespace stand = pes::restart_stand;
using namespace pes::shape;
using pes::At;
using pes::CallFromPesFrame;
using pes::ball_flight::Vec3;

enum { RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kMainMatch = 0x270, kMainPitch = 0x2AA8, kMainPad = 0x3B0;
constexpr uint64_t kMan = 0x18, kTurned = 0x6D4, kMover = 0x7D8, kBodyOf = 0x7E0, kTarget = 0xACA0, kPlan = 0xACB8, kFacing = 0xACC4;
constexpr uint64_t kTeamRunKind = 0xA2A0, kTeamNamedMan = 0x88D8, kTeamAttackByte = 0x254;
constexpr uint64_t kMatchSpotX = 0x155C, kMatchSpotZ = 0x1564, kMatchSpotOfKind2 = 0x1568, kMatchKickOffStep = 0x1480, kMatchTaker = 0x173C,
                   kMatchSecond = 0x1740;

// (the man's object, is he to be placed)
void Stand(PesState& s) {
  const uint64_t self = s.gpr[RCX];
  const uint8_t place_him = uint8_t(s.gpr[RDX]);
  const uint64_t entry = s.gpr[RSP], base = entry - 0x98, vec = base + 0x40, value = entry + 8, slot = entry + 0x10;
  At<uint8_t>(slot) = place_him;
  s.gpr[RSP] = base;
  const int32_t man = At<int32_t>(self + kMan);
  const uint32_t side = man >= 11 && man < 22 ? 1 : 0;
  const int in_team = uint32_t(man) <= 21 ? man % kTeamSize : 0;
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t plan = self + kPlan, body = At<uint64_t>(self + kBodyOf), facing = self + kFacing;
  const uint64_t pitch = At<uint64_t>(Main() + kMainPitch), pad = At<uint64_t>(Main() + kMainPad);
  At<uint8_t>(self + kTurned) = 0;
  const uint64_t target = CallFromPesFrame<uint64_t>(s, pes_fn_1409F5530, vec, self + kMan, plan, body);
  if (target != self + kTarget) At<Vec3>(self + kTarget) = At<Vec3>(target);

  const auto pad_turns_him = [&] {
    return pad != 0 && CallFromPesFrame<bool>(s, pes_fn_1423E7FD0, pad) && CallFromPesFrame<bool>(s, pes_fn_140A43180, pad, At<uint32_t>(self + kMan));
  };
  // PES asks the pad's kind anew for each number it compares it with.
  const auto kind_is = [&] {
    return CallFromPesFrame<int32_t>(s, pes_fn_140A60F00, CallFromPesFrame<uint64_t>(s, pes_fn_140A44070, pad));
  };
  const auto pad_holds_him = [&] {
    return CallFromPesFrame<int32_t>(s, pes_fn_140A610B0, CallFromPesFrame<uint64_t>(s, pes_fn_140A44070, pad)) == At<int32_t>(self + kMan);
  };
  const auto pads_way = [&] { return CallFromPesFrame<float>(s, pes_fn_140A43170, pad, At<uint32_t>(self + kMan)); };
  const auto by_the_pad = [&] {
    if (kind_is() == 5 || kind_is() == 4 || kind_is() == 3) return !pad_holds_him();
    if (kind_is() != 2) return true;
    return !pad_holds_him();
  };

  if (At<uint8_t>(slot) != 0 && At<int32_t>(match + kMatchPlay) != kInPlay) {
    if (!CallFromPesFrame<bool>(s, pes_fn_140A3C8F0, match, At<uint32_t>(self + kMan))) {
      if (At<int32_t>(team + kTeamRunKind + 4 * in_team) != stand::kKindWithAPlace) {
        if (pad_turns_him() && by_the_pad()) {
          const float way = stand::Circle(pads_way());
          CallFromPesFrame<void>(s, pes_fn_1405D06C0, facing, way);
        }
      } else {
        const bool named = At<uint32_t>(team + kTeamNamedMan) == At<uint32_t>(self + kMan);
        At<stand::GroundPoint>(vec) =
            stand::PlaceByTheSpot(named, At<float>(match + kMatchSpotX), At<float>(match + kMatchSpotZ), At<float>(pitch), At<float>(pitch + 8));
        CallFromPesFrame<void>(s, pes_fn_1406B4470, At<uint64_t>(self + kMover), plan, facing, vec);
      }
    } else {
      float& way = At<float>(value);
      way = 0;
      const auto own_way = [&] {
        CallFromPesFrame<void>(s, pes_fn_1408B4560, value, At<uint64_t>(self + kBodyOf), uint32_t{At<uint8_t>(team + kTeamAttackByte)});
      };
      if (!pad_turns_him() || !by_the_pad())
        own_way();
      else
        way = pads_way();
      At<float>(slot) = stand::Circle(way);
      At<float>(facing) = stand::Circle(At<float>(slot));

      const uint64_t mover = At<uint64_t>(self + kMover), spot = match + kMatchSpotX;
      switch (At<int32_t>(match + kMatchRestart)) {
        case 2: CallFromPesFrame<void>(s, pes_fn_1406B44F0, mover, plan, facing, match + kMatchSpotOfKind2, slot); break;
        case 3: CallFromPesFrame<void>(s, pes_fn_1406B3F70, mover, plan, facing, spot, slot, uint8_t{0}); break;
        case 4: CallFromPesFrame<void>(s, pes_fn_1406B3DB0, mover, plan, facing, spot, slot, uint8_t{0}); break;
        case 5: {
          const uint32_t me = At<uint32_t>(self + kMan);
          if (At<uint32_t>(match + kMatchTaker) == me) {
            CallFromPesFrame<void>(s, pes_fn_1406B3EE0, mover, plan, facing, spot, slot, uint8_t{0});
          } else if (At<uint32_t>(match + kMatchSecond) == me) {
            const int step = At<int32_t>(match + kMatchKickOffStep);
            if (step >= 1 && step <= 3)
              CallFromPesFrame<void>(s, pes_fn_1406B3E40, mover, plan, facing, spot, slot, uint8_t{step == 1}, uint8_t{step == 3});
          }
          break;
        }
        case 6: CallFromPesFrame<void>(s, pes_fn_1406B43E0, mover, plan, facing, spot, slot, uint8_t{0}); break;
        default: break;
      }
    }
  }
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14092E7E0, Stand, {s.gpr[RCX] + kTurned, 1}, {s.gpr[RCX] + kTarget, 12}, {s.gpr[RCX] + kFacing, 4})
