// The tracking in PES's memory: stands for the translated 0x14092FF60.
#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "tracked_point.hpp"

#define PES_FUNCTIONS(X)                                                                                                         \
  X(140A489F0) X(140A48A30) X(140A627E0) X(140A48910) X(140439E50) X(140678950) X(140653480) X(140A57800) X(140653EA0)       \
  X(140928290) X(140A3E190)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes;
using namespace pes::tracked_point;

enum Register { RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kNumber = 0x18, kFirstEvent = 0xBE20, kSecondEvent = 0xAD38, kOver = 0xB5AC, kNewFor = 0xBBAC, kNewPoint = 0xBBC4;
constexpr uint64_t kNewValue = 0xBBB4, kNewFlags = 0xBBF4, kTeams = 0x7E0, kWorld = 0x7D8, kSense = 0xC8, kPlace = 0x624;
constexpr uint64_t kSince = 0x14AC, kFor = 0x14B0, kBefore = 0x14B8, kPoint = 0x14C4, kRecordBefore = 0x14D0, kRecordNow = 0x14DC;
constexpr uint64_t kTimeBefore = 0x14E8, kTime = 0x14EC, kSecondBefore = 0x14F0, kSecond = 0x14F4, kValueBefore = 0x14F8, kFlags = 0x1500;
constexpr uint64_t kMatchFrame = 0x1198, kPlaying = 0x1748, kSideOwn = 0x255, kSideMarked = 0x78, kTeamHolder = 0x2483C;
constexpr uint64_t kRecordEvent = 0x20, kRecordKind = 0x1494, kRecordPlace = 0x12B0, kRecordPoint = 0x14B8;
constexpr uint64_t kFrame = 2 * 8 + 168, kBase = 0x5F;

class Tracker {
 public:
  Tracker(PesState& s, uint64_t self, uint64_t state, uint64_t entry) : s_(s), self_(self), state_(state), bp_(entry - kBase) {}
  void Begin() {
    const int number = At<int32_t>(self_ + kNumber);
    At<uint32_t>(bp_ + 0x77) = number >= 11 && number < 22;
    At<uint8_t>(bp_ + 0x67) = 0;
    match_ = At<uint64_t>(carrier::Main() + carrier::kMainMatch);
  }
  bool Happening(int event) const { return At<int32_t>(self_ + kFirstEvent) == event || At<int32_t>(self_ + kSecondEvent) == event; }
  bool IsOver(int value) const { return At<int32_t>(self_ + kOver) == value; }
  void TakeOverWhatIsNew(uint32_t last_player) {
    if (At<uint32_t>(state_ + kFor) != At<uint32_t>(self_ + kNewFor)) At<uint32_t>(state_ + kSince) = At<uint32_t>(match_ + kMatchFrame);
    At<carrier::Vec3>(state_ + kBefore) = At<carrier::Vec3>(state_ + kPoint);
    At<carrier::Vec3>(state_ + kPoint) = At<carrier::Vec3>(self_ + kNewPoint);
    At<uint32_t>(state_ + kFor) = At<uint32_t>(state_ + kFor + 4);
    At<uint32_t>(state_ + kFor + 4) = At<uint32_t>(self_ + kNewFor);
    const uint32_t man = At<uint32_t>(self_ + kNewFor);
    if (man <= last_player) {
      const uint64_t record = Record(man);
      At<carrier::Vec3>(state_ + kRecordBefore) = At<carrier::Vec3>(state_ + kRecordNow);
      At<carrier::Vec3>(state_ + kRecordNow) = At<carrier::Vec3>(record + kRecordPlace);
    }
    At<uint32_t>(state_ + kValueBefore) = At<uint32_t>(state_ + kValueBefore + 4);
    At<uint32_t>(state_ + kValueBefore + 4) = At<uint32_t>(self_ + kNewValue);
    for (int k = 0; k < 3; ++k) {
      At<uint8_t>(state_ + kFlags + 2 * k) = At<uint8_t>(state_ + kFlags + 2 * k + 1);
      At<uint8_t>(state_ + kFlags + 2 * k + 1) = At<uint8_t>(self_ + kNewFlags + k);
    }
  }
  void SetChanged() { At<uint8_t>(bp_ + 0x67) = 1; }
  bool Changed() const { return At<uint8_t>(bp_ + 0x67) != 0; }
  int TeamLookedAt() {
    const uint32_t own = At<uint32_t>(bp_ + 0x77);
    const uint64_t side = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, carrier::Main(), own);
    if (At<uint8_t>(side + kSideOwn) != 0) return int(own);
    return own < 2 ? int(own ^ 1) : 0;
  }
  uint32_t WhoItIsAbout(uint32_t last_player, int team) {
    uint32_t man = CallFromPesFrame<uint32_t>(s_, pes_fn_140A627E0, At<uint64_t>(self_ + kTeams), 0);
    if (man > last_player) man = At<uint32_t>(At<uint64_t>(At<uint64_t>(self_ + kTeams) + 0x18) + kTeamHolder);
    if (man > last_player)
      man = At<uint32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, carrier::Main(), team) + kSideMarked);
    return man;
  }
  bool Playing(int man) const { return At<uint8_t>(match_ + man + kPlaying) != 0; }
  int StateOf(int man) { return At<int8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, carrier::Main(), man) + 1); }
  int RecordEvent(int man) { return At<int32_t>(Record(man) + kRecordEvent); }
  int RecordKind(int man) { return At<int32_t>(Record(man) + kRecordKind); }
  void TakeHisPoint(int man) { his_ = Record(man) + kRecordPoint; }
  uint64_t HisPoint() const { return his_; }
  float PointHeight() const { return At<float>(his_ + 4); }
  int Own() const { return At<int32_t>(self_ + kNumber); }
  int OwnTeam() const { return At<int32_t>(bp_ + 0x77); }
  int HisPointIsMeantFor(int man) { return At<int32_t>(Record(man) + kFor); }
  void AngleFromTheBall() {
    const uint64_t ball = At<uint64_t>(carrier::Main() + carrier::kMainBall);
    const uint64_t at = CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, ball);
    CallFromPesFrame(s_, pes_fn_140439E50, bp_ + 0x67, at, his_);
  }
  // the ticks 0x140678950 answers for a point, with the angle from the object to it; its other arguments: OPEN
  int TicksTo(uint64_t point) {
    const float angle = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140439E50, bp_ + 0x67, self_ + kPlace, point));
    return Ticks(point, angle);
  }
  int TicksOfMan(int man) { return CallFromPesFrame<int>(s_, pes_fn_140653480, At<uint64_t>(self_ + kTeams), man); }
  void KeepTheTime(int ticks) {
    At<int32_t>(state_ + kTimeBefore) = At<int32_t>(state_ + kTime);
    At<int32_t>(state_ + kTime) = ticks;
  }
  void KeepThePoint() {
    At<carrier::Vec3>(state_ + kBefore) = At<carrier::Vec3>(state_ + kPoint);
    At<carrier::Vec3>(state_ + kPoint) = At<carrier::Vec3>(his_);
  }
  float SecondPointHeight(uint64_t point) {
    CallFromPesFrame(s_, pes_fn_140653EA0, bp_ - 1, At<uint64_t>(self_ + kTeams), point, Own());
    return At<float>(bp_ + 3);
  }
  int TicksToTheSecond() {
    const uint64_t to = CallFromPesFrame<uint64_t>(s_, pes_fn_140439E50, bp_ + 0x67, self_ + kPlace, bp_ - 1);
    CallFromPesFrame(s_, pes_fn_140A48910, carrier::Main(), Own());  // its answer is not used
    return Ticks(bp_ - 1, At<float>(to));
  }
  void KeepTheSecondTime(int ticks) {
    At<int32_t>(state_ + kSecondBefore) = At<int32_t>(state_ + kSecond);
    At<int32_t>(state_ + kSecond) = ticks;
  }
  void Drop() { CallFromPesFrame(s_, pes_fn_140928290, state_ + kSince); }
  bool DeedWithin(int first, uint32_t kinds, int age) {
    const uint64_t done = At<uint64_t>(At<uint64_t>(self_ + kTeams) + 0xE0);
    const uint64_t deed = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, done, 0);
    if (static_cast<uint32_t>(At<int32_t>(deed) - first) > kinds - 1) return false;
    const float since = float(int32_t(At<uint32_t>(match_ + kMatchFrame) - At<uint32_t>(deed + 0x10)));
    return int32_t(uint32_t(int64_t(std::fabs(since)))) < age;
  }

 private:
  uint64_t Record(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, carrier::Main(), man); }
  int Ticks(uint64_t point, float angle) {
    At<int32_t>(bp_ + 0x67) = 2;
    At<int32_t>(bp_ + 0x77) = 0;
    At<int32_t>(bp_ + 0x7F) = 4;
    return CallFromPesFrame<int>(s_, pes_fn_140678950, At<uint64_t>(self_ + kWorld), self_ + kSense, point, bp_ + 0x7F, bp_ + 0x77,
                                 bp_ + 0x67, angle, 0, 1, 0);
  }

  PesState& s_;
  uint64_t self_, state_, bp_, match_ = 0, his_ = 0;
};

// (the object, what it remembers)
void TrackThePoint(PesState& s) {
  const uint64_t self = s.gpr[RCX], state = s.gpr[RDX], entry = s.gpr[RSP];
  Tracker he(s, self, state, entry);
  s.gpr[RSP] = entry - kFrame;
  Track(he, Numbers{});
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14092FF60, TrackThePoint, {s.gpr[RDX] + kSince, kFlags + 6 - kSince})
