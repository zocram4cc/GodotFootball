// Between PES's match and lanes.hpp: 0x142138220, (the table, the think, the attacking side). What PES lends lies on its stack, where PES has it.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "lanes.hpp"

#define PES_FUNCTIONS(X)                                                                                                    \
  X(140A48A30) X(140A48A10) X(140A48910) X(1421085B0) X(140A638C0) X(14063CD70) X(14063E9D0) X(1421B7D40) X(14063EA30)     \
  X(140470D00) X(140470D60) X(140A8F7C0) X(140A53DF0) X(140A90C20) X(141E53540) X(1421396E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::open_lanes;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x208;
// Places on its stack, from its stack pointer.
constexpr uint64_t kHeading = 0x40, kOne = 0x48, kEntry = 0x50, kEntryAt = 0x54, kEntryHeading = 0x60, kLaneFrom = 0x78, kLaneTo = 0x84,
                   kEdgeA = 0xA8, kEdgeB = 0xAC, kPointOne = 0xB0, kList = 0xC0;
constexpr uint64_t kTeamHeading = 0x250, kTeamDirection = 0x254, kMatchOnPitch = 0x1748, kClipKind = 0x01, kClipFlags = 0x08;
constexpr uint64_t kMarkAt = offsetof(Mark, at);
constexpr uint64_t kSortUp = 0x1421399C0, kSortDown = 0x1421399E0;  // PES's two orders of marks across, by the direction

class Think {
 public:
  Think(PesState& s, uint64_t stack)
      : s_(s), stack_(stack), table_(s.gpr[RCX]), think_(s.gpr[RDX]), side_(uint64_t(int64_t(int32_t(s.gpr[R8])))) {}

  void LookAtHisSide() {
    field_ = At<uint64_t>(Main() + kMainField);
    match_ = At<uint64_t>(Main() + kMainMatch);
    At<uint64_t>(stack_ + kOne) = match_;
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side_);
    float heading = At<float>(team + kTeamHeading) - 180;
    direction_ = float(int8_t(At<uint8_t>(team + kTeamDirection)));
    if (0 > heading) heading += 360;
    else if (!(heading < 360)) heading += -360;
    back_ = heading;
    At<float>(stack_ + kHeading) = heading;
  }
  float Direction() const { return direction_; }
  float HalfLength() const { return At<float>(field_); }
  float HalfWidth() const { return At<float>(field_ + 4); }
  float BackHeading() const { return back_; }

  void ListTheOpponents() {
    Ask<void>(pes_fn_1421085B0, stack_ + kList);
    const uint32_t other = uint32_t(side_) > 1 ? 0 : uint32_t(side_) == 0;
    for (uint32_t i = 0; i < uint32_t(kTeamSize); ++i) {
      const uint32_t player = other * kTeamSize + i;
      if (player >= uint32_t(kPlayers) || At<uint8_t>(match_ + player + kMatchOnPitch) == 0) continue;
      if (Ask<uint8_t>(pes_fn_140A638C0, think_, player) != 0) continue;
      const uint64_t motion = Ask<uint64_t>(pes_fn_140A48A10, Main(), player);
      const float key = direction_ * At<Vec3>(motion + kMotionPosition).x;
      const uint64_t entry = Ask<uint64_t>(pes_fn_14063CD70, stack_ + kOne, player, key);
      Ask<void>(pes_fn_14063E9D0, stack_ + kList, entry);
    }
  }
  int OpponentCount() { return Ask<int32_t>(pes_fn_1421B7D40, stack_ + kList); }
  void SortTheOpponents() { Ask<void>(pes_fn_14063EA30, stack_ + kList); }
  uint32_t Opponent(int nth) {
    player_ = At<uint32_t>(stack_ + kList + 4 + uint64_t(nth) * 8);
    return player_;
  }
  bool IsLeftOut(uint32_t player) {
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), player);
    const uint64_t clip = Ask<uint64_t>(pes_fn_140A48910, Main(), player);
    const int kind = At<int8_t>(clip + kClipKind);
    return kind == 17 || kind == 87 || ((At<uint8_t>(clip + kClipFlags) >> 2) & 1) != 0;
  }
  Vec3 BackOfHim(float metres) {
    At<uint32_t>(stack_ + kEntry) = player_;
    At<Vec3>(stack_ + kEntryAt) = At<Vec3>(motion_ + kMotionPosition);
    At<float>(stack_ + kEntryHeading) = back_;
    const uint64_t way = Ask<uint64_t>(pes_fn_140470D00, stack_ + kHeading, stack_ + kOne, 180.0f);
    Ask<void>(pes_fn_140A8F7C0, stack_ + kEntryAt, way, metres);
    return At<Vec3>(stack_ + kEntryAt);
  }
  bool IsInShadowOf(const Mark& mark, const Numbers& n) {
    const uint64_t at = reinterpret_cast<uint64_t>(&mark);
    return Ask<uint8_t>(pes_fn_140A53DF0, think_, stack_ + kEntryAt, at + kMarkAt, mark.heading, n.shadow_m, n.shadow_1000, n.shadow_0) != 0;
  }

  void MakeTheShadowEdges(float degrees) {
    Ask<void>(pes_fn_140470D60, stack_ + kHeading, stack_ + kEdgeA, degrees);
    Ask<void>(pes_fn_140470D00, stack_ + kHeading, stack_ + kEdgeB, degrees);
  }
  void SetTheLane(const Vec3& from, const Vec3& to) {
    At<Vec3>(stack_ + kLaneFrom) = from;
    At<Vec3>(stack_ + kLaneTo) = to;
  }
  void CastTheShadow(const Mark& mark, float metres) {
    At<Vec3>(stack_ + kPointOne) = mark.at;
    Ask<void>(pes_fn_140A8F7C0, stack_ + kPointOne, stack_ + kEdgeA, metres);
    At<Vec3>(stack_ + kEntry) = mark.at;
    Ask<void>(pes_fn_140A8F7C0, stack_ + kEntry, stack_ + kEdgeB, metres);
  }
  bool CrossesTheLane(const Mark& mark, int edge, float& along) {
    const uint64_t at = reinterpret_cast<uint64_t>(&mark) + kMarkAt;
    const bool hit = Ask<uint8_t>(pes_fn_140A90C20, stack_ + kOne, stack_ + kHeading, stack_ + kLaneFrom, stack_ + kLaneTo, at,
                                  stack_ + (edge == 0 ? kPointOne : kEntry)) != 0;
    if (!hit || !(At<float>(stack_ + kHeading) >= 0)) return false;
    along = At<float>(stack_ + kOne);
    return true;
  }

  void SortTheMarksAcross() {
    Table& table = At<Table>(table_);
    Ask<void>(pes_fn_141E53540, table_ + offsetof(Table, mark), table.marks, uint32_t(sizeof(Mark)),
              direction_ == 1.0f ? kSortUp : kSortDown);
  }
  Vec3 PointOfTheStrip(float from, float to) {
    At<float>(stack_ + kOne) = from;
    At<float>(stack_ + kOne + 4) = to;
    Ask<void>(pes_fn_1421396E0, table_, stack_ + kEntry, stack_ + kOne);
    return At<Vec3>(stack_ + kEntry);
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t stack_, table_, think_, side_;
  uint64_t field_ = 0, match_ = 0, motion_ = 0;
  uint32_t player_ = 0;
  float direction_ = 0, back_ = 0;
};

void BuildTheLanes(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Table& table = At<Table>(s.gpr[RCX]);
  Think he(s, entry - kFrame);
  s.gpr[RSP] = entry - kFrame;
  BuildTheTable(he, table);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(142138220, BuildTheLanes, {s.gpr[RCX], sizeof(pes::open_lanes::Table)})
