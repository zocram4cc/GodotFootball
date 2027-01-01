// Between PES's match and its own answer about the pitch: 0x140A7A7B0, will the ball be in that part of the box.
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A72E70)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using pes::At;
using pes::CallFromPesFrame;

constexpr uint64_t kFrame = 0x38;  // PES's own stack below the return address: one push and 0x30
constexpr uint64_t kAskedBySide = 0x2, kPitch = 0x2AA8, kBoxLine = 0x18, kBoxHalfWidth = 0x1C, kTeamWay = 0x254;
constexpr uint32_t kParts = 9;  // OPEN which

bool IsBallThere(PesState& s, uint64_t asked, int32_t side, uint32_t frames) {
  if (At<uint8_t>(asked + (side < 2 ? side : 0) + kAskedBySide) == 0) return false;
  const uint64_t ball = At<uint64_t>(Main() + kMainBall), pitch = At<uint64_t>(Main() + kPitch);
  const Vec3 place = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball, frames));
  if (At<float>(pitch + kBoxLine) > std::abs(place.x)) return false;
  if (!(std::abs(place.z) <= At<float>(pitch + kBoxHalfWidth))) return false;
  uint8_t way = At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamWay);
  return (CallFromPesFrame<uint64_t>(s, pes_fn_140A72E70, pitch, place.x, place.z, AddressOf(way)) & kParts) != 0;
}

void AskBoxAhead(PesState& s) {
  const uint64_t asked = s.gpr[1], stack = s.gpr[4];
  const int32_t side = int32_t(s.gpr[8]);
  const uint32_t frames = uint32_t(s.gpr[9]);
  s.gpr[4] = stack - kFrame;
  const bool there = IsBallThere(s, asked, side, frames);
  s.gpr[4] = stack;
  s.gpr[0] = there;
}

}  // namespace

PES_REPLACE_ANSWERS(140A7A7B0, AskBoxAhead, 1, {s.gpr[4] + 8, 0x18, true})
