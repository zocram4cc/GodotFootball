// 0x14210E880 (rcx the command, rdx the context, r8 the thought's answer): the command a man on the ball is given. The answer's kind chooses the
// action; the place aimed at lies 10 m from him along the answer's direction. UNPROVEN: not built, not compared.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"

void pes_fn_140A48A10(PesState& s);
void pes_fn_140A489F0(PesState& s);
void pes_fn_140A8F7C0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
// The answer of the thought.
constexpr uint64_t kAnswerKind = 0, kAnswerDirection = 4, kAnswerFlag = 8, kAnswerEndFlag = 9;
// The command.
constexpr uint64_t kAction = 0x04, kPlace = 0x24, kSpeed = 0x30, kWord38 = 0x38, kByte3A = 0x3A, kByte3B = 0x3B, kByte3C = 0x3C, kKick = 0x40,
                   kKickDirection = 0x44, kWord48 = 0x48, kWritten = 0x4A;
constexpr uint64_t kContextOther = 0x20, kOtherHeld = 0x6C, kPlayerState = 0x13AC, kPlayerFlag = 0x13E1, kPlayerKind = 0x14, kBodyPlace = 0x55C;
constexpr int32_t kDribbleOn = 3;
constexpr float kAhead_m = 10.0f;
constexpr uint64_t kStack = 0x48;

// Everything from the place on, before the kind's own values.
void Clear(uint64_t command) {
  At<uint64_t>(command + kPlace) = 0;
  At<uint32_t>(command + kPlace + 8) = 0;
  At<uint64_t>(command + kSpeed) = 2;
  At<uint32_t>(command + kWord38) = 0;
  At<uint8_t>(command + kByte3C) = 0;
  At<uint64_t>(command + kKick) = 0x97;
  At<uint16_t>(command + kWord48) = 0;
}

void Give(PesState& s, uint64_t command, uint64_t context, uint64_t answer) {
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), At<uint32_t>(At<uint64_t>(context)));
  const uint64_t player = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), At<uint32_t>(At<uint64_t>(context)));
  const uint64_t he = body + kBodyPlace;
  float direction = At<float>(answer + kAnswerDirection);
  if (0.0f > direction) direction += 360.0f;
  else if (direction >= 360.0f) direction += -360.0f;
  Vec3 place[2] = {At<Vec3>(he)};
  CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(place), AddressOf(direction), kAhead_m);

  const int32_t kind = At<int32_t>(answer + kAnswerKind);
  if (uint32_t(kind) > 7) return;
  const auto endFlag = [&] {
    if (At<uint8_t>(At<uint64_t>(context + kContextOther) + kOtherHeld) == 0) At<uint8_t>(command + kByte3C) = At<uint8_t>(answer + kAnswerEndFlag);
  };
  const auto moving = [&](uint64_t speed, uint16_t word) {
    At<uint64_t>(command + kSpeed) = speed;
    At<uint16_t>(command + kWord38) = word;
    At<uint8_t>(command + kByte3B) = At<uint8_t>(answer + kAnswerFlag);
  };
  switch (kind) {
    case 0:
    case 1:
      At<int32_t>(command + kAction) = 9;
      At<int32_t>(command + kAction) = At<int32_t>(answer + kAnswerKind) == 1 ? 0xA : At<int32_t>(command + kAction);
      Clear(command);
      At<Vec3>(command + kPlace) = place[0];
      moving(0, 0x101);
      break;
    case 2:
      At<int32_t>(command + kAction) = 0;
      Clear(command);
      At<Vec3>(command + kPlace) = At<Vec3>(he);
      At<uint64_t>(command + kSpeed) = 0;
      At<uint16_t>(command + kWord38) = 0;
      At<uint8_t>(command + kByte3B) = 0;
      break;
    case 3:
    case 4:
    case 5:
      At<int32_t>(command + kAction) = kDribbleOn;
      Clear(command);
      At<Vec3>(command + kPlace) = place[0];
      moving(kind == 5 ? 4 : 3, kind == 3 ? 0x101 : 1);
      break;
    default:
      At<int32_t>(command + kAction) = 0x1B;
      Clear(command);
      At<Vec3>(command + kPlace) = place[0];
      At<int32_t>(command + kKick) = kind == 6 ? 0xE : 0xF;
      At<uint32_t>(command + kKickDirection) = At<uint32_t>(answer + kAnswerDirection);
      break;
  }
  endFlag();
  if (kind == 3 && At<int32_t>(player + kPlayerState) == 3 && At<uint8_t>(player + kPlayerFlag) == 0 && At<int32_t>(player + kPlayerKind) != 5)
    At<uint8_t>(command + kByte3A) = 1;
}

void Command(PesState& s) {
  const uint64_t command = s.gpr[RCX], context = s.gpr[RDX], answer = s.gpr[R8], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kStack;
  Give(s, command, context, answer);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14210E880, Command, {s.gpr[RCX] + kAction, kWritten - kAction})
