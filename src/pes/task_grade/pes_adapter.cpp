// Between PES's match and grade.hpp: a man's grade for a kind of task (0x140A40110).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "grade.hpp"

#define PES_FUNCTIONS(X) X(140A40050)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kTeamNotedKind = 0xA2A0, kTeamEach = 0x40, kTeamFlag1 = 0x29C, kTeamFlag34 = 0x290;

class Man {
 public:
  Man(PesState& s, int kind, uint32_t player, uint64_t team)
      : s_(s), kind_(kind), player_(player), team_(team), nth_(player <= uint32_t(kPlayers - 1) ? player % kTeamSize : 0) {}
  int PlainGrade() { return CallFromPesFrame<int>(s_, pes_fn_140A40050, uint32_t(kind_), player_, team_); }
  int NotedKind() const { return At<int32_t>(team_ + kTeamNotedKind + 4 * nth_); }
  bool FlagOfKind1() const { return At<uint8_t>(team_ + nth_ * kTeamEach + kTeamFlag1) != 0; }
  bool FlagOfKind34() const { return At<uint8_t>(team_ + nth_ * kTeamEach + kTeamFlag34) != 0; }

 private:
  PesState& s_;
  const int kind_;
  const uint32_t player_;
  const uint64_t team_, nth_;
};

// (the kind, the man, the team) -> the grade
void Grade(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const int kind = int32_t(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const uint64_t team = s.gpr[R8];
  s.gpr[RSP] = entry - kFrame;
  Man he(s, kind, player, team);
  const int grade = pes::task_grade::GradeFor(he, kind);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = uint32_t(grade);
}

}  // namespace

PES_REPLACE_ANSWERS(140A40110, Grade, 4)
