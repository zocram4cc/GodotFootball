// 0x140534A20: every frame for a computer team in play. It forgets last time's record, orders the opponents by how far they are toward our
// goal, has the passes pair them with our men (handover.cpp) and turns the pairs into MARK orders.
#include "marking.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140529C20) X(140A48A30) X(140A48A10) X(140A40BD0) X(140A604D0) X(14052F460) X(140A533A0) X(1405350D0) X(141E532E0) X(141E53540)       \
  X(1405346E0) X(140A40000) X(140A42940) X(140A40820) X(140A42A40) X(140A42A30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::marking {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

constexpr uint32_t kNoMan = 255;
constexpr uint64_t kTeamQueuedOrders = 0x278;  // an order that waits, its point and a byte, kOrderPlaceBytes a man
constexpr uint64_t kQueuedPoint = 4, kQueuedByte = 0x10;
constexpr uint64_t kMainSettings = 0x2C0, kSettingsNoMarking = 0x16;  // INF
constexpr uint64_t kMatchStoppedPlaced = 0x11D4, kMatchStoppedStage = 0x11B0;
constexpr int kStoppedStages = 21;             // stopped play is marked through the first stages of its placing
constexpr int kLevelMarks = 3;                 // what 0x140A604D0 is asked of the team's level
constexpr int kKickOff = 1, kThrowIn = 2, kCorner = 4;  // restarts, restart/restart.hpp
constexpr int kSupportsTheThrow = 0x23;        // an order
constexpr uint64_t kComparator = 0x140533C70;  // greatest key first

}  // namespace

void Mark(PesState& s, Marking& marking, const Side& side, uint64_t team, bool told_off) {
  const Numbers& n = kPes;
  const int ours = side.side;
  const auto real_team = [&](int which) { return pes::Call<uint64_t>(s, pes_fn_140A48A30, Main(), which); };
  const auto order_of = [&](uint64_t of, int k) { return At<int32_t>(of + kTeamOrders + 4 * k); };

  pes::Call(s, pes_fn_140529C20, AddressOf(marking));
  marking.unknown_1E94[0] = 0;
  marking.unknown_1E98 = 0;
  marking.unknown_1EA0 = 0;
  marking.unknown_1EA4 = 0;

  const uint64_t real = real_team(ours);
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  for (int k = 0; k < kTeamSize; ++k) {
    const bool counts_down = At<uint8_t>(real + kTeamHasTheBall) == 0 && At<int32_t>(match + kMatchPlay) != kStopped;
    marking.unknown_1F16[k] = 0;
    if (counts_down && marking.cooldown[k] > 0) {
      --marking.cooldown[k];
      continue;
    }
    if (!counts_down) marking.cooldown[k] = 0;
    marking.unknown_1F7C[k] = kNoMan;
    marking.unknown_1F50[k] = kNoMan;
    marking.unknown_1F24[k] = kNoMan;
  }

  // A team of a level that does not mark, or a moment at which nobody is marked: every MARK is taken back.
  const auto clear = [&] { pes::Call(s, pes_fn_14052F460, AddressOf(side), team); };
  int32_t level;
  pes::Call(s, pes_fn_140A40BD0, real_team(ours), AddressOf(level));
  if (!pes::Call<bool>(s, pes_fn_140A604D0, AddressOf(level), kLevelMarks)) return clear();
  if (At<uint8_t>(At<uint64_t>(Main() + kMainSettings) + kSettingsNoMarking) == 1) return clear();
  const uint64_t now = At<uint64_t>(Main() + kMainMatch);
  const int play = At<int32_t>(now + kMatchPlay);
  if (play != kInPlay && At<int32_t>(now + kMatchRestart) == kKickOff) return clear();
  if (play == kStopped && At<int32_t>(now + kMatchStoppedPlaced) == 0 && uint8_t(At<uint8_t>(now + kMatchStoppedStage) - 1) >= kStoppedStages)
    return clear();

  // With the ball won: the marks of a set piece being taken are held.
  if (At<uint8_t>(team + kTeamHasTheBall) != 0 && (pes::Call<bool>(s, pes_fn_140A533A0, side.teams, 0) || marking.set_piece_marks_held != 0)) {
    pes::Call(s, pes_fn_1405350D0, AddressOf(side), team, int(marking.set_piece_marks_held));
    if (!pes::Call<bool>(s, pes_fn_140A533A0, side.teams, 0) || At<int32_t>(match + kMatchPlay) == kInPlay) return;
    marking.set_piece_marks_held = 1;
    for (int k = 0; k < kTeamSize; ++k) {
      if (IsPlayer(At<uint32_t>(team + kTeamMarks + 4 * k)))
        pes::Call(s, pes_fn_140A42940, team, k, int(kMark));
      else if (order_of(real_team(ours), k) == kMark)
        pes::Call(s, pes_fn_140A40820, team, k);
    }
    return;
  }

  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t target = At<uint32_t>(team + kTeamMarks + 4 * k);
    if (IsPlayer(target))
      marking.marker_before[target % kTeamSize] = uint32_t(ours * kTeamSize + k);
    marking.unknown_2C[k] = IsPlayer(target) ? target : kNoMan;
  }

  // The opponents, by how far they are toward our goal a moment on; at a corner as numbered; a man who comes to a throw first of all.
  Listed listed[kTeamSize];
  const int restart = At<int32_t>(match + kMatchRestart);
  const int opponents = ours <= 1 ? ours == 0 : 0;
  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t man = uint32_t(opponents * kTeamSize + k);
    listed[k] = {k, k};
    if (At<int32_t>(match + kMatchPlay) == kInPlay || restart != kCorner) {
      const uint64_t body = pes::Call<uint64_t>(s, pes_fn_140A48A10, Main(), man);
      const uint32_t ahead = uint32_t(pes::Call<int>(s, pes_fn_141E532E0)) / uint32_t(n.look_ahead_divides_second);
      const float depth = float(ahead) * At<float>(body + 0x574) + At<float>(body + 0x55C);
      listed[k].key = int(float(At<int8_t>(team + kTeamForward)) * -1.0f * depth);
      if (restart == kThrowIn && order_of(real_team(opponents), k) == kSupportsTheThrow)
        listed[k].key = n.throw_in_supporter_first -
                        int(At<float>(pes::Call<uint64_t>(s, pes_fn_140A48A10, Main(), man) + 0x55C)) * At<int8_t>(team + kTeamForward);
    }
    At<uint32_t>(team + kTeamMarks + 4 * k) = kNoMan;
  }

  // Told off, or with the ball: nobody marks or faces the carrier.
  const bool has_ball = At<uint8_t>(team + kTeamHasTheBall) != 0;
  if (told_off || has_ball) {
    for (int k = 0; k < kTeamSize; ++k) {
      const int32_t order = order_of(real_team(ours), k);
      if (order == kMark || order == kMatchUp) pes::Call(s, pes_fn_140A40820, team, k);
    }
    return;
  }

  pes::Call(s, pes_fn_141E53540, AddressOf(listed[0]), int(kTeamSize), int(sizeof(Listed)), kComparator);
  pes::Call(s, pes_fn_1405346E0, AddressOf(marking), AddressOf(side), team, AddressOf(listed[0]));

  for (int k = 0; k < kTeamSize; ++k) {
    if (IsPlayer(At<uint32_t>(team + kTeamMarks + 4 * k))) {  // PES asks here again whether the ball is ours; it was not, above
      if (pes::Call<bool>(s, pes_fn_140A40000, order_of(team, k), int(kMark), ours * kTeamSize + k, team)) pes::Call(s, pes_fn_140A42940, team, k, int(kMark));
      continue;
    }
    // Nobody to mark: a cover order that waited behind the mark is given now; else the mark is taken back.
    const int32_t order = order_of(real_team(ours), k);
    if (order != kMark && order != kMatchUp) continue;
    const uint64_t queued = team + kTeamQueuedOrders + kOrderPlaceBytes * k;
    if (At<int32_t>(queued) == kCover) {
      const Vec3 point = At<Vec3>(queued + kQueuedPoint);
      const uint8_t byte = At<uint8_t>(queued + kQueuedByte);
      pes::Call(s, pes_fn_140A42940, team, k, int(kCover));
      pes::Call(s, pes_fn_140A42A40, team, k, AddressOf(point));
      pes::Call(s, pes_fn_140A42A30, team, k, int(byte));
    } else if (order_of(team, k) != kGoalCover) {
      pes::Call(s, pes_fn_140A40820, team, k);
    }
  }
}

}  // namespace pes::marking
