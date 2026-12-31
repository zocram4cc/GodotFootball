// Between PES's match and act.hpp: a think's action and its command (0x14092A340).
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../defence_match.hpp"
#include "../think_memory.hpp"
#include "act.hpp"

#define PES_FUNCTIONS(X)                                                                                                                         \
  X(1423E7FD0) X(140A43710) X(140A43120) X(1409F5240) X(1409246A0) X(1409243F0) X(140A73E20) X(140A606E0) X(14043B870) X(1414DAB90) X(14092C9F0) \
  X(140A6CE10) X(140A6E340) X(140A60530) X(140A62EE0) X(140509D30) X(141794410) X(140A6C6D0) X(14042D470) X(1409F2820) X(14043A020)            \
  X(140A6E300) X(14096F9A0) X(1406295A0) X(141E5D4C0) X(14062AF10) X(14062AEC0) X(140A55D40) X(140A85A70) X(140A6CA40) X(140A6CA50)            \
  X(140A489A0) X(140A73E30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::think {

using pes::CallFromPesFrame;

inline constexpr uint64_t kMainScene = 0x1A8, kMainDrill = 0x3B0;
inline constexpr uint64_t kMatchSubStop = 0x11D4, kMatchRunsByPad = 0x1329, kMatchRestartKind134C = 0x134C;
inline constexpr uint64_t kManWhy = 0xB5B4, kManWhyFrame = 0xB5BC, kManEvents = 0xC8, kManToldPace = 0xB5FC, kManAngle = 0x61C, kManAngleKept = 0xBB80,
                          kManRegistryAt = 0x4BD8;
inline constexpr uint64_t kToldMotion = 0x878, kToldRefusedTackle = 0x197C, kToldEventA = 0x19C8, kToldEventB = 0x19D0, kEventNumber = 0x08;
inline constexpr uint64_t kInfoMadeToTackle = 0x56, kMotionUnknown40 = 0x40, kEventName38 = 0x38, kPadUnknown38At = 0x38;
inline constexpr uint64_t kBodyRegistryForbids = 0x38;

class Actor : public Match {
 public:
  Actor(PesState& s, uint64_t self, uint64_t turn_at, uint64_t told, uint64_t record)
      : Match(s, At<Turn>(turn_at).teams, SideOf(At<Turn>(turn_at).player)),
        self_(self), turn_at_(turn_at), told_(told), record_(record), turn_(At<Turn>(turn_at)), n_(turn_.player), team_(TeamOf(side_)),
        motion_(AddressOf(MotionOf(n_))) {}

  void DoScripted(int action) {
    MakeTheCommand(action);
    Record(kNoNote);
  }
  void MakeTheCommand(int action) { CallFromPesFrame(s_, pes_fn_1409F5240, self_, turn_at_, told_, action); }
  void Record(int why) {
    At<int32_t>(self_ + kManWhy) = why;
    At<int32_t>(self_ + kManWhyFrame) = Now();
    if (const uint64_t event = At<uint64_t>(told_ + kToldEventA)) CallFromPesFrame(s_, pes_fn_140A6CA40, self_ + kManEvents, At<uint32_t>(event + kEventNumber));
    if (const uint64_t event = At<uint64_t>(told_ + kToldEventB)) CallFromPesFrame(s_, pes_fn_140A6CA50, self_ + kManEvents, At<uint32_t>(event + kEventNumber));
    std::memcpy(reinterpret_cast<void*>(self_ + kManLastOrder), reinterpret_cast<const void*>(told_ + kToldOrder), kOrderBytesKept);
    At<int32_t>(self_ + kManLastOrderFrame) = Now();
  }

  // The scripted cases.
  bool ATrainingDrillHoldsHim() {
    const uint64_t drill = Drill();
    return drill && CallFromPesFrame<uint8_t>(s_, pes_fn_1423E7FD0, drill) == 1 && CallFromPesFrame<bool>(s_, pes_fn_140A43710, drill, n_);
  }
  bool TakesPart() const { return turn_.takes_part != 0; }
  bool IsKeeper() const { return At<int32_t>(team_ + kTeamPositions + 4 * NumberOf(n_)) == 0; }
  bool KeeperMayThrow() { return CallFromPesFrame<bool>(s_, pes_fn_140A53F90, teams_, turn_at_ + offsetof(Turn, player)); }
  bool ADrillDecides() const { return turn_.drill_decides == 1; }
  int TheDrillsAction() {
    constexpr int kNone = 126;
    const uint64_t drill = Drill();
    if (!drill || CallFromPesFrame<uint8_t>(s_, pes_fn_1423E7FD0, drill) != 1 || CallFromPesFrame<int>(s_, pes_fn_140A43120, drill, n_) == kNone) return kNothing;
    return CallFromPesFrame<int>(s_, pes_fn_140A43120, drill, n_);
  }
  bool WaitsOutAShootOut() const { return turn_.shootout_waits != 0; }
  bool IsAtADeadBall() {
    if (turn_.ball_in_play == 0 && Play() == kStopped && At<int32_t>(match_ + kMatchSubStop) == 0 && At<int32_t>(match_ + kMatchStopReason) != 6 &&
        CallFromPesFrame<bool>(s_, pes_fn_1409246A0, self_))
      return true;
    return turn_.ball_in_play != 0 && CallFromPesFrame<bool>(s_, pes_fn_1409246A0, self_) && CallFromPesFrame<bool>(s_, pes_fn_1409243F0, self_);
  }
  bool MayRunFreeByHisPad() {
    const uint64_t scene = At<uint64_t>(Main() + kMainScene);
    const uint32_t holder = At<uint32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A73E20, scene));
    const uint64_t pads = Pads();
    if (!CallFromPesFrame<bool>(s_, pes_fn_140A606E0, scene) || SideOf(holder) != side_) return false;
    if (At<uint8_t>(match_ + kMatchRunsByPad + n_) == 0 || At<int32_t>(match_ + kMatchRestartKind134C) != 8) return false;
    if (CallFromPesFrame<uint32_t>(s_, pes_fn_14043B870, pads, n_) >= kControllers) return false;
    return (At<uint8_t>(PadAt(pads)) & 0xFD) == 0;
  }
  int ScriptedOrder() { return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_1414DAB90, CallFromPesFrame<uint64_t>(s_, pes_fn_140A489A0, Main(), n_))); }
  bool BallIsStopped() const { return Play() == kStopped; }
  bool IsBallInPlayForHim() const { return turn_.ball_in_play != 0; }
  bool BodyFlag() { return CallFromPesFrame<bool>(s_, pes_fn_140A73E30, CallFromPesFrame<uint64_t>(s_, pes_fn_140A489A0, Main(), n_)); }

  // The think.
  bool IsAlreadyTold() const { return At<int32_t>(told_ + kToldMotion) != 0; }
  void Reserve(int* why, int* chosen) { why_ = why, chosen_ = chosen; }
  int Choose() {
    *why_ = kNoNote;
    *chosen_ = CallFromPesFrame<int>(s_, pes_fn_14092C9F0, self_, AddressOf(*why_), turn_at_, told_, turn_.order, record_);
    return *chosen_;
  }
  int ChosenWhy() const { return *why_; }
  int ReactionDelay() const { return At<int32_t>(team_ + kTeamReactionDelay + 4 * NumberOf(n_)); }
  bool LastBallEventCounts() { return CallFromPesFrame<bool>(s_, pes_fn_140A6CE10, Event(0), 1, 0); }
  bool AnOpponentPlayedTheBallLast() { return SideOf(EventBy(Event(0))) != side_; }
  int FirstBallEventThatDoesNotCount() {
    constexpr int kLookedBack = 10;
    int k = 1;
    while (k < kLookedBack && CallFromPesFrame<bool>(s_, pes_fn_140A6CE10, Event(k), 1, 0)) ++k;
    return k == kLookedBack ? 0 : k;
  }
  bool WasTheKeepersEventHis(int k) {
    const int kind = At<int32_t>(Event(k));
    return (kind == 6 || kind == 7) && EventBy(Event(k)) == n_;  // the goalkeeper's events
  }
  bool IsAStrikeOfHisSide(int k) { return IsStrike(At<int32_t>(Event(k))) && SideOf(EventBy(Event(k))) == side_; }
  bool IsHisSidesManForTheBall() const { return At<uint32_t>(team_ + kTeamGoesForTheBall) == n_; }
  int Action() { return At<int32_t>(Body(n_) + kMotionAction); }
  bool IsKicking() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E340, int(Motion())); }
  bool HasAPadHand() { return IsSteeredByHand(n_); }
  bool TheStrikeWasPlayedToHim() {
    uint64_t name = At<uint64_t>(Event(0) + kEventName38);
    const uint32_t to = CallFromPesFrame<bool>(s_, pes_fn_140A60530, AddressOf(name)) ? CallFromPesFrame<uint32_t>(s_, pes_fn_140A62EE0, teams_, uint32_t(name), uint32_t(name >> 32)) : kNobody;
    return IsStrike(At<int32_t>(Event(0))) && n_ == to;
  }
  bool PadUnknown38() { return At<int32_t>(PadAt(Pads()) + kPadUnknown38At) != 0; }
  bool ActsDespiteTheDelay(int& action) { return CallFromPesFrame<bool>(s_, pes_fn_140509D30, turn_at_, AddressOf(action)); }
  bool IsMadeToTackle() { return At<uint8_t>(Think(n_) + kInfoMadeToTackle) != 0; }
  void PrepareTheCommand(int& action) { CallFromPesFrame(s_, pes_fn_141794410, turn_at_, told_, AddressOf(action)); }

  // The last change.
  bool IsStandingOverTheBall() { return At<uint8_t>(motion_ + kMotionUnknown40) == 1; }
  bool HasTheBall() { return LastTouch() == n_; }
  float SpeedKmh() {
    float out[3];
    const float per_tick = 0.6944444f / FpsAsFloat();
    const float* v = reinterpret_cast<const float*>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6C6D0, self_ + kManEvents, AddressOf(out), per_tick));
    return CallFromPesFrame<float>(s_, pes_fn_14042D470, std::sqrt(v[1] * v[1] + v[0] * v[0] + v[2] * v[2]));
  }
  float TurnedToBall() {
    const float to = CallFromPesFrame<float>(s_, pes_fn_1409F2820, teams_, turn_at_ + offsetof(Turn, player));
    return CallFromPesFrame<float>(s_, pes_fn_14043A020, to, self_ + kManAngle);
  }
  bool IsJostled() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E300, int(Motion())); }
  bool MayNotTackle() { return CallFromPesFrame<bool>(s_, pes_fn_14096F9A0, teams_, n_, 1, 0); }
  void NoteTheRefusedTackle() { At<uint8_t>(told_ + kToldRefusedTackle) = 1; }
  int MatchUp() { return CallFromPesFrame<int>(s_, pes_fn_1406295A0, turn_at_, self_ + kManRegistryAt); }
  bool RegistryForbidsDelay() {
    constexpr int kEntry = 0xF;
    return At<uint8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_141E5D4C0, At<uint64_t>(turn_at_ + offsetof(Turn, tables)), kEntry) + kBodyRegistryForbids) != 0;
  }
  bool ShouldDelayInstead() { return CallFromPesFrame<bool>(s_, pes_fn_14062AF10, teams_, turn_at_ + offsetof(Turn, player)); }

  // A first touch and a pad's side.
  bool IsTrapping() const { return Motion() == kTrapMotion; }
  bool PadUnknownForHim() { return CallFromPesFrame<bool>(s_, pes_fn_14062AEC0, Pads(), n_); }
  bool HasAPadOnHisSide() { return CallFromPesFrame<bool>(s_, pes_fn_140A55D40, Pads(), side_, 1); }
  void SetTheTouchPace() {
    const int k = At<int8_t>(motion_ + kMotionUnknown40) - 1;
    CallFromPesFrame(s_, pes_fn_140A85A70, self_ + kManToldPace, k == 0 || k == 4 ? 0 : 3);
    At<uint32_t>(self_ + kManAngleKept) = At<uint32_t>(self_ + kManAngle);
  }

 private:
  uint64_t Drill() const { return At<uint64_t>(Main() + kMainDrill); }
  int8_t Motion() const { return int8_t(At<Running>(motion_).motion); }
  uint64_t PadAt(uint64_t pads) {
    uint32_t slot = CallFromPesFrame<uint32_t>(s_, pes_fn_14043B870, pads, n_);
    if (slot >= kControllers) slot = kControllers - 1;
    return pads + slot * sizeof(Controller);
  }

  const uint64_t self_, turn_at_, told_, record_;
  const Turn& turn_;
  const uint32_t n_;
  const uint64_t team_, motion_;
  int *why_ = nullptr, *chosen_ = nullptr;
};

// PES's frame and the places in it of the locals PES's functions are handed by address.
inline constexpr uint64_t kActFrame = 0xC8, kActWhy = 0x64, kActChosen = 0x58;

// (the man, his turn, what he is told, his record)
inline void Perform(PesState& s) {
  constexpr int RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9;
  const uint64_t entry = s.gpr[RSP];
  Actor he(s, s.gpr[RCX], s.gpr[RDX], s.gpr[R8], s.gpr[R9]);
  he.Reserve(&At<int>(entry - kActWhy), &At<int>(entry - kActChosen));
  s.gpr[RSP] = entry - kActFrame;
  Act(he);
  s.gpr[RSP] = entry;
}

}  // namespace pes::think
