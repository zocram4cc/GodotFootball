// Between PES's match and race.hpp (0x1405A1310).
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "race.hpp"

#define PES_FUNCTIONS(X)                                                                                                                     \
  X(140A627E0) X(140A48A10) X(140A76240) X(140439EF0) X(140A8F7C0) X(141E532D0) X(140A6C6D0) X(140458740) X(140A90D80) X(14043A0A0)          \
  X(140A489F0) X(140A58320)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x118;  // PES's stack below its caller's
// What PES lends its callees lies on its stack.
constexpr uint64_t kAngle = 0x30, kCrossing = 0x38, kHolderEnd = 0x48, kHisEnd = 0x58, kSpeed = 0x68;
constexpr uint64_t kPlayers = 0x1436F3DC8, kMatchAnalysis = 0x18, kAnalysisLists = 0x22E4C, kListBytes = 200, kPlaces = 0xB2;
constexpr uint64_t kMotionPosition = 0x55C;

struct Vec {
  float x, y, z;
};

class Race {
 public:
  Race(PesState& s, uint64_t match, int man, uint64_t place, uint64_t stack) : s_(s), match_(match), place_(place), stack_(stack), man_(man) {}

  int Holder() { return Ask<int32_t>(pes_fn_140A627E0, match_, 0u); }
  int Him() const { return man_; }
  float SquaredFromHolder(int holder) const {
    const uint64_t list = At<uint64_t>(match_ + kMatchAnalysis) + kAnalysisLists + uint64_t(holder) * kListBytes;
    const int side_start = man_ >= 11 ? 11 : 0;
    const uint32_t place = At<uint8_t>(list + int64_t(man_) + kPlaces) + side_start;
    return At<float>(list + uint64_t(place) * 8 + 4);
  }
  void StretchesTheHoldersWay(int holder, float along_m) {
    holder_ = Motion(holder);
    const uint64_t heads = Ask<uint64_t>(pes_fn_140A76240, holder_);
    const float angle = Ask<float>(pes_fn_140439EF0, holder_ + kMotionPosition, heads);
    At<Vec>(stack_ + kHolderEnd) = At<Vec>(holder_ + kMotionPosition);
    Move(kHolderEnd, angle, along_m);
  }
  float HolderSpeed(float share) {
    const float per_tick = share / TicksPerSecond();
    const Vec& v = At<Vec>(Ask<uint64_t>(pes_fn_140A6C6D0, holder_, stack_ + kSpeed, per_tick));
    return std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
  }
  float TicksPerSecond() { return Ask<float>(pes_fn_141E532D0); }
  float HisHeading(float share) {
    mine_ = Motion(man_);
    const float per_tick = share / TicksPerSecond();
    return Ask<float>(pes_fn_140458740, mine_, per_tick);
  }
  float StretchesHisWay(float along_m) {
    At<Vec>(stack_ + kHisEnd) = At<Vec>(place_);
    const float to_place = Ask<float>(pes_fn_140439EF0, mine_ + kMotionPosition, place_);
    Move(kHisEnd, to_place, along_m);
    return to_place;
  }
  bool TheWaysCross() {
    At<Vec>(stack_ + kCrossing) = {};
    return Ask<bool>(pes_fn_140A90D80, stack_ + kCrossing, mine_ + kMotionPosition, stack_ + kHisEnd, holder_ + kMotionPosition,
                     stack_ + kHolderEnd);
  }
  float Difference(float from, float to) { return Ask<float>(pes_fn_14043A0A0, from, to); }
  float SquaredFromCrossingToHolder() const { return SquaredFromCrossing(holder_); }
  float SquaredFromCrossingToHim() const { return SquaredFromCrossing(mine_); }
  int HisBodyKind() {
    const uint64_t body = Ask<uint64_t>(pes_fn_140A489F0, At<uint64_t>(kPlayers), uint32_t(man_));
    return Ask<int>(pes_fn_140A58320, body);
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Motion(int man) { return Ask<uint64_t>(pes_fn_140A48A10, At<uint64_t>(kPlayers), uint32_t(man)); }
  void Move(uint64_t point, float angle, float by_m) {
    float& slot = At<float>(stack_ + kAngle);
    slot = angle;
    if (0.0f > angle) slot = angle + 360.0f;
    else if (angle >= 360.0f) slot = angle - 360.0f;
    Ask<void>(pes_fn_140A8F7C0, stack_ + point, stack_ + kAngle, by_m);
  }
  float SquaredFromCrossing(uint64_t motion) const {
    const Vec& at = At<Vec>(motion + kMotionPosition);
    const Vec& cross = At<Vec>(stack_ + kCrossing);
    const float x = at.x - cross.x, z = at.z - cross.z;
    return z * z + x * x;
  }

  PesState& s_;
  const uint64_t match_, place_, stack_;
  const int man_;
  uint64_t holder_ = 0, mine_ = 0;
};

// (the match, the man, the place he makes for, an extra margin in metres) -> whether the holder is there first
void DoesTheHolderGetThereFirst(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Race race(s, s.gpr[RCX], int32_t(s.gpr[RDX]), s.gpr[R8], entry - kFrame);
  const float extra = s.x_f32(3);
  s.gpr[RSP] = entry - kFrame;
  const bool first = pes::holder_race::HolderGetsThereFirst(race, extra);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = first;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A1310, DoesTheHolderGetThereFirst, 1)
