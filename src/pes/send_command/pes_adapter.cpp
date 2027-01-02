// 0x1409F20C0: (record, who, source). Builds the command for a man from where he is (record +0x624) and hands it on. The command itself is
// PES's (0x1409F1F20 builds it, 0x141794410 takes it down); what is decided here is two of its flags: whether the record's +0xC718 byte
// says 11, and whether he has to turn more than 60 degrees to something within 16 m.
#include <bit>
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "../translated/pes_dispatch.hpp"

#define PES_FUNCTIONS(X)                                                                                                                   \
  X(140A00B70) X(140A48A10) X(140A6E6B0) X(1409F1F20) X(140439E50) X(1406E5FC0) X(141794410)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::Main;
using pes::shape::Vec3;

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kBelow = 0x958;  // seven registers and 0x920 bytes
// In that frame.
constexpr uint64_t kTmpAt = 0x40, kVecAt = 0x50, kCommandAt = 0x60;
// The record.
constexpr uint64_t kAnalysisOf = 0x7E0, kAnalysisOfMatchAi = 0x18, kAt = 0x624, kAtWas = 0x630, kKind = 0xC718, kAimNow = 0x6C0,
                   kSink = 0x7D8, kBodyCopy = 0xC8, kAtHeld = 0xACD4, kExtra = 0xA234, kFlag95C = 0x95C, kHeading = 0x61C,
                   kOut6A8 = 0x6A8, kOut6AC = 0x6AC, kOut6B0 = 0x6B0, kOut6B4 = 0x6B4, kOut6CC = 0x6CC, kOut6D0 = 0x6D0, kField = 0xC770,
                   kArgument = 0x19E88;
// The command.
constexpr uint64_t kWord04 = 0x04, kVec14 = 0x14, kTo = 0x20, kAim = 0x2C, kByte38 = 0x38, kTurns = 0x39, kWord54 = 0x54,
                   kWord58 = 0x58, kByte5C = 0x5C, kWord5E4 = 0x5E4, kWord87C = 0x87C, kWord880 = 0x880;
constexpr uint64_t kWhoMan = 0x4, kSourceInt = 0x10EC, kSourceFloat = 0x1964, kSourceByte = 0x1960;
constexpr uint64_t kAnalysisPlaces = 0x24710, kAnalysisSlots = 0x247BE, kSinkObject = 0x1434A2D50, kSinkMethod = 0xF0;
constexpr float kNear_m = 16.0f, kHalfTurn = 180.0f, kTurn = 360.0f, kSharpTurn_deg = 60.0f;

// PES holds this number in xmm6 while it hands the command on, and a callee reads it from there: 1, or the full turn taken off the angle.
void Hold(PesState& s, int xmm, float value) {
  std::memset(s.xmm[xmm], 0, sizeof(s.xmm[xmm]));
  s.xmm[xmm][0] = std::bit_cast<uint32_t>(value);
}

bool Turns(PesState& s, uint64_t record, uint64_t command, int32_t man, uint64_t analysis) {
  float square = 0.0f;
  if (uint32_t(man) <= 21) {
    const uint32_t slot = At<uint8_t>(analysis + kAnalysisSlots + man) + (man >= 11 ? 11 : 0);
    square = At<float>(analysis + kAnalysisPlaces + uint64_t(slot) * 8);
  }
  Hold(s, 6, 1.0f);
  if (std::sqrt(square) > kNear_m) return true;
  const uint64_t word = CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, s.gpr[RSP] + kTmpAt, record + kAt, command + kAim);
  float off = At<float>(word) - At<float>(record + kHeading);
  if (std::fabs(off) > kHalfTurn) {
    const float turn = (0.0f > off ? -1.0f : 1.0f) * kTurn;
    Hold(s, 6, turn);
    off -= turn;
  }
  return std::fabs(off) > kSharpTurn_deg;
}

void Send(PesState& s, uint64_t record, uint64_t who, uint64_t source) {
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(record + kAnalysisOf) + kAnalysisOfMatchAi);
  At<Vec3>(record + kAtWas) = At<Vec3>(record + kAt);
  const uint64_t aim = CallFromPesFrame<uint64_t>(s, pes_fn_140A00B70, record + kKind, s.gpr[RSP] + kVecAt);
  At<Vec3>(record + kAimNow) = At<Vec3>(aim);
  if (At<uint64_t>(record + kSink) != 0) {
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), At<uint32_t>(who + kWhoMan));
    if (CallFromPesFrame<bool>(s, pes_fn_140A6E6B0, body) && !CallFromPesFrame<bool>(s, pes_fn_140A6E6B0, record + kBodyCopy))
      At<Vec3>(record + kAtHeld) = At<Vec3>(record + kAt);
    const uint64_t command = s.gpr[RSP] + kCommandAt;
    CallFromPesFrame(s, pes_fn_1409F1F20, command, who, source, record + kExtra, record + kBodyCopy, record + kAtHeld,
                     At<uint8_t>(record + kFlag95C));
    At<uint32_t>(command + kWord87C) = At<uint32_t>(source + kSourceInt);
    At<uint8_t>(command + kByte38) = At<uint8_t>(record + kKind) == 11;
    Hold(s, 7, 0.0f);
    At<uint8_t>(command + kTurns) = Turns(s, record, command, At<int32_t>(who + kWhoMan), analysis);
    At<uint32_t>(record + kOut6A8) = At<uint32_t>(command + kWord04);
    At<uint32_t>(record + kOut6B0) = At<uint32_t>(command + kWord5E4);
    At<Vec3>(record + kOut6B4) = At<Vec3>(command + kVec14);
    At<Vec3>(record + kAimNow) = At<Vec3>(command + kAim);
    At<uint32_t>(record + kOut6CC) = At<uint32_t>(command + kWord54);
    At<uint32_t>(record + kOut6D0) = At<uint32_t>(command + kWord58);
    const Vec3 at = At<Vec3>(record + kAt), to = At<Vec3>(command + kTo);
    uint64_t heading = record + kHeading;
    if (!(at.x == to.x && at.y == to.y && at.z == to.z))
      heading = CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, s.gpr[RSP] + kTmpAt, record + kAt, command + kTo);
    At<uint32_t>(record + kOut6AC) = At<uint32_t>(heading);
    if (At<uint32_t>(record + kField) != 0) At<float>(command + kWord880) = 1.0f;
    At<uint32_t>(source + kSourceFloat) = At<uint32_t>(command + kWord5E4);
    At<uint8_t>(source + kSourceByte) = At<uint8_t>(command + kByte5C);
    CallFromPesFrame(s, pes_fn_1406E5FC0, At<uint64_t>(record + kSink), command, At<uint64_t>(record + kArgument));
    const uint64_t object = At<uint64_t>(kSinkObject);
    CallFromPesFrame(s, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(object) + kSinkMethod)).fn, object, At<uint32_t>(who + kWhoMan),
                     At<uint64_t>(record + kSink));
    CallFromPesFrame(s, pes_fn_141794410, command);
  }
  At<uint8_t>(record + kFlag95C) = 0;
}

void SendCommand(PesState& s) {
  const uint64_t record = s.gpr[RCX], who = s.gpr[RDX], source = s.gpr[R8];
  uint32_t kept[2][4];  // xmm6 and xmm7 are the caller's
  std::memcpy(kept, s.xmm[6], sizeof(kept));
  s.gpr[RSP] -= kBelow;
  Send(s, record, who, source);
  s.gpr[RSP] += kBelow;
  std::memcpy(s.xmm[6], kept, sizeof(kept));
}

}  // namespace

PES_REPLACE(1409F20C0, SendCommand, {s.gpr[RCX] + kAtWas, 12}, {s.gpr[RCX] + kOut6A8, 0x34}, {s.gpr[R8] + kSourceFloat, 4},
            {s.gpr[R8] + kSourceByte, 1}, {s.gpr[RCX] + kAtHeld, 12}, {s.gpr[RCX] + kFlag95C, 1})
