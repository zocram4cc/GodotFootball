// Between PES's memory and seven short functions of its own.
#include <cmath>
#include <cstring>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140654E60) X(140A6C6D0) X(140A75740) X(1403FB410) X(1406AE940)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using pes::At;
using pes::CallFromPesFrame;

uint32_t BitsOf(float value) {
  uint32_t bits;
  std::memcpy(&bits, &value, sizeof(bits));
  return bits;
}
void ReturnFloat(PesState& s, float value) {
  s.xmm[0][0] = BitsOf(value);
  s.xmm[0][1] = 0;
}

// 0x14063CD80: a record that names nobody.
void NameNobody(PesState& s) {
  At<uint64_t>(s.gpr[1]) = 255;
  s.gpr[0] = s.gpr[1];
}

// 0x140654DE0: 0x140654E60 with the distance over the ground between the two places.
void WithTheDistance(PesState& s) {
  const uint64_t a = s.gpr[1], b = s.gpr[2], from = s.gpr[8], to = s.gpr[9], stack = s.gpr[4];
  const Vec3 &f = At<Vec3>(from), &t = At<Vec3>(to);
  const float z = t.z - f.z, x = t.x - f.x;
  const float away = std::sqrt(z * z + x * x);
  s.gpr[4] = stack - 0x38;
  const uint64_t answer = CallFromPesFrame<uint64_t>(s, pes_fn_140654E60, a, b, from, to, BitsOf(away), uint8_t(0));
  s.gpr[4] = stack;
  s.gpr[0] = answer;
}

// 0x140655BF0: 0x140A75740 with how fast he moves.
void WithHisSpeed(PesState& s) {
  const uint64_t out = s.gpr[1], motion = s.gpr[8], fourth = s.gpr[9], stack = s.gpr[4];
  s.gpr[4] = stack - 0x48;
  const float slowest = 0.6944444179534912f / CallFromPesFrame<float>(s, pes_fn_141E532D0);
  Vec3 course{};
  const Vec3& c = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, motion, AddressOf(course), slowest));
  const float speed = std::sqrt(c.y * c.y + c.x * c.x + c.z * c.z);
  CallFromPesFrame(s, pes_fn_140A75740, motion, out, fourth, motion + 0x55C, BitsOf(speed), uint8_t(0));
  s.gpr[4] = stack;
  s.gpr[0] = out;
}

// 0x1406ABBA0
void TheOne(PesState& s) { s.gpr[0] = At<uint64_t>(0x1436F2378); }

// 0x1406ABDD0: a bit of a table of 3045 rows of 18: clear says yes. Row 1989, column 2 always does.
void IsBitClear(PesState& s) {
  const uint64_t table = s.gpr[1];
  const int32_t row = At<int32_t>(s.gpr[2]);
  if (uint32_t(row) > 3044) {
    s.gpr[0] = 0;
    return;
  }
  const int32_t column = At<int32_t>(s.gpr[8]);
  if (uint32_t(column) > 17) {
    s.gpr[0] = 0;
    return;
  }
  if (row == 1989 && column == 2) {
    s.gpr[0] = 1;
    return;
  }
  s.gpr[0] = (At<uint16_t>(At<uint64_t>(table) + uint64_t(int64_t(column) + int64_t(row) * 18) * 2) >> 15) ^ 1;
}

// 0x1406AECF0: builds an object with one block of 912 bytes of its own.
void Build(PesState& s) {
  const uint64_t self = s.gpr[1], stack = s.gpr[4];
  s.gpr[4] = stack - 0x28;
  uint32_t kind = 12;
  At<uint64_t>(self) = 0;
  uint64_t block = CallFromPesFrame<uint64_t>(s, pes_fn_1403FB410, AddressOf(kind), 912, 0);
  if (block) block = CallFromPesFrame<uint64_t>(s, pes_fn_1406AE940, block);
  At<uint64_t>(self + 0x8) = block;
  for (uint64_t at = 0x10; at < 0xD0; at += 8) At<uint64_t>(self + at) = 0;
  At<uint32_t>(self + 0xD0) = 0;
  At<uint16_t>(self + 0xD4) = 0;
  s.gpr[4] = stack;
  s.gpr[0] = self;
}

// 0x1406AF720: a duration of a row, in thirtieths.
void Duration(PesState& s) {
  const uint64_t table = s.gpr[1];
  const uint32_t index = uint32_t(s.gpr[2]);
  const uint64_t row = index < 4389 ? At<uint64_t>(table) + uint64_t(index) * 912 : At<uint64_t>(table + 8);
  uint64_t entry = At<uint8_t>(row) != 0 ? At<uint64_t>(row + 0x18) : 0;
  if (!entry) entry = 0x1436F2430;
  ReturnFloat(s, float(uint16_t((At<uint32_t>(entry + 4) >> 10) & 1023)) / 30.0f);
}

}  // namespace

PES_REPLACE_ANSWERS(14063CD80, NameNobody, 8, {s.gpr[1], 8})
PES_REPLACE_ORDERS_ANSWERS(140654DE0, WithTheDistance, 8)
PES_REPLACE_ORDERS(140655BF0, WithHisSpeed)
PES_REPLACE_ANSWERS(1406ABBA0, TheOne, 8)
PES_REPLACE_ANSWERS(1406ABDD0, IsBitClear, 1)
PES_REPLACE_ORDERS_ANSWERS(1406AECF0, Build, 8, {s.gpr[1], 0xD6})
PES_REPLACE_ANSWERS_A_FLOAT(1406AF720, Duration)
