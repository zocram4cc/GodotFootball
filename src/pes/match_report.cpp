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

int Sum(const uint8_t* record, int side, int kind, int from, int to) {
  int sum = 0;
  const uint8_t* counts = record + kSideStride * side + kFirstMan + kCounts + kKindStride * kind;
  for (int man = 0; man < kMen; ++man, counts += kManStride)
    for (int i = from; i < to; ++i) sum += At<int32_t>(counts + sizeof(int32_t) * i);
  return sum;
}

void PutName(const uint8_t* names, int side, int man, char (&to)[48]) {
  to[0] = 0;
  if (man >= 0 && man < kMen) std::strncpy(to, reinterpret_cast<const char*>(names + kNameStride * (kMen * side + man) + kName), sizeof to - 1);
}

}  // namespace

void ReadMatchReport(const uint8_t* record, const uint8_t* names, MatchReport& out) {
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
    PutName(names, first.side, first.man, to.name);
    PutName(names, first.side, to.kind == MatchEventKind::kCard || to.own_goal ? kMen : first.other, to.other);
  }
}

}  // namespace pes
