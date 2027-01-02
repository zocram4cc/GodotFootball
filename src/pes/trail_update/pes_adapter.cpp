// Between PES's memory and the step of a man's record of where he is going (0x140A76440, asked by 0x142106110; INF: the name, from the points
// it keeps). 0x140A75C40 says what is to be done with the record: begin anew on the spot (1), lay a way from where he is to the target (2),
// forget it where he stands (3), or nothing.
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) \
  X(140A6E150) X(140A6E5E0) X(141E532D0) X(140A6C6D0) X(140A75C40) X(141E5CA20) X(140A75030) X(140A750A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr float kLimitHanded = 0.6944444179534912f;  // over the frame rate, to 0x140A6C6D0; OPEN
constexpr float kSecondsPerHour60 = 60.0f, kMetresPerKm = 1000.0f, kStandsUnderKmh = 5.0f;
constexpr float kSamePlaceM2 = 9.999999747378752e-05f;
constexpr int kParameter = 43;  // OPEN: which of 0x1437F4808's; its byte at +9 changes the rule
constexpr uint64_t kParameters = 0x1437F4808;
constexpr uint8_t kMostRepeats = 4;
// Of the record.
constexpr uint64_t kRepeats = 2, kStep = 3, kSteps = 4, kPoint = 8, kSpeed = 0x538, kWasAt = 0x53C, kEnd = 0x548, kAt = 0x54C;
constexpr uint64_t kRecordBytes = 0x554;
// Of what is handed in.
constexpr uint64_t kInAction = 0, kInBody = 8, kInAhead = 0x14, kInTarget = 0x20, kInStartsOver = 0x2D, kInGoes = 0x2E, kInHolds = 0x2F, kInAlso = 0x38;

template <typename T>
uint64_t AddressOf(T& object) {
  return reinterpret_cast<uint64_t>(&object);
}

void CopyPoint(uint64_t to, uint64_t from) {
  At<uint32_t>(to) = At<uint32_t>(from);
  At<uint32_t>(to + 4) = At<uint32_t>(from + 4);
  At<uint32_t>(to + 8) = At<uint32_t>(from + 8);
}

// What all three ways of beginning anew clear.
void ClearRest(uint64_t record) {
  At<uint8_t>(record + 0x3F4) = 0;
  At<uint32_t>(record + 0x3F0) = 0;
  At<uint16_t>(record + 0x3F5) = 0;
  At<uint8_t>(record + 0x3F7) = 0;
  At<uint8_t>(record + 0x108) = 0;
  At<uint32_t>(record + kSpeed) = 0;
  At<uint64_t>(record + 0x109) = 0;
  At<uint64_t>(record + 0x111) = 0;
  At<uint32_t>(record + 0x119) = 0;
}

void Step(PesState& s, uint64_t record, uint64_t in) {
  const uint64_t action = At<uint64_t>(in + kInAction), body = At<uint64_t>(in + kInBody);
  const uint64_t place = body + kMotionPosition;
  Vec3 ahead = At<const Vec3>(in + kInAhead);
  if (At<uint8_t>(in + kInStartsOver) != 0) {
    const uint8_t steps = At<uint8_t>(record + kSteps);
    if (steps != 0 && int(steps) - 1 == int(At<uint8_t>(record + kStep))) ahead = {};
  }
  const auto kind = [&] { return int32_t(At<int8_t>(action + 1)); };
  const auto limit = [&] { return kLimitHanded / CallFromPesFrame<float>(s, pes_fn_141E532D0); };
  float room[4];
  const auto velocity = [&](float at_most) {
    return CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, body, AddressOf(room), at_most);
  };

  const int8_t mode = At<int8_t>(action + 0x40);
  if ((mode == 1 || mode == 5) && At<uint8_t>(in + kInGoes) != 0 &&
      (CallFromPesFrame<bool>(s, pes_fn_140A6E150, kind()) || CallFromPesFrame<bool>(s, pes_fn_140A6E5E0, kind()))) {
    const uint64_t v = velocity(limit());
    const float x = At<float>(v), z = At<float>(v + 8);
    const float kmh = CallFromPesFrame<float>(s, pes_fn_141E532D0) * kSecondsPerHour60 * kSecondsPerHour60 / kMetresPerKm *
                      std::sqrt(z * z + x * x);
    if (kStandsUnderKmh > kmh) {
      CopyPoint(record + kPoint, place);
      At<uint32_t>(record + kPoint + 4) = 0;
    }
  }

  int32_t todo = CallFromPesFrame<int32_t>(s, pes_fn_140A75C40, record, in, AddressOf(ahead));
  const uint64_t parameter = CallFromPesFrame<uint64_t>(s, pes_fn_141E5CA20, At<uint64_t>(kParameters), kParameter);
  if (todo == 1 && !CallFromPesFrame<bool>(s, pes_fn_140A6E5E0, kind()) && At<uint8_t>(in + kInGoes) != 0 && At<uint8_t>(in + kInHolds) == 0 &&
      At<uint8_t>(record + kSteps) > 0 && (At<uint8_t>(parameter + 9) == 0 || At<uint8_t>(in + kInAlso) == 0) &&
      At<uint8_t>(record + kRepeats) < kMostRepeats) {
    At<uint8_t>(record + kRepeats) = uint8_t(At<uint8_t>(record + kRepeats) + 1);
    todo = 0;
  }

  if (todo == 1) {
    if (At<uint8_t>(record + kSteps) == 0) return;
    At<uint16_t>(record) = 0;
    At<uint8_t>(record + kRepeats) = 0;
    At<uint8_t>(record + kSteps) = 0;
    At<uint32_t>(record + 0x14) = 0;
    At<uint64_t>(record + kPoint) = 0;
    At<uint32_t>(record + kPoint + 8) = 0;
    ClearRest(record);
    At<uint8_t>(record + kStep) = 0;
    At<uint64_t>(record + kEnd) = 0;
    At<uint32_t>(record + kEnd + 8) = 0;
    At<float>(record + kAt) = -1.0f;
    const uint64_t v = velocity(limit());
    const float x = At<float>(v), y = At<float>(v + 4), z = At<float>(v + 8);
    At<float>(record + kSpeed) = std::sqrt(y * y + x * x + z * z);
    CopyPoint(record + kWasAt, place);
    if (At<uint8_t>(in + kInGoes) == 0 || At<uint8_t>(in + kInHolds) != 0) {
      CopyPoint(record + kPoint, in + kInTarget);
      At<uint32_t>(record + kPoint + 4) = 0;
      CopyPoint(record + kEnd, in + kInTarget);
      At<uint32_t>(record + kAt) = 0;
    } else {
      CopyPoint(record + kPoint, place);
      At<uint32_t>(record + kPoint + 4) = 0;
    }
  } else if (todo == 2) {
    At<uint32_t>(record) = 0;
    At<uint8_t>(record + kSteps) = 0;
    At<uint64_t>(record + 0x10) = 0;
    At<uint64_t>(record + kPoint) = 0;
    ClearRest(record);
    At<uint64_t>(record + kEnd) = 0;
    At<uint32_t>(record + kEnd + 8) = 0;
    At<float>(record + kAt) = -1.0f;
    const float dz = At<float>(place + 8) - At<float>(in + kInTarget + 8);
    const float dx = At<float>(place) - At<float>(in + kInTarget);
    const float dy = At<float>(place + 4) - At<float>(in + kInTarget + 4);
    if (!(kSamePlaceM2 > dy * dy + dx * dx + dz * dz)) {
      CallFromPesFrame(s, pes_fn_140A75030, record, place, -1.0f, 0);
      CallFromPesFrame(s, pes_fn_140A75030, record, in + kInTarget, -1.0f, 0);
      CallFromPesFrame(s, pes_fn_140A750A0, record);
    }
  } else if (todo == 3) {
    At<uint16_t>(record) = 0;
    At<uint8_t>(record + kRepeats) = 0;
    At<uint8_t>(record + kSteps) = 0;
    At<uint32_t>(record + 0x14) = 0;
    At<uint64_t>(record + kPoint) = 0;
    At<uint32_t>(record + kPoint + 8) = 0;
    ClearRest(record);
    At<uint8_t>(record + kStep) = 0;
    At<uint64_t>(record + kEnd) = 0;
    At<uint32_t>(record + kEnd + 8) = 0;
    At<float>(record + kAt) = -1.0f;
    CopyPoint(record + kPoint, place);
    At<uint32_t>(record + kPoint + 4) = 0;
  }
}
// (record, handed in)
void AskStep(PesState& s) {
  constexpr uint64_t kBelow = 0xA8;  // five registers and 128 bytes
  const uint64_t record = s.gpr[RCX], in = s.gpr[RDX];
  s.gpr[RSP] -= kBelow;
  Step(s, record, in);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = 0;  // on every way out; 0x142106110 and 0x142104C44 keep it in the state of the motion (+0x195C)
}

}  // namespace

PES_REPLACE_ANSWERS(140A76440, AskStep, 1, {s.gpr[RCX], kRecordBytes})
