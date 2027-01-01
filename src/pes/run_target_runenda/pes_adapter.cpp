// (the asker, the answer): one tick of a computer's man. PES's records are handed on as PES lays them out.
#include <cstdint>
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "think_now.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A48A30) X(140A51320) X(140A606C0) X(140A3E190) X(140A60300) X(141E532E0) X(140A62690) X(140676A50) X(140A627E0) X(140A489F0)  \
  X(14124DAD0) X(140A927B0) X(140677700) X(140439E50) X(1404583B0) X(140928120) X(14092ED30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::touch::Main;
using pes::touch::Vec3;

enum { RCX = 1, RDX = 2, RSP = 4 };

// PES's own room below its caller, so that what it asks runs where it does in PES, and its records where PES has them. The angle lies where PES
// keeps its caller's registers.
constexpr uint64_t kFrame = 0x128, kSaidAt = 0x30, kBeforeAt = 0x50, kPlaceAt = 0x60, kAskAt = 0x70, kAngleAt = 0xF0;
// Of the asker.
constexpr uint64_t kMan = 0x18, kPointFrom = 0x61C, kFrom = 0x624, kKind = 0x698, kPlanner = 0x7D8, kTeams = 0x7E0, kRec = 0xC8, kTable = 0xA368,
                   kHold = 0xACC8, kPace = 0xACE0, kHandle = 0xAD28, kCount = 0xFED0;
// Of the answer.
constexpr uint64_t kFlag = 0x1403, kSaidByte = 0x1404, kPlace = 0x1408, kTarget = 0x1414, kSecond = 0x1420, kValue = 0x142C, kValue2 = 0x1430,
                   kValue3 = 0x1434, kValue4 = 0x1438, kKeeperPlace = 0x143C, kKindSaid = 0x1448;
// Of the record 0x140677700 answers into (what it said) and of the record it is asked with.
constexpr uint64_t kSaidByte1 = 1, kSaidMore = 2, kSaidDone = 3, kSaidKind = 4, kSaidValue = 0x0C;
constexpr uint64_t kAskStep = 0x68, kAskPace = 0x74, kAskValue = 0x78;
constexpr uint64_t kMainGame = 0x1A8, kMatchState = 0x116C, kMatchTaker = 0x133F, kMatchStep = 0x1554, kMatchRestart = 0x1574;
constexpr uint64_t kAnalysisMustThink = 0x249D0, kAnalysisNearestFlags = 0x251F8, kTeamPlaces = 0x4C00;

struct Tick {
  PesState& s;
  const uint64_t asker, answer;

  template <class R = bool, class... A>
  R Ask(void (*fn)(PesState&), A... args) { return CallFromPesFrame<R>(s, fn, args...); }
  uint64_t Slot(uint64_t at) { return s.gpr[RSP] + at; }
  static void Copy(uint64_t to, uint64_t from) {
    if (to != from) At<Vec3>(to) = At<Vec3>(from);
  }

  void Run() {
    const uint64_t teams = At<uint64_t>(asker + kTeams);
    const uint64_t events = At<uint64_t>(teams + pes::touch::kTeamsEvents), analysis = At<uint64_t>(teams + pes::touch::kTeamsAnalysis);
    const uint64_t match = pes::touch::Match();
    const int man = At<int32_t>(asker + kMan);
    const int side = man >= 11 && man < 22;
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side);
    const uint64_t game = At<uint64_t>(Main() + kMainGame);
    const int since = Ask<int32_t>(pes_fn_140A51320, At<uint64_t>(asker + kTeams));
    if (Ask(pes_fn_140A606C0, game)) return;

    At<uint8_t>(answer + kFlag) = 0;
    if (At<int32_t>(asker + kKind) == 52) At<uint8_t>(answer + kFlag) = At<int32_t>(asker + kCount) > 0;
    const uint64_t before = Ask<uint64_t>(pes_fn_140A3E190, events, 1);
    const uint64_t last = Ask<uint64_t>(pes_fn_140A3E190, events, 0);
    bool at_once = false;
    if (!Ask(pes_fn_140A60300, last + 4, before + 4) || At<int32_t>(Ask<uint64_t>(pes_fn_140A3E190, events, 0)) != 6) {
      const bool asked = At<uint8_t>(analysis + kAnalysisMustThink) != 0;
      if (since == 0) at_once = true;
      else if (since != 2) at_once = asked;
      else at_once = At<uint8_t>(team + pes::touch::kTeamHasTheBall) != 0 ? asked : true;
    }
    const pes::run_target::Now now{At<int32_t>(match + kMatchState), At<int32_t>(match + kMatchRestart), At<uint8_t>(match + kMatchTaker) != 0,
                                   At<int32_t>(match + kMatchTaker + 1), At<int32_t>(match + kMatchStep), since,
                                   Ask<int32_t>(pes_fn_141E532E0), man};
    const bool thinks = pes::run_target::ThinksNow(now, at_once);
    if (At<int32_t>(asker + kHold) != 0) At<int32_t>(asker + kHold) = At<int32_t>(match + kMatchState) == 1 ? At<int32_t>(asker + kHold) - 1 : 0;
    if (thinks) Think(teams, events, analysis, match, team, man, side);
  }

  void Think(uint64_t teams, uint64_t events, uint64_t analysis, uint64_t match, uint64_t team, int man, int side) {
    const uint64_t target = answer + kTarget;
    At<Vec3>(Slot(kBeforeAt)) = At<Vec3>(target);
    bool nearest_flag = false;
    if (Ask<int32_t>(pes_fn_140A62690, teams, side) == man) {
      const uint64_t which = man >= 11 ? uint64_t(man < 22) + 4 : 4;
      nearest_flag = At<uint8_t>(analysis + kAnalysisNearestFlags + which) != 0;
    }
    Ask<void>(pes_fn_140676A50, Slot(kAskAt), teams, asker + kMan, uint8_t(nearest_flag), 0);
    std::memset(&At<uint8_t>(Slot(kSaidAt)), 0, 0x1C);
    At<int32_t>(Slot(kSaidAt) + kSaidKind) = 6;

    if (Ask<uint32_t>(pes_fn_140A627E0, teams, 0) > 21) {
      const uint32_t tick = At<uint32_t>(match + pes::touch::kMatchTick);
      if (tick == At<uint32_t>(Ask<uint64_t>(pes_fn_140A3E190, events, 0) + 0x10)) {
        const uint64_t his = Ask<uint64_t>(pes_fn_14124DAD0, Ask<uint64_t>(pes_fn_140A489F0, Main(), uint32_t(man)));
        At<float>(asker + kPace) = Ask<float>(pes_fn_140A927B0, asker + kTable, At<uint8_t>(his + 0x18), 0.0f) * 0.30000001192092896f;
      }
    } else {
      At<float>(asker + kPace) = 0;
    }

    At<float>(Slot(kAskAt) + kAskPace) = At<float>(asker + kPace);
    At<int32_t>(Slot(kAskAt) + kAskStep) = 4;
    Copy(target, Place(teams));
    Copy(answer + kPlace, target);
    At<int32_t>(answer + kValue) = At<int32_t>(Slot(kSaidAt) + kSaidValue);

    Ask<uint64_t>(pes_fn_140439E50, Slot(kAngleAt), asker + kFrom, target);
    if (At<int32_t>(asker + kHold) != 0) {
      const uint64_t angle = Ask<uint64_t>(pes_fn_140439E50, Slot(kAngleAt), asker + kFrom, target);
      if (Ask<float>(pes_fn_1404583B0, asker + kPointFrom, angle) > 80.0f) At<int32_t>(asker + kHold) = 0;
    }
    if (At<int32_t>(asker + kHold) == 0) {
      At<uint8_t>(answer + kSaidByte) = At<uint8_t>(Slot(kSaidAt) + kSaidByte1);
      At<int32_t>(answer + kKindSaid) = At<int32_t>(Slot(kSaidAt) + kSaidKind);
    } else {
      Copy(target, Slot(kBeforeAt));
    }

    const bool done = At<uint8_t>(Slot(kSaidAt) + kSaidDone) != 0;
    int32_t value = At<int32_t>(Slot(kSaidAt) + kSaidValue);
    At<int32_t>(answer + kValue2) = value;
    if (!done)
      value = Ask<int32_t>(pes_fn_140928120, At<uint64_t>(asker + kTeams), asker + kMan, At<uint64_t>(asker + kPlanner), asker + kRec, target,
                           Slot(kAskAt) + kAskStep);
    At<int32_t>(answer + kValue4) = value;

    const int number = uint32_t(man) <= 21 ? man % 11 : 0;
    if (At<int32_t>(team + kTeamPlaces + (number < 11 ? uint64_t(number) * 4 : 0)) == 0) Copy(answer + kKeeperPlace, target);

    At<int32_t>(Slot(kAskAt) + kAskStep) = 3;
    if (At<int32_t>(asker + kHold) == 0) {
      At<int32_t>(Slot(kAskAt) + kAskValue) = At<int32_t>(answer + kValue2);
      Copy(answer + kSecond, Place(At<uint64_t>(asker + kTeams)));
    }
    const bool more = At<uint8_t>(Slot(kSaidAt) + kSaidMore) != 0;
    At<int32_t>(answer + kValue3) = At<int32_t>(Slot(kSaidAt) + kSaidValue);
    if (more && At<int32_t>(asker + kHold) == 0)
      At<int32_t>(asker + kHold) = int32_t(uint32_t(Ask<int32_t>(pes_fn_141E532E0) * 35) / 100u);
  }

  uint64_t Place(uint64_t teams) {
    return Ask<uint64_t>(pes_fn_140677700, Slot(kPlaceAt), teams, Slot(kAskAt), Slot(kSaidAt), At<uint64_t>(asker + kHandle), uint8_t{0});
  }
};

void RunTarget(PesState& s) {
  const uint64_t asker = s.gpr[RCX], answer = s.gpr[RDX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  Tick{s, asker, answer}.Run();
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ORDERS(14092ED30, RunTarget, {s.gpr[RDX], 0x1450}, {s.gpr[RCX] + kHold, 0x1C})
