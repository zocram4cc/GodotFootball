// 0x140530320: at a corner or a free kick into our box, the best of ours in the air take the best of theirs in the air; the men the set piece
// singles out keep last time's marker or get the nearest.
#include <algorithm>
#include <cstddef>

#include "marking.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A533A0) X(140A48A30) X(140A41CC0) X(140A489F0) X(14124DAD0) X(1423E7FD0) X(140A627E0) X(140A714A0) X(140A63950) X(140A79640)       \
  X(140A79B20) X(140456EA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::marking {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

constexpr uint64_t kTeamShape = 0xC48;
// In the team's shape, men the set piece has other work for (INF).
constexpr uint64_t kShapeManOut = 0x3ECC, kShapeManLast = 0x3ED0, kShapeBitsOut = 0x7CC4;  // two men, and a bit a man
constexpr uint64_t kMainMode = 0x3B0;    // an object; while it says so (INF), threat and ranks are read from the analysis instead of the abilities
constexpr uint64_t kGiftsHeading = 0x1D, kGiftsJump = 0x2C, kGiftsHeight = 0x31;  // the man's abilities in the match
constexpr int kNoMarkerFor = 0x2D;       // an order of theirs that keeps a man out of the ranking (which one: OPEN)
constexpr int kRanked = 2 * kTeamSize;

// PES's ranked list, as the analysis keeps them: each side's men in order, and each man's place in it.
struct Ranking {
  struct Entry {
    uint32_t player;
    float value;
  } of[2][kTeamSize];
  uint8_t count[2];
  uint8_t rank[kRanked];
};
static_assert(sizeof(Ranking) == kNearestBytes && offsetof(Ranking, count) == 0xB0 && offsetof(Ranking, rank) == 0xB2);

Ranking Empty() {
  Ranking r{};
  for (auto& side : r.of)
    for (auto& entry : side) entry.player = 255;
  for (auto& place : r.rank) place = 10;
  return r;
}

}  // namespace

void MarkAtSetPiece(PesState& s, Marking& marking, const Side& side, uint8_t count) {
  const Numbers& n = kPes;
  const int ours = side.side;
  const uint64_t teams = side.teams;
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  if (!pes::CallFromPesFrame<bool>(s, pes_fn_140A533A0, teams, 0)) return;
  const auto call_team = [&](int which) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), which); };
  const auto opponents = [&] { return side.side <= 1 ? side.side == 0 : 0; };
  const auto on_pitch = [&](uint32_t man) { return At<uint8_t>(match + kMatchOnThePitch + man) != 0; };
  const uint64_t shape = call_team(ours) + kTeamShape;
  const auto kept_up = [&](uint32_t man) { return pes::CallFromPesFrame<bool>(s, pes_fn_140A41CC0, shape, teams, man); };
  const auto aerial = [&](uint32_t man) {  // height, jump and heading
    const uint64_t player = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), man);
    const auto gift = [&](uint64_t at) { return float(At<uint8_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, player) + at)); };
    const float height = gift(kGiftsHeight), jump = gift(kGiftsJump);
    return height + jump + gift(kGiftsHeading);
  };
  bool mode = false;
  if (const uint64_t object = At<uint64_t>(Main() + kMainMode); object != 0) mode = pes::CallFromPesFrame<bool>(s, pes_fn_1423E7FD0, object);

  // Our men still free, the best in the air first.
  Ranking markers = Empty(), threats = Empty();
  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t man = uint32_t(ours * kTeamSize + k);
    if (!IsPlayer(man) || !on_pitch(man) || marking.available[k] == 0 || marking.marks[k] != 255) continue;
    if (At<uint32_t>(shape + kShapeManOut) == man || kept_up(man) || (At<uint32_t>(shape + kShapeBitsOut) >> k & 1)) {
      marking.marked_by[k] = 255;  // PES's own slip: the record of their k-th man, not of ours
      continue;
    }
    float value = aerial(man);
    if (At<uint32_t>(shape + kShapeManLast) == man) value -= n.rated_last;
    const int which = man >= kTeamSize;
    markers.of[which][markers.count[which]++] = {man, value};
  }
  pes::CallFromPesFrame(s, pes_fn_140A79640, AddressOf(markers), 1);

  const uint32_t carrier = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
  uint16_t given = 0;  // a bit a man of ours, paired here
  const auto pair = [&](int marker, int number) {
    marking.marked_by[number] = marker;
    marking.marks[marker] = number;
  };
  // The man of ours nearest the opponent; poor and set-aside markers count as farther. Also free of last time's man, if asked.
  const auto nearest = [&](uint32_t his, bool without_history) {
    uint32_t best = 255;
    float best_value = n.farthest;
    for (int k = 0; k < kTeamSize; ++k) {
      const uint32_t man = uint32_t(side.side * kTeamSize + k);
      if (!on_pitch(man) || (given >> k & 1) || marking.available[k] == 0 || (without_history && marking.marks_before[k] != 255) ||
          marking.marks[k] != 255)
        continue;
      const Ranking& near = At<Ranking>(At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisNearest + kNearestBytes * uint64_t(man));
      float value = near.of[his >= uint32_t(kTeamSize)][near.rank[his]].value;
      if (At<uint32_t>(shape + kShapeManOut) == man) value += n.man_out;
      if (markers.rank[man] >= n.good_markers) value += n.poor_marker;
      if (kept_up(man)) continue;
      if ((At<uint32_t>(shape + kShapeBitsOut) >> k & 1) || At<uint32_t>(shape + kShapeManLast) == man) value += n.set_aside;
      if (best_value > value) {
        best = man;
        best_value = value;
      }
    }
    return best;
  };

  // The men the set piece singles out: last time's marker again, else the nearest. The man on the ball is left to the end.
  int carrier_at = -1;
  for (uint8_t i = 0; i < count; ++i) {
    const int32_t number = marking.to_mark[i];
    if (uint32_t(number) >= uint32_t(kTeamSize) || !(marking.set_piece_men >> number & 1)) continue;
    const uint32_t his = uint32_t(opponents() * kTeamSize + number);
    if (his == carrier) {
      carrier_at = i;
      continue;
    }
    int marker;
    if (const uint32_t before = marking.marker_before[number]; before != 255) {
      marker = IsPlayer(before) ? int(before % kTeamSize) : 0;
    } else {
      const uint32_t best = nearest(his, false);
      if (!IsPlayer(best)) continue;
      marker = int(best % kTeamSize);
    }
    pair(marker, number);
    marking.to_mark[i] = 255;
    given = uint16_t(given | 1 << marker);
  }
  if (carrier_at >= 0) {
    const int number = int(carrier % kTeamSize);
    int marker = -1;
    if (const uint32_t before = marking.marker_before[number]; before != 255)
      marker = IsPlayer(before) ? int(before % kTeamSize) : 0;
    else if (const uint32_t best = nearest(carrier, true); IsPlayer(best))
      marker = int(best % kTeamSize);
    if (marker >= 0) {
      pair(marker, number);
      marking.to_mark[carrier_at] = 255;
      given = uint16_t(given | 1 << marker);
    }
  }

  // Theirs still listed for the set piece, the best in the air first.
  const uint8_t forward = At<uint8_t>(call_team(opponents()) + kTeamForward);
  for (uint8_t i = 0; i < count; ++i) {
    const int32_t number = marking.to_mark[i];
    const uint32_t his = uint32_t(opponents() * kTeamSize + number);
    if (!IsPlayer(his) || !on_pitch(his) || !(marking.set_piece_bits >> number & 1)) continue;
    if (At<int32_t>(call_team(opponents()) + kTeamOrders + 4 * number) == kNoMarkerFor) continue;
    const uint64_t player = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), his);
    const int which = his >= uint32_t(kTeamSize);
    float value;
    if (mode) {
      const Ranking& by_mode =
          At<Ranking>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A714A0, At<uint64_t>(teams + kTeamsAnalysis), forward));
      value = by_mode.of[which][by_mode.rank[his]].value;
    } else {
      const auto gift = [&](uint64_t at) { return float(At<uint8_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, player) + at)); };
      const float height = gift(kGiftsHeight), jump = gift(kGiftsJump);
      value = height + jump + gift(kGiftsHeading);
      if (pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, teams, ours, int(kTightMarking), his)) value += n.tight_marked;
    }
    threats.of[which][threats.count[which]++] = {his, value};
  }
  pes::CallFromPesFrame(s, pes_fn_140A79640, AddressOf(threats), mode ? 0 : 1);

  // The man who takes the set piece is moved down, to the fourth threat or the last.
  if (const int theirs = opponents(); threats.count[theirs] > 1) {
    int32_t our_side = side.side;
    const int list = pes::CallFromPesFrame<int>(s, pes_fn_140456EA0, AddressOf(our_side));
    for (int j = 0; j < kTeamSize; ++j) {
      const uint32_t his = (list < 2 ? threats.of[list][j] : threats.of[0][0]).player;
      if (!IsPlayer(his) || At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchTaker) != his) continue;
      auto* of = threats.of[theirs];
      const int place = threats.count[theirs] > n.taker_place ? n.taker_place : threats.count[theirs] - 1;
      if (j > place)
        std::rotate(of + place, of + j, of + j + 1);
      else
        std::rotate(of + j, of + j + 1, of + place + 1);
      pes::CallFromPesFrame(s, pes_fn_140A79B20, AddressOf(threats));
      break;
    }
  }

  // Best against best.
  uint8_t next = 0;
  for (uint8_t j = 0; j < threats.count[opponents()]; ++j) {
    const uint32_t his = (j < kTeamSize ? threats.of[opponents()][j] : threats.of[0][0]).player;
    if (!IsPlayer(his)) break;
    while (true) {
      const uint32_t man = (side.side < 2 && next < kTeamSize ? markers.of[side.side][next] : markers.of[0][0]).player;
      if (!IsPlayer(man)) break;
      const int marker = int(man % kTeamSize);
      ++next;
      if (given >> marker & 1) continue;
      pair(marker, int(his % kTeamSize));
      if (j < kTeamSize) marking.to_mark[j] = 255;  // PES clears the list by the threat's place, not the opponent's
      break;
    }
  }
}

}  // namespace pes::marking
