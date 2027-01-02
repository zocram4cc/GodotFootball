// 0x14063E010: how a man will see the goal so many ticks ahead. PES's own records of it are built in this frame by its own functions.
#include <bit>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "ahead.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(14063C560) X(140698320) X(140698340) X(140698C30) X(140699710)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::seen_ahead::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMotionPosition = 0x55C, kMotionVelocity = 0x574;
constexpr uint64_t kFrame = 0x418, kAhead = 0x30, kPlayer = 0x40, kMarks = 0xA0, kView = 0x250;
constexpr int kMarkCount = 15;
constexpr uint64_t kMarkBytes = 28;

// (teams, man, ticks ahead) -> al of the last of PES's calls
void SeenAhead(PesState& s) {
  const uint64_t teams = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const uint32_t ticks = uint32_t(s.gpr[R8]);
  s.gpr[RSP] -= kFrame;
  const uint64_t frame = s.gpr[RSP];

  const uint64_t motion = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(pes::carrier::kMatchMain), man);
  CallFromPesFrame(s, pes_fn_14063C560, frame + kPlayer, teams, man);
  const Vec3 then = pes::seen_ahead::PlaceAhead(At<Vec3>(motion + kMotionPosition), At<Vec3>(motion + kMotionVelocity), float(ticks));
  s.wr(frame + kAhead, std::bit_cast<uint32_t>(then.x), 4);
  s.wr(frame + kAhead + 4, std::bit_cast<uint32_t>(then.y), 4);
  s.wr(frame + kAhead + 8, std::bit_cast<uint32_t>(then.z), 4);
  for (int i = 0; i < kMarkCount; ++i) CallFromPesFrame(s, pes_fn_140698320, frame + kMarks + i * kMarkBytes);
  CallFromPesFrame(s, pes_fn_140698340, frame + kMarks, teams, frame + kPlayer, 0);
  CallFromPesFrame(s, pes_fn_140698C30, frame + kView, teams, frame + kPlayer, frame + kAhead, frame + kMarks, uint8_t(0));
  CallFromPesFrame(s, pes_fn_140699710, frame + kView);
  s.gpr[RSP] += kFrame;
}

}  // namespace

PES_REPLACE_ANSWERS(14063E010, SeenAhead, 1)
