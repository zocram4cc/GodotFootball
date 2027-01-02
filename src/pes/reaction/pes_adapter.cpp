// Between PES's match and reaction.hpp (0x1409FA0B0).
#include <bit>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "reaction.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48910) X(140A55D40) X(140A75BE0) X(140A3E190) X(141E532E0) X(140A57720) X(140A3E880) X(140A62EA0) \
  X(140A6E1E0) X(140A6E150) X(1404A53E0) X(141E532D0) X(140458740) X(14043A020)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x58, kAskerMe = 0x04, kAskerAi = 0x38, kAiEvents = 0xE0, kMainPads = 0x180;
constexpr uint64_t kPadBytes = 0x74, kPadMan = 0x20, kPadUnknown0D = 0x0D, kMatchClock = 0x1198, kRecordMove = 1, kRecordKind = 0x40;
constexpr uint64_t kAskedMove = 0x04, kAskedWay = 0x20, kAskedLevelAt = 0x5C;
constexpr int kPads = 24;

class Subject {
 public:
  Subject(PesState& s, uint64_t asker, uint64_t asked, uint64_t out)
      : s_(s), asker_(asker), asked_(asked), out_(out), sim_(At<uint64_t>(Main() + kMainBall)), pads_(At<uint64_t>(Main() + kMainPads)),
        events_(At<uint64_t>(At<uint64_t>(asker + kAskerAi) + kAiEvents)), match_(At<uint64_t>(Main() + kMainMatch)),
        me_(At<uint32_t>(asker + kAskerMe)), motion_(Call<uint64_t>(s, pes_fn_140A48A10, Main(), me_)),
        record_(Call<uint64_t>(s, pes_fn_140A48910, Main(), me_)) {}

  bool IsNotHeldByAPad() const {  // or held by one with the byte 0x0D set
    if (me_ > 21) return true;
    for (int pad = 0; pad < kPads; ++pad)
      if (At<uint32_t>(pads_ + pad * kPadBytes + kPadMan) == me_) return At<uint8_t>(pads_ + pad * kPadBytes + kPadUnknown0D) != 0;
    return true;
  }
  bool HasHisSideTheThing() { return Call<bool>(s_, pes_fn_140A55D40, pads_, uint32_t(SideOf(me_)), 1); }  // OPEN
  int Count() { return Call<int32_t>(s_, pes_fn_140A75BE0, motion_); }                                     // OPEN what it counts
  void Give(int level) { s_.wr(out_, uint32_t(level), 4); }
  bool MoveIsOne() const { return At<int32_t>(motion_ + kMotionAction) == 1; }
  uint32_t TicksSinceTheEvent() {
    const uint32_t clock = At<uint32_t>(match_ + kMatchClock);
    return clock - At<uint32_t>(Call<uint64_t>(s_, pes_fn_140A3E190, events_, 0) + 0x10);
  }
  uint32_t TicksASecond() { return Call<uint32_t>(s_, pes_fn_141E532E0); }
  float BallSpeedSquared() {
    const Vec3& v = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A57720, sim_));
    return v.z * v.z + v.x * v.x;
  }
  bool IsHitByHisSide() {
    const uint64_t event = Call<uint64_t>(s_, pes_fn_140A3E880, events_);
    const uint32_t by = Call<uint32_t>(s_, pes_fn_140A62EA0, At<uint64_t>(asker_ + kAskerAi), At<uint64_t>(event));
    return SideOf(by) == SideOf(At<uint32_t>(asker_ + kAskerMe));
  }
  bool IsHisMoveOneThatReacts() { return Call<bool>(s_, pes_fn_140A6E1E0, int32_t(At<int8_t>(record_ + kRecordMove))); }  // INF
  bool IsTheAskedMoveOneThatPoints() {
    return Call<bool>(s_, pes_fn_140A6E1E0, At<int32_t>(asked_ + kAskedMove)) ||
           Call<bool>(s_, pes_fn_140A6E150, At<int32_t>(asked_ + kAskedMove));
  }
  int AskedLevel() {
    way_ = At<Vec3>(asked_ + kAskedWay);
    return At<int32_t>(asked_ + kAskedLevelAt);
  }
  float DegreesFromTheAskedWay() {
    constexpr float kSlowest_mPerS = 0.6944444179534912f;  // 2.5 km/h as PES has it (2.5f / 3.6f is one step above)
    float bearing = 0;
    Call(s_, pes_fn_1404A53E0, AddressOf(bearing), AddressOf(way_));
    const float slowest = kSlowest_mPerS / Call<float>(s_, pes_fn_141E532D0);
    const float runs = Call<float>(s_, pes_fn_140458740, motion_, slowest);
    return Call<float>(s_, pes_fn_14043A020, runs, AddressOf(bearing));
  }
  int Kind() const { return At<int8_t>(record_ + kRecordKind); }

 private:
  PesState& s_;
  const uint64_t asker_, asked_, out_, sim_, pads_, events_, match_;
  const uint32_t me_;
  const uint64_t motion_, record_;
  Vec3 way_{};
};

// (the asker, -, what is asked of him, room for the level)
void SettlesHisLevelAtOnce(PesState& s) {
  const uint64_t asker = s.gpr[RCX], asked = s.gpr[R8], out = s.gpr[R9], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  Subject man(s, asker, asked, out);
  const bool settled = pes::reaction::SettlesAtOnce(man, {});
  s.gpr[RSP] = entry, s.gpr[RAX] = settled;
}

}  // namespace

PES_REPLACE_ANSWERS(1409FA0B0, SettlesHisLevelAtOnce, 1, {s.gpr[R9], 4})
