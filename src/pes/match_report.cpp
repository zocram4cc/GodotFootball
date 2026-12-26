#include "pes/match_report.hpp"

#include <algorithm>
#include <cstring>
#include <iterator>

namespace pes {
namespace {

constexpr int kMen = 40;
// A man's counts (0x1408C8F50): of each of 177 kinds of event nine numbers, the stretches of the match and, last, its shoot-out.
constexpr size_t kSideStride = 0x59650, kFirstMan = 0x64D8, kManStride = 0x2134, kCounts = 8, kKindStride = 0x24;
constexpr int kStretches = 8, kShootOut = 8, kGoalScored = 0;
// The events behind the rows of PES's own statistics (0x1404EB4E0), in the order of Count.
constexpr int kKind[int(Count::kAll)] = {0x06, 0x11, 0x37, 0x38, 0x3F, 0x3D, 0x16, 0x17, 0x1E, 0x4E, 0x32, 0x85};
// How long each side had the ball, minute by minute (0x1408C70E0).
constexpr size_t kPossession[2] = {0x2C, 0x5967C};
constexpr int kMinutes = 119;
constexpr float kRoundsUp = 0.005f;  // 0x1425B8708
constexpr size_t kPeriodsPlayed = 0x108DAC;  // a bit each; the fifth is the shoot-out
constexpr uint8_t kShootOutPlayed = 1 << 4;
// Goals, cards and changes, each kind in a list of its own (0x1404EBB00).
struct List { size_t first, count; };
constexpr List kLists[] = {{0x108DBC, 0x10ACAF}, {0x10ACB0, 0x10B2F0}, {0x10B2F4, 0x10B4D4}};
constexpr size_t kEventStride = 0x28;
constexpr int kPeriodStart_min[] = {0, 45, 90, 105}, kPeriodEnd_min[] = {45, 90, 105, 120};  // 0x1420BE4F0
constexpr size_t kNameStride = 0x188, kName = 0x38;
// A man's record as the individual records read it (0x1404EAD30, 0x1404DCEE0).
constexpr size_t kCameOn = 0x18EC, kWentOff = 0x18ED, kBegan = 0x1933, kRating = 0x1934, kPosition = 0x18F8, kKeeper = 0x18FC, kSpeed = 0x1B6C,
                 kDribbled = 0x1B90, kArea = 0x1938, kAreaTotal = 0x230;
constexpr uint8_t kNeverOn = 0xFF;
constexpr int kAreaRows = 14, kAreaColumns = 10, kAreaSteps = 5;
constexpr size_t kBestMan = 0x108DA4, kSquadMen = 0xA8, kSquadStride = 0x128, kSquadKey = 0x30;  // the key: a u16, and a u32 at +4
// Of a side: where the ball was while it attacked, a grid of 14 rows towards the other goal by 10, one for each of five periods (0x1408C9770);
// PES counts the five rows next to that goal and the low half of each word (0x1408C8980). And the places of its last ball wins, a ring: how many,
// the next one's slot, then 32 along the pitch and 32 across (0x1408CB2E0).
constexpr size_t kAttackGrid = 0xAE8, kAttackPeriod = 0x11A0, kWinsRing = 0x6308, kWinsAcross = 8 + sizeof(float) * kWins;
constexpr int kPeriods = 5, kFirstAttackingRow = 9, kFirstCentre = 3, kFirstRight = 7;
// PES's rows: the kind of event that fills each, and the one in its brackets; -1: none (0x1404DCA70).
struct Row { int row, kind, of; };
constexpr Row kRecordKinds[] = {{0, 0x00, -1}, {1, 0x03, -1}, {2, 0x02, -1}, {3, 0x04, -1}, {4, 0x06, 0x11}, {5, 0x16, 0x17}, {6, 0x1E, -1}, {7, 0x37, 0x38},
                                {8, 0x3D, -1}, {9, 0x3F, -1}, {10, 0x4E, -1}, {12, 0x43, -1}, {15, 0x31, 0x32}, {16, 0x36, -1}};
constexpr Row kKeeperKinds[] = {{17, 0x83, 0x84}, {18, 0x85, -1}};

struct Event {  // PES's, all three kinds
  int32_t kind, side, period;
  uint8_t minute;
  uint8_t gap[3];
  uint32_t order;
  int32_t man;
  union {
    int32_t other;  // kMen and more: nobody
    uint8_t yellow;
  };
  uint32_t unknown;
  uint8_t own_goal;
  uint8_t end[7];
};
static_assert(sizeof(Event) == kEventStride);

template <class T>
T At(const uint8_t* from) {
  T v;
  std::memcpy(&v, from, sizeof v);
  return v;
}

int ManSum(const uint8_t* man, int kind, int from, int to) {
  int sum = 0;
  for (int i = from; i < to; ++i) sum += At<int32_t>(man + kCounts + kKindStride * kind + sizeof(int32_t) * i);
  return sum;
}

int Sum(const uint8_t* record, int side, int kind, int from, int to) {
  int sum = 0;
  for (int man = 0; man < kMen; ++man) sum += ManSum(record + kSideStride * side + kFirstMan + kManStride * man, kind, from, to);
  return sum;
}

void PutName(const uint8_t* names, int side, int man, char (&to)[48]) {
  to[0] = 0;
  if (man >= 0 && man < kMen) std::strncpy(to, reinterpret_cast<const char*>(names + kNameStride * (kMen * side + man) + kName), sizeof to - 1);
}

bool IsBest(const uint8_t* record, const uint8_t* squad, int man) {
  const uint8_t* const best = record + kBestMan;
  const uint8_t* const key = squad + kSquadMen + kSquadStride * man + kSquadKey;
  return At<uint32_t>(best + 4) && At<uint32_t>(key + 4) == At<uint32_t>(best + 4) && At<uint16_t>(key) == At<uint16_t>(best);
}

void ReadManRecord(const uint8_t* from, const float* area_steps, ManRecord& to) {
  const auto count = [&](const Row& r) {
    to.value[r.row] = uint16_t(ManSum(from, r.kind, 0, kStretches));
    if (r.of >= 0) to.of[r.row] = uint16_t(ManSum(from, r.of, 0, kStretches));
  };
  for (const Row& r : kRecordKinds) count(r);
  to.keeper = At<uint32_t>(from + kKeeper) != 0;
  if (to.keeper)
    for (const Row& r : kKeeperKinds) count(r);
  to.position = uint8_t(At<uint32_t>(from + kPosition));
  to.minutes = uint8_t(from[kWentOff] - from[kCameOn]);
  to.rating = At<float>(from + kRating);
  to.speed_kmh = At<float>(from + kSpeed);
  to.dribbled_m = At<float>(from + kDribbled);
  const uint8_t* const area = from + kArea;
  const uint32_t total = At<uint32_t>(area + kAreaTotal);
  for (int row = 0; row < kAreaRows; ++row)
    for (int column = 0; column < kAreaColumns; ++column) {
      // As 0x1404DC600 and 0x1404DC690: the cell's share of the man's time, and the first step it does not pass.
      const uint32_t here = At<uint32_t>(area + 4 * (column + kAreaColumns * (kAreaRows - 1 - row)));
      const float share = total ? float(here) / float(total) : 0.0f;
      int step = 0;
      while (step < kAreaSteps - 1 && area_steps[step] < share) ++step;
      to.area[kAreaColumns * row + column] = uint8_t(step);
    }
}

// The men of a side in PES's order (0x1404EACC0).
// PES's percentages add to a hundred: the whole parts, then one more for the largest remainders.
void ReadAttack(const uint8_t* side, uint8_t (&out)[3]) {
  uint32_t third[3] = {};
  for (int period = 0; period < kPeriods; ++period)
    for (int row = kFirstAttackingRow; row < kAreaRows; ++row)
      for (int column = 0; column < kAreaColumns; ++column)
        third[column < kFirstCentre ? 0 : column < kFirstRight ? 1 : 2] += At<uint16_t>(side + kAttackGrid + kAttackPeriod * period + 4 * (column + kAreaColumns * row));
  const uint32_t all = third[0] + third[1] + third[2];
  float share[3] = {};
  int sum = 0;
  for (int i = 0; i < 3; ++i) {
    share[i] = all ? float(third[i]) / float(all) * 100.0f : 0;
    out[i] = uint8_t(share[i]);
    share[i] -= float(out[i]);
    sum += out[i];
  }
  int order[3] = {0, 1, 2};
  std::stable_sort(order, order + 3, [&](int a, int b) { return share[a] > share[b]; });
  for (int i = 0; sum && i < 100 - sum && i < 3; ++i) ++out[order[i]];
}

void ReadWins(const uint8_t* side, uint8_t& n, Place (&out)[kWins]) {
  const uint8_t* const ring = side + kWinsRing;
  const uint32_t count = At<uint32_t>(ring), next = At<uint32_t>(ring + 4);
  n = uint8_t(std::min<uint32_t>(count, kWins));
  for (uint32_t i = 0; i < n; ++i) {
    const uint32_t slot = (next - i - 1) % kWins;
    out[i] = {At<float>(ring + 8 + sizeof(float) * slot), At<float>(ring + kWinsAcross + sizeof(float) * slot)};
  }
}

void ReadManRecords(const uint8_t* record, const ReportTeams& teams, int side, MatchReport& out) {
  struct Listed { int man, began, position, came_on; } listed[kRecordMen];
  int n = 0;
  for (int man = 0; man < kMen && n < kRecordMen; ++man) {
    const uint8_t* const from = record + kSideStride * side + kFirstMan + kManStride * man;
    if (from[kCameOn] != kNeverOn) listed[n++] = {man, from[kBegan] != 0, int(At<uint32_t>(from + kPosition)), from[kCameOn]};
  }
  std::stable_sort(listed, listed + n, [](const Listed& a, const Listed& b) {
    if (a.began != b.began) return a.began > b.began;
    return a.began ? a.position < b.position : a.came_on < b.came_on;
  });
  out.men[side] = uint8_t(n);
  for (int i = 0; i < n; ++i) {
    const int man = listed[i].man;
    ManRecord& to = out.man[side][i] = {};
    ReadManRecord(record + kSideStride * side + kFirstMan + kManStride * man, teams.area_steps, to);
    std::strncpy(to.name, reinterpret_cast<const char*>(teams.names + kNameStride * (kMen * side + man) + kName), sizeof to.name - 1);
    to.shirt = At<uint16_t>(teams.shirts[side] + 2 * man);
    to.man_of_the_match = teams.squads[side] && IsBest(record, teams.squads[side], man);
  }
}

}  // namespace

void ReadMatchReport(const uint8_t* record, const ReportTeams& teams, MatchReport& out) {
  for (int side = 0; side < 2; ++side) {
    ReadManRecords(record, teams, side, out);
    ReadAttack(record + kSideStride * side, out.attack[side]);
    ReadWins(record + kSideStride * side, out.wins[side], out.won[side]);
  }
  double had[2] = {};
  for (int side = 0; side < 2; ++side)
    for (int i = 0; i < kMinutes; ++i) had[side] += At<float>(record + kPossession[side] + sizeof(float) * i);
  out.shoot_out = (record[kPeriodsPlayed] & kShootOutPlayed) != 0;
  for (int side = 0; side < 2; ++side) {
    out.possession[side] = had[0] + had[1] > 0 ? uint8_t((float(had[side] / (had[0] + had[1])) + kRoundsUp) * 100.0f) : 0;
    for (int row = 0; row < int(Count::kAll); ++row) out.count[side][row] = uint16_t(Sum(record, side, kKind[row], 0, kStretches));
    out.shoot_out_goals[side] = uint8_t(Sum(record, side, kGoalScored, kShootOut, kShootOut + 1));
  }

  out.events = 0;
  for (int next[std::size(kLists)] = {}; out.events < kMatchEvents;) {
    Event first;
    int from = -1;
    for (int i = 0; i < int(std::size(kLists)); ++i) {
      if (next[i] >= record[kLists[i].count]) continue;
      const Event e = At<Event>(record + kLists[i].first + kEventStride * next[i]);
      if (from < 0 || e.order < first.order) first = e, from = i;
    }
    if (from < 0) break;
    ++next[from];
    if (first.side < 0 || first.side > 1 || first.period < 0 || first.period > 3) continue;
    MatchEvent& to = out.event[out.events++];
    to.kind = MatchEventKind(from);
    to.side = uint8_t(first.side);
    to.period = uint8_t(first.period);
    const int minute = kPeriodStart_min[first.period] + first.minute, end = kPeriodEnd_min[first.period];
    to.minute = uint8_t(std::min(minute, end));
    to.added = uint8_t(std::max(minute - end, 0));
    to.own_goal = to.kind == MatchEventKind::kGoal && first.own_goal;
    to.red = to.kind == MatchEventKind::kCard && !first.yellow;
    PutName(teams.names, first.side, first.man, to.name);
    PutName(teams.names, first.side, to.kind == MatchEventKind::kCard || to.own_goal ? kMen : first.other, to.other);
  }
}

}  // namespace pes
