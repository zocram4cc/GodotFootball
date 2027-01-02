// Five short functions that set things up around the motions. Nothing about the players is decided here.
// 0x14069A430 empties a record of both teams, 0x1406B0250 reads a byte kept for a motion, 0x1406B0ED0 makes a single object once,
// 0x1406B3C50 empties the answer of a motion search, 0x1406B3D60 passes a question on to another object.
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../translated/pes_dispatch.hpp"

#define PES_FUNCTIONS(X) X(1403FB410) X(1406AECF0) X(1406D9010)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

// ---- 0x14069A430(record)

constexpr uint64_t kNearest = 0x04, kNearestCounts = 0xB4, kTens = 0xB6, kBlocks = 0xE0, kBlockBytes = 0x170, kPartBytes = 0x1C;
constexpr uint32_t kNobody = 0xFF;

void Empty(PesState& s) {
  const uint64_t record = s.gpr[RCX];
  At<uint32_t>(record) = kNobody;
  for (uint64_t side = 0; side < 2; ++side) {
    At<uint8_t>(record + kNearestCounts + side) = 0;
    for (uint64_t i = 0; i < 11; ++i) At<uint64_t>(record + kNearest + (side * 11 + i) * 8) = kNobody;
  }
  for (uint64_t man = 0; man < 22; ++man) At<uint8_t>(record + kTens + man) = 10;
  for (uint64_t k = 0; k < 11; ++k) {
    const uint64_t block = record + kBlocks + k * kBlockBytes;
    At<uint8_t>(block - 0x14) = 0;
    At<uint64_t>(block - 0x04) = 3;
    for (uint64_t at = 0x04; at <= 0x1C; at += 8) At<uint64_t>(block + at) = 0;
    At<uint32_t>(block + 0x24) = 0;
    for (uint64_t i = 0; i < 11; ++i) {
      const uint64_t part = block + 0x34 + i * kPartBytes;
      At<uint8_t>(part - 0x0C) = 0;
      At<uint64_t>(part + 0x04) = 0;
      At<uint32_t>(part + 0x0C) = 0;
      At<uint64_t>(part - 0x08) = 0;
      At<uint32_t>(part) = 0;
    }
  }
}

// ---- 0x1406B0250(table, motion, second)

constexpr uint32_t kOwnRecords = 0x1125, kMotionBytes = 0x390;

void ReadsTheByte(PesState& s) {
  const uint64_t table = s.gpr[RCX];
  const uint32_t motion = uint32_t(s.gpr[RDX]);
  if (motion == 0xE42) {
    s.gpr[RAX] = 0x22;
  } else if (motion == 0xF7C) {
    s.gpr[RAX] = 0x18;
  } else {
    const uint64_t record = motion < kOwnRecords ? uint64_t(motion) * kMotionBytes + At<uint64_t>(table) : At<uint64_t>(table + 8);
    s.gpr[RAX] = At<uint8_t>(record + 1 + (uint8_t(s.gpr[R8]) != 0 ? 1 : 0));
  }
}

// ---- 0x1406B0ED0()

constexpr uint64_t kSingle = 0x1436F23C0, kSingleBytes = 0xD8;

void MakesItOnce(PesState& s) {
  uint64_t object = At<uint64_t>(kSingle);
  if (object == 0) {
    s.gpr[RSP] -= 0x38;  // PES's stack at its calls
    const uint64_t tag = s.gpr[RSP] + 0x40, made = s.gpr[RSP] + 0x48;
    At<uint64_t>(s.gpr[RSP] + 0x20) = uint64_t(-2);
    At<uint32_t>(tag) = 0x0C;
    object = CallFromPesFrame<uint64_t>(s, pes_fn_1403FB410, tag, kSingleBytes, 0);  // the heap
    At<uint64_t>(made) = object;
    if (object != 0) object = CallFromPesFrame<uint64_t>(s, pes_fn_1406AECF0, object);
    At<uint64_t>(kSingle) = object;
    s.gpr[RSP] += 0x38;
  }
  s.gpr[RAX] = object;
}

// ---- 0x1406B3C50(answer)

void EmptiesTheAnswer(PesState& s) {
  const uint64_t answer = s.gpr[RCX];
  for (const uint64_t at : {0x10, 0x24, 0x2C, 0x44, 0x4C, 0x5C, 0x00}) At<uint64_t>(answer + at) = 0;
  for (const uint64_t at : {0x18, 0x64, 0x20, 0x34, 0x58}) At<uint32_t>(answer + at) = 0;
  At<uint16_t>(answer + 0x1C) = 0;
  At<uint8_t>(answer + 0x38) = 0;
  At<uint8_t>(answer + 0x54) = 0;
  At<uint32_t>(answer + 0x08) = 0x7E;
  At<uint32_t>(answer + 0x0C) = kNobody;
  At<uint32_t>(answer + 0x3C) = kOwnRecords;
  At<uint32_t>(answer + 0x40) = kOwnRecords;
  s.gpr[RAX] = answer;
}

// ---- 0x1406B3D60(motions, -, kind)

constexpr uint64_t kHolder = 0xC40, kVirtualAsks = 0x98;

void PassesItOn(PesState& s) {
  const uint64_t motions = s.gpr[RCX];
  const uint32_t kind = uint32_t(s.gpr[R8]);
  if (motions == 0) {
    s.gpr[RAX] = 0;
    return;
  }
  pes::StackRoom room(s, 0x28);
  const uint64_t object = CallFromPesFrame<uint64_t>(s, pes_fn_1406D9010, motions + kHolder, s.gpr[RDX]);
  const auto asks = pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(object) + kVirtualAsks)).fn;
  s.gpr[RAX] = room.JumpTo<uint64_t>(asks, object, motions, kind);  // PES jumps there: 0x1406B3DA4
}

}  // namespace

PES_REPLACE(14069A430, Empty, {s.gpr[RCX], 0x10B0})
PES_REPLACE_ANSWERS(1406B0250, ReadsTheByte, 4, {s.gpr[RCX], 0x10})
PES_REPLACE_ORDERS_ANSWERS(1406B0ED0, MakesItOnce, 8, {kSingle, 8})
PES_REPLACE_ANSWERS(1406B3C50, EmptiesTheAnswer, 8, {s.gpr[RCX], 0x68})
PES_REPLACE_ORDERS_ANSWERS(1406B3D60, PassesItOn, 2, {s.gpr[RCX], 8})
