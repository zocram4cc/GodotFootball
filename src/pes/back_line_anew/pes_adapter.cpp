// The back line made anew of the men who are back (0x140687A80, asked by line_places). UNPROVEN.
#include <cmath>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(14063FA70) X(140A4C720) X(140A79640) X(140688300) X(140640C80)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::MenByLines;
using pes::shape::Shape;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr int kNobody = 255;

struct Found {
  int32_t man;
  float across;  // from the side of the pitch the team counts from
};
// What 0x140A79640 sorts, one block of 0xC8 bytes: it reads the counts
struct Rows {
  Found of[2][kTeamSize];
  uint8_t count[2], rank[kPlayers];
};
static_assert(sizeof(Rows) == 0xC8);
uint64_t Address(const void* it) { return reinterpret_cast<uint64_t>(it); }

bool Anew(PesState& s, uint64_t at, MenByLines& out, uint32_t& mask) {
  const pes::back_line_anew::Numbers n;
  const Shape& shape = At<const Shape>(at);
  if (At<uint8_t>(shape.tuning + 0xB0) == 0) return false;
  if (At<int32_t>(shape.match + 0x116C) != 1 && At<int32_t>(shape.match + 0x11D4) == 0) return false;

  const int32_t team = shape.side;
  const uint64_t analysis = shape.analysis;
  const float line = At<float>(analysis + int64_t(team) * 20 + 0x40);
  const uint8_t way = At<uint8_t>(shape.team + 0x254);
  const uint8_t back = pes::CallFromPesFrame<uint8_t>(s, pes_fn_14063FA70, team, shape.match, shape.team + 0xC48, 0);

  Rows rows{};
  for (auto& row : rows.of)
    for (Found& f : row) f = {kNobody, 0.0f};
  for (uint8_t& r : rows.rank) r = 10;
  uint8_t count = 0;
  float edge = At<float>(shape.pitch + 4);
  if (int8_t(way) >= 1) edge = -edge;

  // whether he is further up than `other` by more than the margin (0x140A4C720)
  const auto beyond = [&](float other, float his, float margin) {
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A4C720, other, his, way, margin);
  };
  for (int k = 0; k < kTeamSize; ++k) {
    const int32_t m = team * kTeamSize + k;
    if (uint32_t(m) >= kPlayers || At<uint8_t>(shape.match + int64_t(team) * kTeamSize + k + 0x1748) == 0) continue;
    const int32_t role = At<int32_t>(At<uint64_t>(at + 0x128) + k * 4);
    if (role == 0 || (role >= 3 && role <= 9)) continue;
    const uint64_t body = At<uint64_t>(at + 0x30 + uint64_t(int64_t(team) * kTeamSize + k) * 8);
    if (beyond(At<float>(analysis + 0x2482C), At<float>(body + 0x55C), n.behind_ball_m) && beyond(line, At<float>(body + 0x55C), n.past_line_m))
      continue;
    if (beyond(At<float>(analysis + 0x2482C), At<float>(body + 0x55C), n.level_ball_m) && beyond(line, At<float>(body + 0x55C), n.near_line_m))
      continue;
    ++count;
    mask |= 1u << (k & 31);
    const int row = m >= kTeamSize ? 1 : 0;
    rows.of[row][rows.count[row]] = {m, std::fabs(At<float>(body + 0x564) - edge)};
    ++rows.count[row];
  }
  if (count >= back) return false;
  pes::CallFromPesFrame(s, pes_fn_140A79640, Address(&rows), 0);

  pes::shape::MenOfALine& defenders = out.line[pes::shape::kDefenders];
  for (uint8_t j = 0;; ++j) {
    const Found& f = team < 2 && j < kTeamSize ? rows.of[team][j] : rows.of[0][0];
    if (uint32_t(f.man) >= kPlayers) break;
    const int place = f.man % kTeamSize;
    auto& man = defenders.man[j];
    man.place = uint8_t(place);
    man.kind = At<uint8_t>(At<uint64_t>(at + 0x128) + place * 4);
    // PES leaves two bytes of the analysis' address here
    man.unknown_02[0] = uint8_t(analysis >> 16);
    man.unknown_02[1] = uint8_t(analysis >> 24);
    man.across = 0.0f;
    ++defenders.men;
    ++defenders.on_the_pitch;
  }
  pes::CallFromPesFrame(s, pes_fn_140688300, at, Address(&out), 0, uint8_t(1));
  if (float(int8_t(At<uint8_t>(shape.team + 0x254))) * shape.ball_z > 0.0f) pes::CallFromPesFrame(s, pes_fn_140640C80, 0, Address(&out));
  return true;
}

// (shape, out, mask) -> whether the line was made anew
void BackLineAnew(PesState& s) {
  constexpr uint64_t kBelow = 0x1D8;  // two registers and 0x1C8 bytes
  const uint64_t shape = s.gpr[RCX], out = s.gpr[RDX], mask = s.gpr[R8];
  s.gpr[RSP] -= kBelow;
  const bool anew = Anew(s, shape, At<MenByLines>(out), At<uint32_t>(mask));
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = anew;
}

}  // namespace

PES_REPLACE_ANSWERS(140687A80, BackLineAnew, 1, {s.gpr[RDX], sizeof(MenByLines)}, {s.gpr[R8], 4})
