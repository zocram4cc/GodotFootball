// 0x1409270F0 (rcx a man's actor, rdx the match) -> whether he was stood off the pitch: a man not playing is put in a row beside it, five metres
// apart, the second side five metres farther out. A man with the other flag (match +0x175E) is sent to a place from a table and answers no.
// UNPROVEN: not built, not compared.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "../translated/pes_dispatch.hpp"

#define PES_FUNCTIONS(X) \
  X(141F9C3B0) X(1414DAB90) X(141E5D4C0) X(141EB5B30) X(140439E50) X(141EB56D0) X(1406EEBB0) X(141794410) X(1408BF990) X(140A6CA60)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
// The actor and the match.
constexpr uint64_t kActorMan = 0x18, kActorMotionPlace = 0xC8, kActorTurn = 0x61C, kActorPlace = 0x624, kActorSeen = 0x7C9, kActorBody = 0x7D8,
                   kBodyStateObject = 0xAB8, kStateNow = 0x28, kBodyStep = 0x960, kMainBusy = 0x400, kMainSetting = 0x2C0, kSettingId = 0x1C,
                   kMatchOnPitch = 0x1748, kMatchOtherFlag = 0x175E, kPlaceFirst = 0xB8, kPlaceSecond = 0xC4;
constexpr int32_t kStateAway = 0x58, kStateAwayEnd = 0x5E;
constexpr float kRowStep_m = 5.0f, kRowStart_m = 30.0f, kRowOut_m = 40.0f;
constexpr uint64_t kStack = 0x48;

bool Stand(PesState& s, uint64_t actor, uint64_t match) {
  if (pes::CallFromPesFrame<bool>(s, pes_fn_141F9C3B0, At<uint64_t>(Main() + kMainBusy)) || !match) return false;
  const int32_t man = At<int32_t>(actor + kActorMan);
  if (uint32_t(man) < kPlayers) {
    if (At<uint8_t>(match + man + kMatchOnPitch)) return false;
    if (At<uint8_t>(match + man + kMatchOtherFlag)) {
      const uint32_t setting = At<uint32_t>(At<uint64_t>(Main() + kMainSetting) + kSettingId);
      uint64_t held[2] = {};
      pes::CallFromPesFrame(s, pes_fn_1414DAB90, AddressOf(held));
      const uint64_t entry = pes::CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, AddressOf(held), setting);
      const bool second = uint32_t(At<int32_t>(actor + kActorMan) - kTeamSize) <= uint32_t(kTeamSize - 1);
      At<Vec3>(actor + kActorPlace) = At<Vec3>(entry + (second ? kPlaceSecond : kPlaceFirst));
      pes::CallFromPesFrame(s, pes_fn_141EB5B30, At<uint64_t>(actor + kActorBody), actor + kActorPlace, 1);
      Vec3 toward{At<float>(actor + kActorPlace), 0.0f, 0.0f};
      float turn[4] = {};
      pes::CallFromPesFrame(s, pes_fn_140439E50, AddressOf(turn), actor + kActorPlace, AddressOf(toward));
      pes::CallFromPesFrame(s, pes_fn_141EB56D0, At<uint64_t>(actor + kActorBody), AddressOf(turn), 1);
      const uint64_t state = At<uint64_t>(actor + kActorBody) + kBodyStateObject;
      const auto now = pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(state) + kStateNow)).fn;
      if (pes::CallFromPesFrame<int32_t>(s, now, state) != kStateAway)
        pes::CallFromPesFrame(s, pes_fn_1406EEBB0, At<uint64_t>(actor + kActorBody), kStateAway, kStateAwayEnd);
      pes::CallFromPesFrame(s, pes_fn_141794410, AddressOf(held));
      return false;
    }
  }
  At<uint8_t>(actor + kActorSeen) = 0;
  At<float>(actor + kActorPlace) = float(uint32_t(man) % kTeamSize) * kRowStep_m - kRowStart_m;
  At<uint32_t>(actor + kActorPlace + 4) = 0;
  const float second = uint32_t(man - kTeamSize) <= uint32_t(kTeamSize - 1) ? 1.0f : 0.0f;
  At<float>(actor + kActorPlace + 8) = second * kRowStep_m + kRowOut_m;
  pes::CallFromPesFrame(s, pes_fn_141EB5B30, At<uint64_t>(actor + kActorBody), actor + kActorPlace, 0);
  pes::CallFromPesFrame(s, pes_fn_141EB56D0, At<uint64_t>(actor + kActorBody), actor + kActorTurn, 0);
  pes::CallFromPesFrame(s, pes_fn_1408BF990, actor);
  const float step = At<float>(At<uint64_t>(actor + kActorBody) + kBodyStep);
  pes::CallFromPesFrame(s, pes_fn_140A6CA60, actor + kActorMotionPlace, step);
  return true;
}

void BenchPlace(PesState& s) {
  const uint64_t actor = s.gpr[RCX], match = s.gpr[RDX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kStack;
  s.gpr[RAX] = Stand(s, actor, match);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(1409270F0, BenchPlace, 1, {s.gpr[RCX] + kActorPlace, sizeof(Vec3)}, {s.gpr[RCX] + kActorSeen, 1})
