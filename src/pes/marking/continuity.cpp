// 0x14052F720: a listed opponent goes back to the man who had him last time, at once in a transition; else a nearer free man may take him
// over. What is left is for pairing.cpp.
#include <cmath>

#include "marking.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(140A48910) X(140A627E0) X(140A62EA0) X(140A3E190) X(141E532D0) X(140A6E320) X(140529F60) X(140A533A0)       \
  X(14052A190) X(14062C400) X(14052C440) X(1408C50A0) X(140479470) X(140527140) X(141E5D4C0) X(1405C0F00) X(140526430) X(140533BC0)       \
  X(140528380) X(140529330) X(140529C00) X(14052EAB0) X(14052A080) X(14052A820)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::marking {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

constexpr uint64_t kMotionNow = 0x1A, kMotionContact = 0x1C;  // of what his body does: frames into the motion, and the frame it meets the ball
constexpr uint64_t kEventBy = 0x04, kEventFrame = 0x10, kEventRestart = 0x1C, kEventWay = 0x40;
constexpr uint64_t kTeamMustHold = 0xB70C, kTeamBusy = 0xB88C;  // INF; a word a man
constexpr uint64_t kBallHeight = 0x04;
constexpr uint64_t kTable = 0xBC, kRemainClose = 0x38, kRemainCloseFacing = 0x3C;  // defenceMark.o
constexpr int kFreeKick = 5, kCorner = 4;
constexpr int kEventPasses = 3, kEventOther = 0x10;  // the ball's events 1 to 3 and 16
constexpr int kFaceTheCarrier = 0x3A;

}  // namespace

void GiveBackOrHandOn(PesState& s, Marking& marking, const Side& side, uint64_t team, uint8_t count) {
  const Numbers& n = kPes;
  const int ours = side.side;
  const uint64_t teams = side.teams;
  const uint64_t events = At<uint64_t>(teams + kTeamsBallEvents);
  const uint64_t ball = At<uint64_t>(Main() + kMainBall);
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const int8_t forward = At<int8_t>(team + kTeamForward);
  const int opponents = ours <= 1 ? ours == 0 : 0;
  const auto call_team = [&](int which) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), which); };
  const auto body = [&](uint32_t man) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man); };
  const auto event = [&] { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0); };
  const auto frames = [&](float seconds) {
    return uint32_t(int64_t(pes::CallFromPesFrame<float>(s, pes_fn_141E532D0) * seconds + 0.5f));
  };
  const auto is_on = [&](uint32_t man) { return (uint32_t(man) <= 21 && At<uint8_t>(match + kMatchOnThePitch + man) != 0); };

  // The man at their ball; a pass or a shot of theirs names who played it.
  const uint32_t their_man = At<uint32_t>(call_team(opponents) + kTeamGoesForTheBall);
  uint32_t carrier = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
  if (!IsPlayer(carrier)) carrier = their_man;
  if (!IsPlayer(carrier)) {
    const int kind = At<int32_t>(event());
    if ((uint32_t(kind - 1) <= uint32_t(kEventPasses - 1) || kind == kEventOther) && At<int32_t>(event() + kEventBy) != ours)
      carrier = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A62EA0, teams, At<uint64_t>(event() + kEventBy));
  }

  // A transition: the ball in play between them, so everybody keeps his man at once.
  bool transition = false;
  if (IsPlayer(carrier)) {
    const uint64_t does = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), carrier);
    if (pes::CallFromPesFrame<bool>(s, pes_fn_140A6E320, int(At<int8_t>(does + 1))))
      transition = uint32_t(At<uint16_t>(does + kMotionNow)) < uint32_t(At<uint16_t>(does + kMotionContact)) + frames(n.after_contact_seconds);
    if (At<uint8_t>(does + 1) == uint8_t(kLongPass)) transition = true;
  }
  const uint64_t last = event();
  const int kind = At<int32_t>(last);
  if (uint32_t(kind - 1) <= uint32_t(kEventPasses - 1) || kind == kEventOther) {
    if (At<float>(ball + kBallHeight) > n.ball_in_the_air && kind == 3 && uint32_t(At<int32_t>(last + kEventWay) - 3) <= 1) transition = true;
    const int restart = At<int32_t>(last + kEventRestart);
    if (restart == kCorner && kind == 3) transition = true;
    if (restart == 3 && kind == 1) transition = true;
    if (uint32_t(At<int32_t>(match + kMatchFrame)) < uint32_t(At<int32_t>(last + kEventFrame) + n.fresh_frames)) transition = true;
  }
  const bool deep_restart = pes::CallFromPesFrame<bool>(s, pes_fn_140529F60, AddressOf(side));
  const uint64_t real = call_team(ours);
  const bool set_piece = pes::CallFromPesFrame<bool>(s, pes_fn_140A533A0, teams, 0);
  const bool must_hold = At<uint8_t>(team + kTeamMustHold) != 0;
  const uint32_t our_man = At<uint32_t>(real + kTeamGoesForTheBall);

  for (uint8_t i = 0; i < count; ++i) {
    const int32_t number = i < kTeamSize ? marking.to_mark[i] : 255;
    const uint32_t his = uint32_t(opponents * kTeamSize + number);
    if (!IsPlayer(his) || number >= kTeamSize) continue;
    const uint32_t before = marking.marker_before[number];
    if (!IsPlayer(before) || marking.marked_by[number] != 255) continue;
    const int marker = int(before % kTeamSize);
    if (pes::CallFromPesFrame<bool>(s, pes_fn_14052A190, AddressOf(side), before)) continue;

    const auto take = [&] {  // he is the old marker's again, and no longer to be placed
      marking.marked_by[number] = marker;
      marking.marks[marker] = number;
      marking.to_mark[i] = 255;
    };
    const auto park = [&] { marking.parked[i] = before; };
    if (pes::CallFromPesFrame<bool>(s, pes_fn_14062C400, teams, his)) {
      take();
      continue;
    }
    if (transition || deep_restart) {
      marking.marked_by[number] = marker;
      marking.marks[marker] = number;
      marking.to_mark[i] = 255;
      marking.available[marker] = 0;
      continue;
    }

    const Vec3& there = At<Vec3>(body(his) + kMotionPosition);
    const bool urgent = pes::CallFromPesFrame<bool>(s, pes_fn_14052C440, AddressOf(side), his);
    if (must_hold && urgent) {
      take();
      continue;
    }
    if (marking.available[marker] == 0 || (our_man == before && !urgent) || marking.marks[marker] != 255) continue;
    if (const uint16_t busy = At<uint16_t>(team + kTeamBusy + 2 * marker); busy != 0 && (busy != 5 || !urgent)) continue;

    // The man whose place in the formation faces the opponent's keeps him without more ado.
    const int place = pes::CallFromPesFrame<int>(s, pes_fn_1408C50A0, real + kTeamSheet, before % kTeamSize, 3);
    const uint32_t opposite = uint32_t(opponents * kTeamSize + place);
    if (IsPlayer(opposite) && marker == place && !urgent && is_on(opposite) &&
        !pes::CallFromPesFrame<bool>(s, pes_fn_140479470, At<uint64_t>(Main() + kMainPads), before)) {
      take();
      continue;
    }

    const Vec3& mine = At<Vec3>(body(before) + kMotionPosition);
    if (marking.cooldown[marker] != 0) {
      take();
      continue;
    }
    const int restart = At<int32_t>(match + kMatchPlay) == kInPlay ? 0 : At<int32_t>(match + kMatchRestart);
    const uint32_t better =
        pes::CallFromPesFrame<uint32_t>(s, pes_fn_140527140, AddressOf(marking), AddressOf(side), before, his, 0, 0);
    if (IsPlayer(better) && uint32_t(restart - kCorner) <= 1) {  // at a corner or a free kick a man clearly nearer is waited for
      const Vec3& other = At<Vec3>(body(better) + kMotionPosition);
      const float ox = other.x - there.x, oz = other.z - there.z, mx = mine.x - there.x, mz = mine.z - there.z;
      if (!(std::sqrt(oz * oz + ox * ox) + n.nearer_by > std::sqrt(mz * mz + mx * mx))) {
        park();
        continue;
      }
    }
    if (set_piece) {
      const uint64_t field = At<uint64_t>(Main() + kMainField);
      if (At<float>(field + kFieldBoxHalfWidth) > std::abs(there.z) &&
          float(-forward) * there.x > At<float>(field + kFieldBoxLine) - n.before_the_box) {
        take();
        continue;
      }
    }

    const uint64_t table = pes::CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, side.constants, kTable);
    const bool facing = pes::CallFromPesFrame<bool>(s, pes_fn_14052C440, AddressOf(side), his) &&
                        pes::CallFromPesFrame<bool>(s, pes_fn_1405C0F00, teams, before, kFaceTheCarrier);
    const float limit = At<float>(table + (facing ? kRemainCloseFacing : kRemainClose));
    if (restart == 0 && pes::CallFromPesFrame<bool>(s, pes_fn_140479470, At<uint64_t>(Main() + kMainPads), before)) {
      const float away = pes::CallFromPesFrame<float>(s, pes_fn_140526430, AddressOf(side), AddressOf(mine), AddressOf(there),
                                                      int(uint8_t(forward)), int(uint8_t(restart)));
      if (away != 0.0f) {
        const float x = there.x - mine.x, z = there.z - mine.z;
        if (z * z + x * x > limit * limit) {
          park();
          continue;
        }
      }
    }
    float zone[4] = {};
    pes::CallFromPesFrame(s, pes_fn_140533BC0, AddressOf(zone), AddressOf(side), before, his);
    if (!pes::CallFromPesFrame<bool>(s, pes_fn_140528380, AddressOf(marking), AddressOf(side), his, before, 0, AddressOf(zone))) continue;

    // Our men in the order of their distance to him: a free one within reach may take him over.
    const uint64_t list = At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisNearest + kNearestBytes * uint64_t(his);
    const float reach = pes::CallFromPesFrame<float>(s, pes_fn_140529330, teams, ours, his);
    bool kept = true;
    for (int k = 0; k < kTeamSize; ++k) {
      const Nearest& entry = At<Nearest>(ours < 2 ? list + sizeof(Nearest) * (ours * kTeamSize + k) : list);
      const uint32_t other = entry.player;
      if (!IsPlayer(other) || !is_on(other) || other == before || (other == our_man && !urgent)) continue;
      const int other_number = int(other % kTeamSize);
      if (marking.available[other_number] == 0) continue;
      if (At<Nearest>(ours < 2 ? list + sizeof(Nearest) * (ours * kTeamSize + k) : list).distance_squared >= reach * reach) break;
      if (At<uint16_t>(team + kTeamBusy + 2 * other_number) != 0 &&
          (pes::CallFromPesFrame<uint16_t>(s, pes_fn_140529C00, team, marker) != 5 || !urgent))
        continue;
      const int order = At<int32_t>(team + kTeamOrders + 4 * other_number);
      if ((order == kPress && !urgent) || (order == kDelay && !urgent)) continue;
      float other_zone[4] = {};
      pes::CallFromPesFrame(s, pes_fn_140533BC0, AddressOf(other_zone), AddressOf(side), other, his);
      if (!pes::CallFromPesFrame<bool>(s, pes_fn_140528380, AddressOf(marking), AddressOf(side), his, other, 0, AddressOf(other_zone))) continue;
      const uint32_t marked_now =
          uint32_t((side.side <= 1 ? side.side == 0 : 0) * kTeamSize + marking.marks[other_number]);
      bool may_take = true;
      if (IsPlayer(marked_now))
        may_take = pes::CallFromPesFrame<bool>(s, pes_fn_14052EAB0, AddressOf(marking), AddressOf(side), other, marked_now, his,
                                               int(uint16_t(marking.cooldown[other_number])), AddressOf(marking.unknown_1F16[other_number]), 255);
      if (better == other && pes::CallFromPesFrame<bool>(s, pes_fn_14052A080, AddressOf(marking), AddressOf(side), before, his, better)) {
        if (may_take) {
          park();
          kept = false;
          break;
        }
        continue;
      }
      if (!may_take) continue;
      if (!pes::CallFromPesFrame<bool>(s, pes_fn_14052A820, AddressOf(marking), AddressOf(side), before, other, his)) {
        park();
        kept = false;
        break;
      }
    }
    if (kept) take();
  }
}

}  // namespace pes::marking
