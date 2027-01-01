// The tick in PES's memory: stands for the translated 0x1409257B0.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "director_tick.hpp"

#define PES_FUNCTIONS(X)                                                                                                        \
  X(140A48A30) X(140426950) X(140A48A10) X(140A75BE0) X(1417B2A20) X(140A6E150) X(140A85A70) X(141B55B10) X(140A75B20)       \
  X(1421019C0) X(140929A00) X(1421019B0) X(1409F4D40) X(1409F4DB0) X(142106110) X(14092F390) X(14092BBB0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes;
using namespace pes::director_tick;

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kOn = 0xC76E, kSideNumber = 0x18, kTime = 0x624, kAcross = 0x62C, kScene = 0x1A578, kLast = 0x1A590;
constexpr uint64_t kCount = 0xC6E8, kPass = 0xC697, kUsual = 0x980, kGathered = 0x4BE0, kFirst = 0xACE8, kSecond = 0xAD38;
constexpr uint64_t kExtra = 0xA230, kExtraSource = 0xC8, kMatchState = 0x116C, kStoppageKind = 0x1775;
constexpr uint64_t kEventMan = 4, kEventHasMan = 0x40, kManX = 0x55C;
constexpr uint64_t kViewKind = 0x874, kViewMode = 0x878, kViewPoint = 0x894, kViewBlend = 0x8C4;
constexpr uint64_t kModes = 0x1434A2480;  // PES's table of a mode for each option
constexpr uint64_t kFrame = 8 * 8 + 264, kScope = 0x60;

class Director {
 public:
  Director(PesState& s, uint64_t sp)
      : s_(s), self_(s.gpr[RCX]), event_(s.gpr[RDX]), out_(s.gpr[R8]), extra_(s.gpr[R9]), sp_(sp),
        match_(At<uint64_t>(carrier::Main() + carrier::kMainMatch)) {}
  int MatchState() const { return At<int32_t>(match_ + kMatchState); }
  void LookUpTheSide() {  // its answer is not used
    const int number = At<int32_t>(self_ + kSideNumber);
    CallFromPesFrame(s_, pes_fn_140A48A30, carrier::Main(), int(number >= 11 && number < 22));
  }
  bool IsOn() const { return At<uint8_t>(self_ + kOn) != 0; }
  uint8_t StoppageKind() const { return At<uint8_t>(match_ + kStoppageKind); }
  void Prepare() { CallFromPesFrame(s_, pes_fn_140426950, self_ + kScene); }
  float Time() const { return At<float>(self_ + kTime); }
  float Across() const { return At<float>(self_ + kAcross); }
  bool HasAMan() const { return At<uint64_t>(event_ + kEventHasMan) != 0; }
  void TakeTheMan() { man_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), At<uint32_t>(event_ + kEventMan)); }
  int HisOwnView() { return CallFromPesFrame<int>(s_, pes_fn_140A75BE0, man_); }
  int HisViewOption() { return CallFromPesFrame<int>(s_, pes_fn_140A75B20, man_); }
  int ModeOfTheOption(int option) const { return At<int32_t>(kModes + int64_t(option) * 4); }
  float HisX() const { return At<float>(man_ + kManX); }
  void OpenTheScope() { CallFromPesFrame(s_, pes_fn_1417B2A20, sp_ + kScope); }
  void CloseTheScope() { CallFromPesFrame(s_, pes_fn_141B55B10, sp_ + kScope); }
  bool Asks(int what) { return CallFromPesFrame<bool>(s_, pes_fn_140A6E150, what); }
  void SetViewKind(int kind) { At<int32_t>(out_ + kViewKind) = kind; }
  void SetViewMode(int mode) { At<int32_t>(out_ + kViewMode) = mode; }
  void SetPoint(float x, float z) { At<carrier::Vec3>(out_ + kViewPoint) = {x, 0.f, z}; }
  void SetBlend(int how) { CallFromPesFrame(s_, pes_fn_140A85A70, out_ + kViewBlend, how); }
  void ChooseAsUsual() {
    CallFromPesFrame(s_, pes_fn_1421019C0, self_ + kUsual, event_);
    CallFromPesFrame(s_, pes_fn_140929A00, self_, event_, out_, extra_);
    CallFromPesFrame(s_, pes_fn_1421019B0, self_ + kUsual, event_, extra_);
    CallFromPesFrame(s_, pes_fn_1409F4D40, self_);
  }
  void ForgetTheLast() {
    if (At<uint64_t>(self_ + kLast) != 0) At<uint64_t>(self_ + kLast) = 0;
    At<uint32_t>(self_ + kCount) = 0;
  }
  void Gather() { CallFromPesFrame(s_, pes_fn_1409F4DB0, self_ + kGathered, self_ + kFirst, self_ + kSecond); }
  uint8_t Pass() const { return At<uint8_t>(self_ + kPass); }
  void ExtraPass() {
    CallFromPesFrame(s_, pes_fn_142106110, self_ + kExtra, self_ + kFirst, self_ + kSecond, self_ + kExtraSource);
  }
  void Apply() {
    CallFromPesFrame(s_, pes_fn_14092F390, self_, self_ + kFirst, extra_);
    CallFromPesFrame(s_, pes_fn_14092BBB0, self_, self_ + kFirst);
  }

 private:
  PesState& s_;
  uint64_t self_, event_, out_, extra_, sp_, match_, man_ = 0;
};

// (the object, the event, room for the view, one more that is handed on)
void RunOneTick(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Director he(s, entry - kFrame);
  s.gpr[RSP] = entry - kFrame;
  At<uint64_t>(s.gpr[RSP] + 0x70) = uint64_t(-2);  // PES writes it in its frame; something below reads it
  Tick(he, Numbers{});
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(1409257B0, RunOneTick, {s.gpr[R8] + kViewKind, 8}, {s.gpr[R8] + kViewPoint, 12}, {s.gpr[RCX] + kCount, 4},
            {s.gpr[RCX] + kLast, 8})
