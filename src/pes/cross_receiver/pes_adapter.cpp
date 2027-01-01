// Between PES's match and receiver.hpp: whether another man already takes a receiver's place at a cross (0x14061B830).
#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "receiver.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30) X(140A714E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::cross_receiver;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kAskContext = 0x00, kAskSide = 0x18, kContextAnalysis = 0x18;
constexpr uint64_t kBodyAcross = 0x564, kTeamDirection = 0x254, kTeamJobs = 0xA2A0;  // the jobs: an int for each of the 11
constexpr uint64_t kAnalysisBallAcross = 0x24834;

void Answer(PesState& s, bool answer) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(answer); }

// 0x14061B830(asked, player, four men)
bool PlaceIsTaken(PesState& s, uint64_t asked, uint32_t me, uint64_t four) {
  const auto& n = kPes.covered;
  const uint64_t my_body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), me);
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(asked + kAskContext) + kContextAnalysis);
  const uint64_t my_team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(asked + kAskSide));
  const uint8_t direction = At<uint8_t>(my_team + kTeamDirection);
  const auto takes = [&](uint32_t other) {
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), other);
    return TakesMyPlace(At<float>(my_body + kBodyAcross), At<float>(body + kBodyAcross), At<float>(analysis + kAnalysisBallAcross));
  };
  for (int k = 0; k < 4; ++k) {
    const uint32_t other = At<uint32_t>(four + uint64_t(k) * 4);
    if (other <= 21 && takes(other)) return true;
  }
  for (uint32_t i = 0; i < 11; ++i) {
    const int32_t side = At<int32_t>(asked + kAskSide);
    const uint64_t lists = CallFromPesFrame<uint64_t>(s, pes_fn_140A714E0, At<uint64_t>(At<uint64_t>(asked + kAskContext) + kContextAnalysis), direction);
    const uint32_t other = At<uint32_t>(side < 2 ? lists + (uint64_t(int64_t(side) * 11) + i) * 8 : lists);
    if (other > 21) continue;
    if (other == me) break;
    const uint32_t number = other % 11;
    const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(asked + kAskSide));
    if (At<int32_t>(team + kTeamJobs + number * 4) != n.far_post_job) continue;
    if (takes(other)) return true;
  }
  return false;
}

void IsPlaceTaken(PesState& s) {
  const uint64_t asked = s.gpr[RCX], four = s.gpr[R8];
  const uint32_t me = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0x98;  // PES's stack at its calls
  const bool answer = PlaceIsTaken(s, asked, me, four);
  s.gpr[RSP] += 0x98;
  Answer(s, answer);
}

}  // namespace

PES_REPLACE_ANSWERS(14061B830, IsPlaceTaken, 1, {s.gpr[RCX], 0x20})
