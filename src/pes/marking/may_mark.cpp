// 0x140531490: before anybody is paired, which of ours may be given a man at all.
#include "../role.hpp"
#include "marking.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A3C9B0) X(140A63950) X(140A48910) X(140529D30) X(140A41CC0) X(140A48A10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::marking {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

constexpr uint64_t kTeamThrower = 0x4B10, kTeamFreeKickTaker = 0x4B3C;  // INF, of the match's team
constexpr uint64_t kTeamStoppageMan = 0x4B14;  // INF, of the team as ordered: a man a stoppage has other work for
constexpr uint64_t kTeamRoleGiven = 0xB748;    // a word a man: what he was given to do beside his order
constexpr int kStoppage = 2;                   // of the match's state of play
constexpr int kOrderUnknown6D = 0x6D;          // an order of ours that keeps a man from marking (which one: OPEN)
constexpr int kThrowIn = 2, kGoalKick = 3, kFreeKick = 5;

}  // namespace

void WhoMayMark(PesState& s, Marking& marking, const Side& side, uint64_t team) {
  const Numbers& n = kPes;
  const int ours = side.side;
  const uint64_t teams = side.teams;
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const uint64_t real = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), ours);
  const int restart = At<int32_t>(match + kMatchRestart);
  const int forward = At<int8_t>(real + kTeamForward);

  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t man = uint32_t(ours * kTeamSize + k);
    if ((uint32_t(man) > 21 || At<uint8_t>(match + kMatchOnThePitch + man) == 0)) continue;
    if (pes::CallFromPesFrame<bool>(s, pes_fn_140A3C9B0, match, man)) continue;  // in the wall at a free kick
    if (pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, teams, ours, int(kCounterTarget), man)) continue;
    const int order = At<int32_t>(team + kTeamOrders + 4 * k);
    if (order == kGoalCover || order == kOrderUnknown6D) continue;
    if (At<int32_t>(match + kMatchPlay) == kStoppage && At<uint32_t>(team + kTeamStoppageMan) == man) continue;
    const auto role = Role(At<int32_t>(real + kTeamPositions + 4 * k));
    if (role == Role::kGoalkeeper || IsPlayer(At<uint32_t>(team + kTeamMarks + 4 * k))) continue;
    const uint64_t motion = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), man);
    if (pes::CallFromPesFrame<bool>(s, pes_fn_140529D30, motion)) continue;  // his motion holds him

    if (restart == kThrowIn && int(man) == At<int32_t>(real + kTeamThrower)) continue;
    if (restart == kFreeKick) {
      if (float(forward) * At<float>(match + kMatchSpot) <= 0 &&
          pes::CallFromPesFrame<bool>(s, pes_fn_140A41CC0, real + kTeamShape, teams, man))
        continue;
      if (At<uint32_t>(real + kTeamFreeKickTaker) == man) continue;
    }
    if (At<int32_t>(team + kTeamRoleGiven + 4 * k) == kPassAndGoRun) continue;

    if (At<uint8_t>(team + kTeamHasTheBall) != 0) {  // with the ball ours only the back men may
      if (int32_t(role) >= int32_t(Role::kDefensiveMidfielder)) continue;
      if (At<int32_t>(match + kMatchPlay) != kInPlay && restart == kGoalKick) {
        if (At<int32_t>(match + kMatchGoalKickKind) == 1) continue;
        // At a goal kick a man by his place in the formation stays there; one who marked last time, from a little farther.
        const Vec3& there = At<Vec3>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man) + kMotionPosition);
        const Vec3& place = At<Vec3>(real + kTeamShape + kShapePlaces + 12 * k);
        const float near = IsPlayer(marking.marks_before[k]) ? n.by_his_place_marked : n.by_his_place;
        const float dz = place.z - there.z, dx = place.x - there.x;
        if (near * near > dz * dz + dx * dx) continue;
      }
    }
    marking.available[k] = 1;
  }
}

}  // namespace pes::marking
