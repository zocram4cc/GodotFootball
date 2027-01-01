// PES's 0x1421197B0: (the answer, the match's AI, the man, his record, a pair of numbers, a count) -> writes the stage at +8 of the answer. The
// lists of opponents it asks for stay on PES's stack.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../vectors.hpp"
#include "stage.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A10) X(140A48A30) X(140A62180) X(140699820) X(140A8F7C0) X(14063CD80) X(141587AA0) X(14063D2F0) X(1421B7D40) X(140A3E8A0)    \
  X(140A3C050) X(140A6BD60) X(1408C9DF0) X(14063CD90) X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;
using namespace pes::carrier_stage;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainRules = 0x270, kMainPitch = 0x2AA8, kPitchBoxDepth = 0x18;
constexpr uint64_t kPhase = 0x1168, kEventsOfMatchAi = 0xE0, kForward = 0x250, kTeamCount = 0x134, kBodyPlace = 0x55C;
constexpr uint64_t kManNumber = 0x00, kManSide = 0x08, kManBearing = 0x10, kManOnward = 0x14, kManOtherBearing = 0x30;
constexpr uint64_t kRecordFrames = 0x10, kRecordX = 0x40, kAnswerStage = 0x08, kPairTurn = 0x9CC, kPairB3C = 0xB3C, kPairB58 = 0xB58;
constexpr uint64_t kSideStats = 0x59650;
// In the function's frame.
constexpr uint64_t kAngleAt = 0x80, kTempAt = 0x80, kConeAt = 0x90, kTemp2At = 0xB8, kAheadAt = 0xD8, kPlaceAt = 0xF0, kListAt = 0x100,
                   kCountAt = 0x104, kItemsAt = 0x108;

int StageOf(PesState& s, uint64_t answer, uint64_t match_ai, uint64_t man_at, uint64_t record) {
  const uint64_t pair = At<uint64_t>(s.gpr[RSP] + 0x1C8 + 0x28), count_at = At<uint64_t>(s.gpr[RSP] + 0x1C8 + 0x30);
  const uint64_t main = At<uint64_t>(kMatchMain);
  const uint64_t rules = At<uint64_t>(main + kMainRules), pitch = At<uint64_t>(main + kMainPitch);
  const uint64_t events = At<uint64_t>(match_ai + kEventsOfMatchAi);
  const auto sp = [&](uint64_t at) { return s.gpr[RSP] + at; };
  const auto man = [&] { return At<uint32_t>(man_at + kManNumber); };
  const auto side = [&] { return At<uint32_t>(man_at + kManSide); };
  const auto other_side = [&] { return side() <= 1 && side() == 0 ? 1 : 0; };
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main, man()) + kBodyPlace;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side());
  const int32_t handful = At<int32_t>(team + kTeamCount);
  const int32_t asked = CallFromPesFrame<int32_t>(s, pes_fn_140A62180, match_ai, side(), 0);  // OPEN what it counts

  if (At<int32_t>(answer + kAnswerStage) == kTurned) return kTurned;
  if (CallFromPesFrame<bool>(s, pes_fn_140699820, pair + kPairTurn)) {
    float off = At<float>(man_at + kManBearing) - At<float>(man_at + kManOtherBearing);
    if (std::fabs(off) > 180.0f) off -= (0.0f > off ? -1.0f : 1.0f) * 360.0f;
    if (kTurnedBack_deg > std::fabs(off)) return kTurned;
  }
  const int32_t held = At<int32_t>(answer + kAnswerStage);
  if (held == kAdvanced || At<float>(man_at + kManOnward) * At<float>(record + kRecordX) > At<float>(pitch + kPitchBoxDepth) ||
      At<float>(pair + kPairB58) + kDefenderRoom > At<float>(pair + kPairB3C))
    return kAdvanced;
  if (At<int32_t>(count_at + 4) >= 2 || held == kPressed) return kPressed;

  At<Vec3>(sp(kAheadAt)) = At<Vec3>(body);
  At<float>(sp(kAngleAt)) = Wrapped(At<float>(team + kForward));
  CallFromPesFrame(s, pes_fn_140A8F7C0, sp(kAheadAt), sp(kAngleAt), kAheadBy_m);

  // An empty list of eleven, as PES builds one.
  const auto fresh_list = [&](uint64_t temp) {
    At<uint32_t>(sp(kCountAt)) = 0;
    for (int k = 0; k < 11; ++k) CallFromPesFrame(s, pes_fn_14063CD80, sp(kItemsAt) + 8 * k);
    for (int k = 0; k < 11; ++k) {
      const uint64_t made = CallFromPesFrame<uint64_t>(s, pes_fn_14063CD80, sp(temp));
      At<uint64_t>(sp(kItemsAt) + 8 * k) = At<uint64_t>(made);
    }
    At<uint32_t>(sp(kListAt)) = 0xFF;
    CallFromPesFrame(s, pes_fn_141587AA0, sp(kCountAt));
  };
  fresh_list(kTempAt);
  At<float>(sp(kAngleAt)) = Wrapped(At<float>(team + kForward));
  At<Vec3>(sp(kPlaceAt)) = At<Vec3>(body);
  const float length = At<float>(pitch);
  CallFromPesFrame(s, pes_fn_14063D2F0, sp(kListAt), match_ai, man(), other_side(), sp(kPlaceAt), sp(kAngleAt), length + length, kLookLength,
                   kLookWidth, 0, 0, 0, 0xFFFFFFFFu);
  if (CallFromPesFrame<int32_t>(s, pes_fn_1421B7D40, sp(kCountAt)) == 0) return kPressed;

  const uint64_t stats = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E8A0, events);
  CallFromPesFrame(s, pes_fn_140A3C050, rules + kPhase);
  const uint64_t left_in_rcx = s.gpr[RCX];  // 0x140A6BD60 is entered with what the call before it left there
  const uint32_t minute = CallFromPesFrame<uint32_t>(s, pes_fn_140A6BD60, left_in_rcx);
  const uint8_t own = CallFromPesFrame<uint8_t>(s, pes_fn_1408C9DF0, stats + uint64_t(int64_t(int32_t(side()))) * kSideStats, 5);
  const uint8_t theirs = CallFromPesFrame<uint8_t>(s, pes_fn_1408C9DF0, stats + uint64_t(other_side()) * kSideStats, 5);
  if (own < theirs && ChasingLate(At<int32_t>(rules + kPhase), minute)) return kPressed;

  const float bearing = Wrapped(At<float>(man_at + kManBearing));
  const uint64_t cone = sp(kConeAt);
  At<Vec3>(cone) = At<Vec3>(body);
  At<float>(cone + 0x0C) = bearing;
  At<float>(cone + 0x10) = kConeLength;
  At<float>(cone + 0x14) = kCone_deg;
  At<float>(cone + 0x18) = kConeNear;
  fresh_list(kTemp2At);
  const int other = other_side();
  const uint32_t who = man();
  const uint32_t third = CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0) / 3;
  CallFromPesFrame(s, pes_fn_14063CD90, sp(kListAt), match_ai, who, other, cone, 0, third, 0, 0xFFFFFFFFu);
  if (uint32_t(CallFromPesFrame<int32_t>(s, pes_fn_1421B7D40, sp(kCountAt))) <= 1) return kPressed;
  if (handful < kHandful && asked == 1) {
    const uint32_t frames = At<uint32_t>(record + kRecordFrames);
    if (CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0) * 2 > frames) return kFree;
  }
  return kOrdinary;
}

void CarrierStage(PesState& s) {
  const uint64_t answer = s.gpr[RCX], match_ai = s.gpr[RDX], man_at = s.gpr[R8], record = s.gpr[R9];
  s.gpr[RSP] -= 0x1C8;
  const int stage = StageOf(s, answer, match_ai, man_at, record);
  s.gpr[RSP] += 0x1C8;
  At<int32_t>(answer + kAnswerStage) = stage;
}

}  // namespace

PES_REPLACE(1421197B0, CarrierStage, {s.gpr[1] + 8, 4})
