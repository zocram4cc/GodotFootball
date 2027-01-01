// 0x14060CA60 (rcx the match's AI, edx the man, r8 a place): a man told to be a target for crosses goes only to a place in his own lane of the
// formation, within 6 m across of it. Anyone else goes anywhere. UNPROVEN: not built, not compared.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"

void pes_fn_140A63950(PesState& s);
void pes_fn_140A48A30(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kTeamForward = 0x254, kTeamFormationAcross = 0x46EC, kTeamFormationBytes = 12;  // a vector a man
constexpr int kCentringTargets = 10;                                                              // team instruction
constexpr float kLane_m = 6.0f;
constexpr uint64_t kStack = 0x28;

bool InHisLane(PesState& s, uint64_t matchAi, uint32_t player, uint64_t place) {
  const int side = player >= uint32_t(kTeamSize) && player < kPlayers;
  if (!CallFromPesFrame<bool>(s, pes_fn_140A63950, matchAi, side, kCentringTargets, player)) return true;
  const int man = player < kPlayers ? int(player % kTeamSize) : 0;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t again = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const float formation = At<float>(team + kTeamFormationAcross + kTeamFormationBytes * uint64_t(man));
  const float across = float(At<int8_t>(again + kTeamForward)) * At<Vec3>(place).z;
  return kLane_m > std::fabs(formation - across);
}

void Lane(PesState& s) {
  const uint64_t matchAi = s.gpr[RCX], place = s.gpr[R8], entry = s.gpr[RSP];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kStack;
  s.gpr[RAX] = InHisLane(s, matchAi, player, place);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(14060CA60, Lane, 1)
