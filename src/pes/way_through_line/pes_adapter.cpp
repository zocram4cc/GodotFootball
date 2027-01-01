// 0x140608180: with the ball in front of it, whether nothing stands where a man's way to a point (0x140A62780 of the other team)
// crosses the line 0x140599D90 gives for his team. One rule, all questions PES's, so it stays in one place.
#include <cmath>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(140A92D40) X(140439EF0) X(14043A0A0) X(140A62780) X(140439F90) X(140599D90) \
  X(140A90D80) X(1405A3080)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::AddressOf;
using pes::carrier::Main;
using pes::carrier::Vec3;

constexpr uint64_t kTeamsAnalysis = 0x18, kAnalysisBall = 0x2482C, kField = 0x2AA8, kBodyPlace = 0x55C, kTeamForward = 0x254;
constexpr uint64_t kEntryBelow = 0xA8;  // three registers and 0x90 bytes

bool WayIsFree(PesState& s, uint64_t teams, int32_t man) {
  const pes::way_through_line::Numbers& n = pes::way_through_line::kPes;
  const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
  if (std::fabs(At<float>(analysis + kAnalysisBall + 8)) > At<float>(At<uint64_t>(Main() + kField) + 0x1C) - n.wide_margin_m) return false;
  const uint32_t team = man >= 11 && man < 22 ? 1 : 0;
  const uint64_t record = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), team);
  const int8_t forward = At<int8_t>(record + kTeamForward);
  const float toward = float(forward);
  if (toward * At<float>(analysis + kAnalysisBall) > At<float>(At<uint64_t>(Main() + kField) + 0x18) + n.deep_margin_m) return false;

  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  const Vec3& mine = At<Vec3>(body + kBodyPlace);
  const uint64_t field = At<uint64_t>(Main() + kField);
  const float post_z = (0.0f > mine.z ? -1.0f : 1.0f) * At<float>(field + 0x08);
  const float goal_x = toward * At<float>(field);
  float to_post = 0.0f;
  if (post_z != mine.z || goal_x != mine.x) {
    float radians = CallFromPesFrame<float>(s, pes_fn_140A92D40, goal_x - mine.x, post_z - mine.z);
    if (0.0f > radians) radians += 6.2831855f;
    to_post = radians * 57.295776f;
  }
  const float to_ball = CallFromPesFrame<float>(s, pes_fn_140439EF0, body + kBodyPlace, analysis + kAnalysisBall);
  if (n.post_apart_deg > std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, to_post, to_ball))) return false;

  const uint32_t other = team < 2 ? team ^ 1 : 0;
  float point[4] = {};
  CallFromPesFrame<uint64_t>(s, pes_fn_140A62780, AddressOf(point), teams, other);
  CallFromPesFrame<uint64_t>(s, pes_fn_140439F90, At<uint64_t>(teams + kTeamsAnalysis), uint32_t(uint8_t(forward)), man);
  const float line = CallFromPesFrame<float>(s, pes_fn_140599D90, teams, team);
  const Vec3 left{line, 0.0f, -n.line_half_m}, right{line, 0.0f, n.line_half_m};
  Vec3 crossing{0.0f, 0.0f, 0.0f};
  if (!CallFromPesFrame<bool>(s, pes_fn_140A90D80, AddressOf(crossing), AddressOf(right), AddressOf(left), body + kBodyPlace,
                              AddressOf(point)))
    return false;
  return !CallFromPesFrame<bool>(s, pes_fn_1405A3080, teams, man, AddressOf(crossing), 0, uint8_t(1));
}

// (teams, man) -> whether
void AskWay(PesState& s) {
  enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
  const uint64_t teams = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kEntryBelow;
  const bool free = WayIsFree(s, teams, man);
  s.gpr[RSP] += kEntryBelow;
  s.gpr[RAX] = free;
}

}  // namespace

PES_REPLACE_ANSWERS(140608180, AskWay, 1)
