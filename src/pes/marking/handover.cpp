// 0x1405346E0: PES's mark passes one after the other, then each new pairing is told at once or made to wait.
#include <cmath>

#include "marking.hpp"

#define PES_FUNCTIONS(X) \
  X(140531490) X(140531810) X(140531260) X(1405325E0) X(14052F4F0) X(140530320) X(14052F720) X(140532F70) X(140A489D0) X(1408C5020) X(140A3B320) X(140A62140)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::marking {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

constexpr uint32_t kNoMan = 255;

// How long the change of the man of `number` waits, in frames; -1: not at all.
int Wait(PesState& s, const Side& side, uint64_t team, int number) {
  const Numbers& n = kPes;
  const uint64_t squad = pes::Call<uint64_t>(s, pes_fn_140A489D0, Main(), side.side);
  const int which = pes::Call<int>(s, pes_fn_1408C5020, team + kTeamSheet);
  const uint32_t captain = pes::Call<uint32_t>(s, pes_fn_140A3B320, squad, which);
  uint8_t fit = uint8_t(n.unrated_fit);
  if (IsPlayer(captain) && IsOnThePitch(captain))
    fit = pes::Call<uint8_t>(s, pes_fn_140A62140, side.teams, uint32_t(side.side * kTeamSize + number), captain);
  if (float(fit) > n.no_wait_fit) return -1;
  const float share = !(n.full_wait_fit < float(fit)) ? 1.0f : !(float(fit) < n.no_wait_fit) ? 0.0f : (float(fit) - n.no_wait_fit) / (n.full_wait_fit - n.no_wait_fit);
  return int(share * n.longest_wait_frames);
}

}  // namespace

void HandOver(PesState& s, Marking& marking, const Side& side, uint64_t team, uint64_t order_of_opponents) {
  const uint64_t record = AddressOf(marking), who = AddressOf(side);
  uint8_t set_piece = 0;  // what the pass that lists the men to mark tells the later ones
  pes::CallFromPesFrame(s, pes_fn_140531490, record, who, team, order_of_opponents);
  pes::CallFromPesFrame(s, pes_fn_140531810, record, who, team);
  pes::CallFromPesFrame(s, pes_fn_140531260, record, who, team);
  pes::CallFromPesFrame(s, pes_fn_1405325E0, record, who, team, order_of_opponents, AddressOf(set_piece));
  pes::CallFromPesFrame(s, pes_fn_14052F4F0, record, who, team);
  pes::CallFromPesFrame(s, pes_fn_140530320, record, who, team, int(set_piece));
  pes::CallFromPesFrame(s, pes_fn_14052F720, record, who, team, int(set_piece));
  pes::CallFromPesFrame(s, pes_fn_140532F70, record, who, team, int(set_piece));

  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const int now = At<int32_t>(match + kMatchFrame);
  uint32_t waiting = 0;
  for (int k = 0; k < kTeamSize; ++k) {
    const int32_t target = marking.marks[k];
    if (target == int32_t(kNoMan)) continue;
    if (At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchPlay) == kInPlay) {
      if (const int wait = Wait(s, side, team, k); wait >= 0) {
        // Who marked this opponent before: a man who keeps his own man is not made to wait.
        int before = 0;  // PES takes the team's first man for "nobody"
        if (target < kTeamSize && IsPlayer(marking.marker_before[target])) before = int(marking.marker_before[target] % kTeamSize);
        if (before != k) {
          if (marking.pending[k] != target) {
            marking.pending[k] = target;
            marking.pending_since[k] = now;
            waiting |= 1u << k;
            continue;
          }
          if (int(std::abs(float(now - marking.pending_since[k]))) <= wait) {
            waiting |= 1u << k;
            continue;
          }
        }
      }
    }
    const int opponents = side.side <= 1 ? side.side == 0 : 0;
    At<int32_t>(team + kTeamMarks + 4 * k) = opponents * kTeamSize + target;
  }
  for (int k = 0; k < kTeamSize; ++k)
    if (!(waiting >> k & 1)) marking.pending[k] = int32_t(kNoMan), marking.pending_since[k] = 0;
}

}  // namespace pes::marking
