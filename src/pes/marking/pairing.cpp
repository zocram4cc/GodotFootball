// 0x140532F70: every opponent still without a man is given the nearest of ours in reach, taking a man off another opponent if he is the
// better choice for this one; the opponent so left is placed next.
#include "marking.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(140A40FD0) X(140A63880) X(14052C440) X(14052A190) X(140A4C720) X(140A74EC0) X(140529330) X(140622490)       \
  X(141E532E0) X(141E532D0) X(140533BC0) X(140527E10) X(140A533A0) X(140526890) X(140527140) X(14052A820) X(140528380) X(140526430)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::marking {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

constexpr uint64_t kTeamBusy = 0xB88C;                             // INF; a word a man
constexpr uint64_t kMatchPlacing = 0x14C4;                         // INF: a step of a restart's placing
constexpr uint64_t kTeamStaysUp = 0x4B48;                          // INF: a man left up front
constexpr uint64_t kTeamShape = 0xC48;                             // what PES hands its questions about the lines
constexpr uint64_t kShapeLines = 0x7B88, kShapePlaces = 0x3F04, kShapeSetMan = 0x7D60;  // the man's line, formation place; INF
constexpr int kFreeKick = 5, kGoalKick = 3, kForwardLine = 2;
constexpr uint32_t kNoMan = 255;

}  // namespace

void PairTheRest(PesState& s, Marking& marking, const Side& side, uint64_t team, uint8_t count) {
  const Numbers& n = kPes;
  const uint64_t teams = side.teams;
  const int ours = side.side;
  const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
  const auto call_team = [&](int which) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), which); };
  const auto body = [&](uint32_t man) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man); };
  const auto fps = [&] { return pes::CallFromPesFrame<int>(s, pes_fn_141E532E0); };
  const auto frames = [&](float seconds) {
    return uint32_t(int64_t(pes::CallFromPesFrame<float>(s, pes_fn_141E532D0) * seconds + 0.5f));
  };

  const uint64_t shape = call_team(ours) + kTeamShape;
  const uint64_t real = call_team(ours);
  const uint32_t lone = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A40FD0, real);
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  int restart = At<int32_t>(match + kMatchPlay) == kInPlay ? 0 : At<int32_t>(match + kMatchRestart);
  if (pes::CallFromPesFrame<bool>(s, pes_fn_140A63880, teams)) restart = 0;
  const int forward = At<uint8_t>(team + kTeamForward);
  const uint32_t our_man = At<uint32_t>(real + kTeamGoesForTheBall);

  for (uint8_t i = 0; i < count; ++i) {
    const int32_t number = marking.to_mark[i];
    const int opponents = ours <= 1 ? ours == 0 : 0;
    const uint32_t his = uint32_t(opponents * kTeamSize + number);
    if (!IsPlayer(his) || marking.marked_by[number] != int32_t(kNoMan)) continue;
    const Vec3& there = At<Vec3>(body(his) + kMotionPosition);
    // The man who was to wait for him.
    uint32_t waiting = marking.parked[i];
    marking.parked[i] = kNoMan;
    const bool is_lone = his == lone;
    const bool urgent = pes::CallFromPesFrame<bool>(s, pes_fn_14052C440, AddressOf(side), his);
    const uint64_t list = analysis + kAnalysisNearest + kNearestBytes * uint64_t(his);

    bool stolen = false, assigned = false;
    for (int k = 0; k < kTeamSize && !assigned; ++k) {
      const auto entry = [&]() -> const Nearest& { return At<Nearest>(side.side < 2 ? list + sizeof(Nearest) * (side.side * kTeamSize + k) : list); };
      const uint32_t man = entry().player;
      if (!IsPlayer(man) || (our_man == man && !urgent)) continue;
      const int mine = int(man % kTeamSize);
      const int32_t current = marking.marks[mine];
      if (marking.available[mine] == 0) continue;
      if (const uint16_t busy = At<uint16_t>(team + kTeamBusy + 2 * mine); busy != 0 && (busy != 5 || !urgent)) continue;
      const uint64_t now = At<uint64_t>(Main() + kMainMatch);
      if (At<uint8_t>(now + kMatchOnThePitch + man) == 0) continue;
      if (At<uint8_t>(real + kTeamHasTheBall) != 0 && marking.marks[mine] != int32_t(kNoMan)) continue;
      if (pes::CallFromPesFrame<bool>(s, pes_fn_14052A190, AddressOf(side), man)) continue;
      // At a goal kick a man stays where the formation wants him, unless the opponent is near that place.
      if (At<int32_t>(now + kMatchRestart) == kGoalKick && At<int32_t>(now + kMatchPlacing) == 0 &&
          At<int32_t>(shape + kShapeLines + 8 * mine) != kForwardLine &&
          pes::CallFromPesFrame<bool>(s, pes_fn_140A4C720, At<float>(shape + kShapePlaces + 12 * mine), there.x, forward, n.goal_kick_keeps))
        continue;

      const float away = entry().distance_squared;
      const int line = At<int32_t>(shape + kShapeLines + 8 * mine);
      const uint32_t since = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A74EC0, At<uint64_t>(teams + kTeamsBallEvents), At<uint64_t>(Main() + kMainMatch));
      if (restart != kFreeKick) {  // at a free kick however far
        float reach = pes::CallFromPesFrame<float>(s, pes_fn_140529330, teams, ours, his);
        if (line == kForwardLine && since < uint32_t(fps() * n.forward_seconds) && k == 0) reach += n.reach_more;
        if (pes::CallFromPesFrame<bool>(s, pes_fn_140622490, AddressOf(side), 255, his)) reach += n.reach_more;
        if (urgent && k < n.urgent_men)
          reach += n.reach_more;
        else if (since < frames(n.just_after_seconds))
          reach += n.reach_a_little_more;
        if (away > reach * reach) break;
      }

      float zone[4] = {};
      pes::CallFromPesFrame(s, pes_fn_140533BC0, AddressOf(zone), AddressOf(side), man, his);
      if (!pes::CallFromPesFrame<bool>(s, pes_fn_140527E10, AddressOf(marking), AddressOf(side), team, his, man,
                                       marking.parked[i], int(is_lone), int(urgent))) {
        if (man == waiting) waiting = kNoMan;
        continue;
      }
      // Whether he may leave the man he has.
      if (current != int32_t(kNoMan)) {
        if (pes::CallFromPesFrame<bool>(s, pes_fn_140A533A0, teams, 0) && (marking.set_piece_bits >> current & 1)) continue;
        if (marking.cooldown[mine] == 0) {
          uint32_t kept_waiting = waiting;
          if (pes::CallFromPesFrame<bool>(s, pes_fn_140526890, AddressOf(marking), AddressOf(side), current, man, his, AddressOf(kept_waiting)))
            stolen = true;
          else {
            if (waiting == man) waiting = kNoMan;
            continue;
          }
        } else {
          if (waiting == man) waiting = kNoMan;
          continue;
        }
      }

      const uint64_t his_body = body(man);
      const uint32_t better =
          pes::CallFromPesFrame<uint32_t>(s, pes_fn_140527140, AddressOf(marking), AddressOf(side), man, his, 1, int(is_lone));
      if (IsPlayer(better) && IsPlayer(waiting)) {
        const uint32_t other = man == waiting ? better : waiting;
        if (!pes::CallFromPesFrame<bool>(s, pes_fn_14052A820, AddressOf(marking), AddressOf(side), man, other, his)) continue;
      }
      if (!pes::CallFromPesFrame<bool>(s, pes_fn_140528380, AddressOf(marking), AddressOf(side), his, man, int(is_lone), AddressOf(zone))) {
        if (urgent && man != At<uint32_t>(real + kTeamGoesForTheBall) && At<int32_t>(shape + kShapeSetMan + 4 * mine) != 0 &&
            man != At<uint32_t>(real + kTeamStaysUp))
          continue;
        if (man == waiting) waiting = kNoMan;
        if (marking.marks[mine] == int32_t(kNoMan)) continue;
        const uint32_t his_now = uint32_t((ours <= 1 ? ours == 0 : 0) * kTeamSize + marking.marks[mine]);
        if (!pes::CallFromPesFrame<bool>(s, pes_fn_14052C440, AddressOf(side), his_now)) continue;
      }

      if (away > n.on_top_of_him_squared) {
        const float free = pes::CallFromPesFrame<float>(s, pes_fn_140526430, AddressOf(side), his_body + kMotionPosition, AddressOf(there),
                                                        forward, 0);
        if (free != 0.0f) {
          if (IsPlayer(waiting) && man != waiting &&
              !pes::CallFromPesFrame<bool>(s, pes_fn_14052A820, AddressOf(marking), AddressOf(side), man, waiting, his))
            continue;
          waiting = man;
        }
      }
      if (stolen) {
        if (IsPlayer(waiting)) {
          if (man != waiting && pes::CallFromPesFrame<bool>(s, pes_fn_14052A820, AddressOf(marking), AddressOf(side), man, waiting, his))
            waiting = man;
        } else {
          waiting = man;
        }
        continue;
      }
      if (marking.available[mine] == 0 || marking.marks[mine] != int32_t(kNoMan) || waiting == man) continue;
      if (IsPlayer(waiting)) {
        if (pes::CallFromPesFrame<bool>(s, pes_fn_14052A820, AddressOf(marking), AddressOf(side), man, waiting, his)) waiting = man;
        continue;
      }
      if (since < frames(n.just_after_seconds) && line == kForwardLine) {
        waiting = man;
        continue;
      }
      marking.marked_by[number] = mine;
      marking.marks[mine] = number;
      assigned = true;
    }

    // Nobody in reach: the man who was waiting takes him, and leaves his own to be placed next.
    if (marking.marked_by[number] != int32_t(kNoMan)) continue;
    if (!IsPlayer(waiting)) continue;
    const int taker = int(waiting % kTeamSize);
    if (!stolen && !urgent) {
      if (marking.available[taker] == 0) continue;
      if (marking.marks[taker] != int32_t(kNoMan)) continue;
    }
    bool again = false;
    if (const int32_t left = marking.marks[taker]; left != int32_t(kNoMan)) {
      marking.to_mark[i] = left;
      marking.parked[i] = kNoMan;
      marking.marks[taker] = int32_t(kNoMan);
      marking.marked_by[left] = int32_t(kNoMan);
      again = true;
      marking.cooldown[taker] = int16_t(frames(n.steal_cooldown_seconds));
      marking.stolen_by[taker] = waiting;
    }
    marking.marked_by[number] = taker;
    marking.marks[taker] = number;
    if (again) --i;  // the opponent left alone is next
  }
}

}  // namespace pes::marking
