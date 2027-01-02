// Eight short ones of a man's actor object: its motion object is at +0xAB8, his number (signed byte) at +0x2458.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "../translated/pes_dispatch.hpp"

#define PES_FUNCTIONS(X) X(141AF28F0) X(140A489F0) X(14124DAD0) X(140A6D380) X(141AF3180)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::Main;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kBelow = 0x28;
constexpr uint64_t kPlayerObject = 0xA08, kMotion = 0xAB8, kNumber = 0x2458, kField27D8 = 0x27D8, kField27E4 = 0x27E4, kField27E6 = 0x27E6,
                   kScale = 0x3B18, kTableCount = 0x420, kTableIds = 0x354, kTableValues = 0x35C, kEntryBytes = 20, kRecordBits = 0x40;
constexpr uint32_t kIds = 4389, kTableRoom = 10;

auto Method(uint64_t object, uint64_t slot) { return pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(object) + slot)).fn; }

// 0x1406E5F70: (actor, float) starts its player object anew and tells its motion.
void Restart(PesState& s) {
  const uint64_t actor = s.gpr[RCX];
  const float value = s.x_f32(1);
  s.gpr[RSP] -= kBelow;
  CallFromPesFrame(s, pes_fn_141AF28F0, At<uint64_t>(actor + kPlayerObject), 1, value);
  s.gpr[RSP] += kBelow;
  At<uint32_t>(actor + kField27D8) = 0;
  At<uint16_t>(actor + kField27E4) = 0xFFFF;
  At<uint8_t>(actor + kField27E6) = 0;
  s.gpr[RCX] = actor + kMotion;
  Method(actor + kMotion, 0x8)(s);
}

// The man's record as 0x14124DAD0 gives it, after the motion object's first method.
uint64_t Record(PesState& s, uint64_t actor, int64_t man) {
  CallFromPesFrame(s, Method(actor + kMotion, 0), actor + kMotion);
  return CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), man));
}

// 0x1406E6660: (actor, i) -> the record's i-th byte.
void ByteOfRecord(PesState& s) {
  const uint64_t actor = s.gpr[RCX];
  const int64_t i = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const uint64_t record = Record(s, actor, At<int8_t>(actor + kNumber));
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = At<uint8_t>(record + i);
}

// 0x1406EAD40: (actor, bit) -> that bit of the record's flags; no for a man outside 0..21.
void FlagOfRecord(PesState& s) {
  const uint64_t actor = s.gpr[RCX];
  const uint32_t bit = uint32_t(s.gpr[RDX]);
  const int64_t man = At<int8_t>(actor + kNumber);
  uint64_t flag = 0;
  if (uint32_t(man) <= 21) {
    s.gpr[RSP] -= kBelow;
    const uint64_t record = Record(s, actor, man);
    s.gpr[RSP] += kBelow;
    flag = At<uint64_t>(record + kRecordBits) >> (bit & 63) & 1;
  }
  s.gpr[RAX] = flag;
}

// 0x1406E69F0: (actor, float, tell) -> what 0x140A6D380 says of it at the actor's scale.
void AtScale(PesState& s) {
  const uint64_t actor = s.gpr[RCX];
  const bool tell = uint8_t(s.gpr[R8]) != 0;
  const float value = s.x_f32(1), scale = At<float>(actor + kScale);
  s.gpr[RSP] -= kBelow;
  const uint64_t answer = CallFromPesFrame<uint64_t>(s, pes_fn_140A6D380, value, scale);
  if (tell) CallFromPesFrame(s, Method(actor + kMotion, 0x8), actor + kMotion);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = answer;
}

float OfId(uint64_t table, uint16_t id) {
  if (id >= kIds) return 0.0f;
  const uint32_t count = At<uint32_t>(table + kTableCount);
  uint32_t found = kTableRoom;
  for (uint32_t k = 0; k < count && found == kTableRoom; ++k)
    if (At<uint32_t>(table + kTableIds + kEntryBytes * k) == id) found = k;
  if (found >= kTableRoom) return 0.0f;
  return At<float>(table + kTableValues + kEntryBytes * (found < count ? found : count));
}

// 0x1406E6C40: (table, id) -> its float.
void ValueOfId(PesState& s) { s.set_x_f32(0, OfId(s.gpr[RCX], uint16_t(s.gpr[RDX]))); }

// 0x1406E6CB0: (actor) -> the float of the id its motion's method 3 points at.
void ValueOfMotion(PesState& s) {
  const uint64_t actor = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  const uint16_t id = At<uint16_t>(CallFromPesFrame<uint64_t>(s, Method(actor + kMotion, 0x18), actor + kMotion));
  s.gpr[RSP] += kBelow;
  s.set_x_f32(0, OfId(actor, id));
}

// 0x1406E7380: (actor) -> its scale in degrees.
void ScaleDegrees(PesState& s) { s.set_x_f32(0, At<float>(s.gpr[RCX] + kScale) * 180.0f); }

// 0x1406EAE00: (actor) -> 1, falling to 0.915 as its player object's value goes from 0.9166 to 1.0833.
void Slack(PesState& s) {
  const uint64_t actor = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  const float v = CallFromPesFrame<float>(s, pes_fn_141AF3180, At<uint64_t>(actor + kPlayerObject));
  s.gpr[RSP] += kBelow;
  float t = 0.0f;
  if (!(0.9165999889373779f >= v))
    t = !(v >= 1.083299994468689f) ? (v - 0.9165999889373779f) / 0.16670000553131104f : 1.0f;
  s.set_x_f32(0, 1.0f - t * 0.08499997854232788f);
}

}  // namespace

PES_REPLACE(1406E5F70, Restart, {s.gpr[RCX] + kField27D8, 16})
PES_REPLACE_ANSWERS(1406E6660, ByteOfRecord, 1)
PES_REPLACE_ANSWERS(1406EAD40, FlagOfRecord, 1)
PES_REPLACE_ANSWERS(1406E69F0, AtScale, 8)
PES_REPLACE_ANSWERS(1406E6C40, ValueOfId, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(1406E6CB0, ValueOfMotion, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(1406E7380, ScaleDegrees, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(1406EAE00, Slack, pes::kAnswersAFloat)
