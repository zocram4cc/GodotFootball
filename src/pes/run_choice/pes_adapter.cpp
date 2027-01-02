// Which men a kind of run takes (0x140602060), shared by the chance, counter, second-line, line-break, diagonal, pull-away and post-play runs: each
// says who may, where he would run and what that is worth; this picks the best of them up to the limit. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../runs/runs.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X) X(140A85AA0) X(141E53540) X(140601D80) X(1405AC450) X(140A429A0) X(140A42A30) X(140A42A40) X(140A40820)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::StackRoom;
using pes::runs::Context;
using pes::runs::kSelectorAction;
using pes::runs::kTeamStates;
using enum pes::runs::Run;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

constexpr uint32_t kChanceAlways = 0xD, kChanceOneOnly = 0xE;  // kinds of chance run (OPEN what they are): taken without the test, one a time

// A kind of run (an object in the manager): the men it weighs, best first once sorted, and what it knows of each.
struct Entry {
  uint32_t player;
  float worth;
};
constexpr uint64_t kEntries = 0x08, kTargets = 0x60, kMostAtOnce = 0xE4, kLinks = 0xE5, kStamps = 0xF0, kRecords = 0x120, kRecordBytes = 0x20,
                   kMayBeDropped = 0x280;
constexpr uint64_t kSelectorBytes = 0x2C8;
// Its table of functions.
constexpr uint64_t kMask = 0x20, kWorth = 0x28, kTarget = 0x30;
constexpr uint64_t kComparison = 0x140602040;  // handed to PES's sort
// The team.
constexpr uint64_t kTeamStampsOfRuns = 0x4C, kTeamByRank = 0xC060, kRankBytes = 8;
using pes::runs::kTeamBytes;
constexpr int kLastRankPicked = 10;

class Choice {
 public:
  Choice(PesState& s, uint64_t selector, uint64_t team, const Context& c) : s_(s), selector_(selector), team_(team), c_(c) {}

  void Choose() {
    const int action = Action();
    int under_way = 0;
    for (int man = 0; man < kTeamSize; ++man)
      if (At<int32_t>(c_.team + kTeamStates + 4 * man) == action) ++under_way;
    At<uint32_t>(selector_ + kMayBeDropped) = 0;
    if (under_way >= c_.limit && action != kChance) return;  // chance runs are weighed even when full: better ones replace them

    for (int man = 0; man < kTeamSize; ++man) Forget(man);
    const uint32_t may = CallFromPesFrame<uint32_t>(s_, Method(kMask), selector_, AddressOf(c_), team_);
    int chances[kTeamSize], count_of_chances = 0;
    const bool any = Weigh(may, chances, count_of_chances);
    if (!any) {
      for (int i = 0; i < count_of_chances; ++i) Forget(chances[i]);
      return;
    }
    CallFromPesFrame(s_, pes_fn_141E53540, selector_ + kEntries, uint64_t{kTeamSize}, uint64_t{sizeof(Entry)}, kComparison);
    under_way = Take(under_way);
    for (int i = 0; i < count_of_chances; ++i) Forget(chances[i]);
    if (action == kChance) DropTheSurplus(int8_t(uint8_t(under_way) - uint8_t(c_.limit)));
  }

 private:
  int Action() const { return At<int32_t>(selector_ + kSelectorAction); }
  void (*Method(uint64_t which) const)(PesState&) { return pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(selector_) + which)).fn; }
  uint32_t KindOf(int man) const { return At<uint32_t>(selector_ + kRecords + kRecordBytes * man); }
  void Forget(int man) { CallFromPesFrame(s_, pes_fn_140A85AA0, selector_ + kRecords + kRecordBytes * man, Action()); }
  // Entries past the eleventh read the first target, as PES's loop can.
  Entry& Ranked(int rank) const { return At<Entry>(selector_ + kEntries + sizeof(Entry) * rank); }
  static int ManOf(uint32_t player) { return player < kPlayers ? int(player % kTeamSize) : 0; }

  // Asks, for every man who may, where he would go and what it is worth. True: at least one is worth something.
  bool Weigh(uint32_t may, int (&chances)[kTeamSize], int& count_of_chances) {
    bool any = false;
    for (int man = 0; man < kTeamSize; ++man) {
      const uint32_t player = uint32_t(c_.side * kTeamSize + man);
      Entry& entry = Ranked(man);
      entry.player = player;
      if (!(may >> man & 1)) {
        At<uint32_t>(AddressOf(entry.worth)) = 0;
        continue;
      }
      Vec3 room;
      const uint64_t there = CallFromPesFrame<uint64_t>(s_, Method(kTarget), selector_, AddressOf(room), AddressOf(c_), player);
      Vec3& target = At<Vec3>(selector_ + kTargets + sizeof(Vec3) * man);
      if (there != AddressOf(target)) target = At<Vec3>(there);
      entry.worth = CallFromPesFrame<float>(s_, Method(kWorth), selector_, AddressOf(c_), player, team_);
      if (Action() == kChance) chances[count_of_chances++] = man;
      if (entry.worth != 0.0f) any = true;
    }
    return any;
  }

  // A run that would double a combination under way (a one-two, a pass and go) is not given, unless the man's style asks for it.
  bool IsSpokenFor(uint32_t player) {
    if (CallFromPesFrame<bool>(s_, pes_fn_140601D80, AddressOf(c_), player)) return false;
    return CallFromPesFrame<bool>(s_, pes_fn_1405AC450, c_.match_ai, c_.side, team_, player);
  }

  // Of the men worth exactly as much as the one at `rank` (PES looks from the second of the list on), one who is doing nothing and stands higher in
  // the run's order of preference takes his place.
  int Preferred(int& rank) const {
    int man = ManOf(Ranked(rank).player);
    for (int other = 1; other < kTeamSize; ++other) {
      const Entry& entry = Ranked(other);
      if (entry.player >= kPlayers || !(Ranked(rank).worth == entry.worth)) break;
      const int his = ManOf(entry.player);
      if (At<int32_t>(c_.team + kTeamStates + 4 * his) != 0) continue;
      const float* preference = &At<float>(c_.priorities);
      if (preference[his] > preference[man]) man = his, rank = other;
    }
    return man;
  }

  void Give(int man) {
    const int action = Action();
    CallFromPesFrame(s_, pes_fn_140A429A0, team_, man, action, selector_ + kRecords + kRecordBytes * man);
    CallFromPesFrame(s_, pes_fn_140A42A30, team_, man, At<uint8_t>(selector_ + kLinks + man));
    CallFromPesFrame(s_, pes_fn_140A42A40, team_, man, selector_ + kTargets + sizeof(Vec3) * man);
    At<uint32_t>(team_ + kTeamStampsOfRuns + 4 * man) = At<uint32_t>(selector_ + kStamps + 4 * man);
  }

  // Down the list while there is worth; returns how many are under way with the new ones.
  int Take(int under_way) {
    bool one_only_taken = false;
    for (int rank = 0; !(Ranked(rank).worth <= 0.0f);) {
      const uint32_t player = Ranked(rank).player;
      const int action = Action(), man = ManOf(player);
      const bool tested = action == kChance ? KindOf(man) != kChanceAlways : action == kCounter || action == kLineBreak;
      if ((tested && IsSpokenFor(player)) || (one_only_taken && KindOf(man) == kChanceOneOnly)) {
        ++rank;
        continue;
      }
      const int taken = Preferred(rank);
      Give(taken);
      if (Action() == kChance && KindOf(taken) == kChanceOneOnly) one_only_taken = true;
      ++rank, ++under_way;
      if (under_way >= c_.limit || under_way >= At<uint8_t>(selector_ + kMostAtOnce) || rank > kLastRankPicked) break;
    }
    return under_way;
  }

  // More chance runs than the limit: the first by the team's order of the men whom the mask marked for dropping give up.
  void DropTheSurplus(int surplus) {
    if (surplus <= 0) return;
    for (int nth = 0; nth < kTeamSize; ++nth) {
      const uint32_t player = At<uint32_t>(c_.team + kTeamByRank + kRankBytes * (c_.side * kTeamSize + nth));
      if (player >= kPlayers) return;
      const int man = int(player % kTeamSize);
      if (At<int32_t>(team_ + kTeamStates + 4 * man) != Action() || !(At<int32_t>(selector_ + kMayBeDropped) >> man & 1)) continue;
      CallFromPesFrame(s_, pes_fn_140A40820, team_, man);
      if (--surplus <= 0) return;
    }
  }

  PesState& s_;
  const uint64_t selector_, team_;
  const Context& c_;
};

// (the kind of run, the team, what the manager handed out)
void ChooseRunners(PesState& s) {
  const StackRoom room(s, 0xC8);
  Choice(s, s.gpr[RCX], s.gpr[RDX], At<Context>(s.gpr[R8])).Choose();
}

// (entry, entry): the worthier first
void WorthierFirst(PesState& s) {
  const float a = At<Entry>(s.gpr[RCX]).worth, b = At<Entry>(s.gpr[RDX]).worth;
  s.gpr[RAX] = uint32_t(a > b ? -1 : b > a ? 1 : 0);
}

}  // namespace

PES_REPLACE(140602060, ChooseRunners, {s.gpr[RCX], kSelectorBytes}, {s.gpr[RDX], kTeamBytes})
PES_REPLACE_ANSWERS(140602040, WorthierFirst, sizeof(int32_t))
