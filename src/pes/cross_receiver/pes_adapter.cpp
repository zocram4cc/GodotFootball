// Between PES's match and receiver.hpp: whether another man already takes a receiver's place at a cross (0x14061B830), and who is sent to join
// (0x14061BC50, 0x14061CB00).
#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "receiver.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30) X(140A714E0) X(140A50250) X(140A714A0) X(140A40050) X(140A40110) X(14044E020) X(140A489D0) X(140A64030) X(140A4C9A0) \
  X(140596C30) X(14061B590) X(140A42940) X(140A42A30)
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
constexpr uint64_t kBodyUp = 0x55C, kBodyAcross = 0x564, kTeamDirection = 0x254, kTeamJobs = 0xA2A0;  // the jobs: an int for each of the 11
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

constexpr uint64_t kAskTeam = 0x08;
constexpr uint64_t kMainField = 0x2AA8, kPitchBoxLine = 0x18, kFieldGoalArea = 0x14, kFieldBoxWidth = 0x1C, kAnalysisBallUp = 0x2482C;
constexpr uint64_t kTeamRoles = 0x4C00, kTeamMan = 0x40, kManOrder = 0x288, kManUnknown29C = 0x29C, kTeamUnknownC060 = 0xC060, kTeamAttack = 0xB8A4;

struct Pitch {
  float goal_area, box_line, box_width;
};
Pitch ThePitch() {
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  return {At<float>(field + kFieldGoalArea), At<float>(field + kPitchBoxLine), At<float>(field + kFieldBoxWidth)};
}

// The player at this place of the side's list (by what 0x140A714A0 sorts them: OPEN).
uint32_t Listed(uint64_t lists, int32_t side, uint32_t i) { return At<uint32_t>(side < 2 ? lists + (uint64_t(int64_t(side) * 11) + i) * 8 : lists); }

void GiveJob(PesState& s, uint64_t jobs, uint32_t number, int job, int order) {
  CallFromPesFrame(s, pes_fn_140A42940, jobs, number, job);
  CallFromPesFrame(s, pes_fn_140A42A30, jobs, number, order);
}

// 0x14061BC50(-, asked, jobs): with the ball out wide, one more man gets the job.
void SendOneMore(PesState& s, uint64_t asked, uint64_t jobs) {
  const auto& n = kPes.sent;
  const uint64_t context = At<uint64_t>(asked + kAskContext);
  const uint64_t analysis = At<uint64_t>(context + kContextAnalysis);
  const Pitch pitch = ThePitch();
  const float ball_across = At<float>(analysis + kAnalysisBallAcross);
  const uint64_t team = At<uint64_t>(asked + kAskTeam);
  const int8_t direction = At<int8_t>(team + kTeamDirection);
  if (!IsACrossingPlace(ball_across, float(direction) * At<float>(analysis + kAnalysisBallUp), pitch.goal_area, pitch.box_line, pitch.box_width)) return;
  if (CallFromPesFrame<int>(s, pes_fn_140A50250, context, At<uint32_t>(asked + kAskSide), 2) <= 0) return;
  const int32_t side = At<int32_t>(asked + kAskSide);
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  for (int i = 0; i < 11; ++i) {  // has somebody the job already
    const uint64_t player = uint64_t(int64_t(side) * 11) + uint64_t(i);
    if (player > 21 || At<uint8_t>(match + kMatchOnThePitch + player) == 0) continue;
    const uint64_t his_team = At<uint64_t>(asked + kAskTeam);
    if (At<int32_t>(his_team + kTeamJobs + uint64_t(i) * 4) == n.job && At<uint8_t>(his_team + kManOrder + uint64_t(i) * kTeamMan) == n.order) return;
  }
  const uint64_t lists = CallFromPesFrame<uint64_t>(s, pes_fn_140A714A0, At<uint64_t>(At<uint64_t>(asked + kAskContext) + kContextAnalysis), uint8_t(direction));
  for (uint32_t i = 0; i < 11; ++i) {
    const uint32_t player = Listed(lists, At<int32_t>(asked + kAskSide), i);
    if (player > 21) return;
    const uint64_t his_team = At<uint64_t>(asked + kAskTeam);
    const uint32_t number = player % 11;
    if (At<int32_t>(his_team + kTeamRoles + number * 4) < n.least_role) continue;
    const int job = At<int32_t>(jobs + kTeamJobs + number * 4);
    if (CallFromPesFrame<int>(s, pes_fn_140A40050, job) <= 0) continue;
    if (job == 1) {
      if (At<uint8_t>(At<uint64_t>(asked + kAskTeam) + uint64_t(number) * kTeamMan + kManUnknown29C) != 0) continue;
    } else if (job == 0x1D) {
      continue;
    } else if (job == 0x1E) {
      if (CallFromPesFrame<float>(s, pes_fn_14044E020, At<uint64_t>(asked + kAskTeam) + kTeamUnknownC060, player) > n.crowded) continue;
    }
    const auto has = [&](int what) {  // 0x140A64030, OPEN
      const uint32_t his_side = At<uint32_t>(asked + kAskSide);
      const uint64_t current = At<uint64_t>(asked + kAskTeam);
      const uint64_t who = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, Main(), his_side);
      return CallFromPesFrame<bool>(s, pes_fn_140A64030, player, what, who, current);
    };
    if (!has(2) && !has(3) && !has(9)) continue;
    if (CallFromPesFrame<bool>(s, pes_fn_140A4C9A0, At<uint64_t>(asked + kAskContext), player, n.look_side)) continue;
    if (job == 0x1E) {
      const uint64_t spot = s.gpr[RSP] + 0x20;  // PES's own stack
      CallFromPesFrame(s, pes_fn_140596C30, spot, At<uint64_t>(asked + kAskContext), player);
      if (!SpotSuits(At<float>(spot + 8), At<float>(analysis + kAnalysisBallAcross))) continue;
    }
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
    if (float(std::abs(double(At<float>(body + kBodyAcross)))) > pitch.goal_area) continue;
    if (pitch.box_line - n.back_of_box > float(direction) * At<float>(body + kBodyUp)) continue;
    GiveJob(s, jobs, number, n.job, n.order);
    return;
  }
}

// 0x14061CB00(-, asked, jobs): the team pushes on, and one whose job counts for less joins the men in the box.
void OneJoins(PesState& s, uint64_t asked, uint64_t jobs) {
  const auto& n = kPes.joins;
  if (At<int32_t>(At<uint64_t>(asked + kAskTeam) + kTeamAttack) < n.least_attack) return;
  if (CallFromPesFrame<int>(s, pes_fn_140A50250, At<uint64_t>(asked + kAskContext), At<uint32_t>(asked + kAskSide), 2) <= 0) return;
  const Pitch pitch = ThePitch();
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(asked + kAskContext) + kContextAnalysis);
  if (pitch.box_width > float(std::abs(double(At<float>(analysis + kAnalysisBallAcross))))) return;
  const int8_t direction = At<int8_t>(At<uint64_t>(asked + kAskTeam) + kTeamDirection);
  if (pitch.box_line - n.before_box > float(direction) * At<float>(analysis + kAnalysisBallUp)) return;
  // PES hands 0x140A714A0 the direction sign extended here, zero extended elsewhere.
  const uint64_t lists = CallFromPesFrame<uint64_t>(s, pes_fn_140A714A0, analysis, int32_t(direction));
  for (uint32_t i = 0; i < 11; ++i) {
    const uint32_t player = Listed(lists, At<int32_t>(asked + kAskSide), i);
    if (player > 21) return;
    const uint32_t number = player % 11;
    if (At<int32_t>(At<uint64_t>(asked + kAskTeam) + kTeamRoles + number * 4) < n.least_role) continue;
    const int job = At<int32_t>(jobs + kTeamJobs + number * 4);
    const int his_rank = CallFromPesFrame<int>(s, pes_fn_140A40110, job, player, jobs);
    if (CallFromPesFrame<int>(s, pes_fn_140A40050, n.job) > his_rank) continue;
    if (!CallFromPesFrame<bool>(s, pes_fn_14061B590, asked, player)) continue;
    GiveJob(s, jobs, number, n.job, n.order);
    return;
  }
}

void SendsOneMore(PesState& s) {
  const uint64_t asked = s.gpr[RDX], jobs = s.gpr[R8];
  s.gpr[RSP] -= 0x108;
  SendOneMore(s, asked, jobs);
  s.gpr[RSP] += 0x108;
}

void LetsOneJoin(PesState& s) {
  const uint64_t asked = s.gpr[RDX], jobs = s.gpr[R8];
  s.gpr[RSP] -= 0x38;
  OneJoins(s, asked, jobs);
  s.gpr[RSP] += 0x38;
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
PES_REPLACE_ORDERS(14061BC50, SendsOneMore, {s.gpr[R8] + kTeamJobs, 44})
PES_REPLACE_ORDERS(14061CB00, LetsOneJoin, {s.gpr[R8] + kTeamJobs, 44})
