// Between PES's match and choose.hpp: which action a man takes (0x14092C9F0).
#pragma once
#include <cstdint>

#include "../defence_match.hpp"
#include "../think_memory.hpp"
#include "choose.hpp"

#define PES_FUNCTIONS(X)                                                                                                                         \
  X(142104C90) X(140509D30) X(142101910) X(140A65C80) X(14043B870) X(1421019D0) X(142101930) X(140A6E5E0) X(141F9C3B0) X(140A59AF0) X(140A3C8F0) \
  X(140A6E340) X(140A6D420) X(140A6E320) X(140509E50) X(140A6E220) X(140A64680) X(140A6E1E0) X(1406EBF80) X(1406B0ED0) X(1406B0250) X(1406B03D0) \
  X(1409F5360) X(1409F5260) X(140A6E470)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::think {

using pes::CallFromPesFrame;

inline constexpr uint64_t kMainDrillOfTheThrow = 0x400, kMatchKindAt = 0x1775;
inline constexpr uint64_t kTeamUnknownF2 = 0xF2, kTeamUnknown6E7 = 0x6E7, kAnalysisKeeperHolds = 0x251F8, kAnalysisAfterTheKick = 0x2600C;
inline constexpr uint64_t kBallState = 0x2920, kKeeperBrain = 0x968, kKeeperBrainAction = 0x970, kManUnknownC6BC = 0xC6BC;
inline constexpr uint64_t kBrainAnswered = 0x4BDA, kTurnUnknown14 = 0x14, kEventUnknown2D = 0x2D, kInfoUnknown4 = 0x04;
inline constexpr uint64_t kMotionNextByte = 0x03, kPadUnknown06 = 0x06, kPadCount = 0x68;
inline constexpr int kPadCountNotHis = 2;  // from this count on a pad counts only for its own man
inline constexpr int kBallHeld = 4;         // INF: PES's state of a ball a goalkeeper holds
inline constexpr uint8_t kNoButtonFrom = 0xF8, kButtonCodeBits = 0x7F;  // a button's byte: codes from the first on are none; the top bit is no part of one
inline constexpr uint64_t kAssertKeeperMotion = 0x142632B78;  // PES's text for its log

// The man in one think, as choose.hpp asks about him.
class Chooser : public Match {
 public:
  Chooser(PesState& s, uint64_t self, uint64_t why, uint64_t turn_at, uint64_t told, uint64_t button, uint64_t record)
      : Match(s, At<Turn>(turn_at).teams, SideOf(At<uint32_t>(self + kManPlayer))),
        self_(self), why_(why), turn_at_(turn_at), told_(told), button_(button), record_(record), turn_(At<Turn>(turn_at)),
        n_(At<uint32_t>(self + kManPlayer)), team_(TeamOf(side_)), motion_(AddressOf(MotionOf(n_))), body_(Body(n_)),
        keeper_(At<uint8_t>(team_ + kTeamPositions + 4 * NumberOf(n_)) == 0) {}

  void Note(int why) { At<int32_t>(why_) = why; }

  // The goalkeeper's brain.
  bool IsKeeperOnGuard() const { return turn_.keeper_on_guard != 0; }
  int AskTheKeepersBrain() {
    CallFromPesFrame(s_, pes_fn_142104C90, self_ + kKeeperBrain, turn_at_, told_, record_);
    return At<int32_t>(self_ + kKeeperBrainAction);
  }
  int ReactionDelay() const { return At<int32_t>(team_ + kTeamReactionDelay + 4 * NumberOf(n_)); }
  bool ActsDespiteTheDelay(int& action) { return CallFromPesFrame<bool>(s_, pes_fn_140509D30, turn_at_, AddressOf(action)); }
  bool SideUnknownF2() const { return At<uint8_t>(team_ + kTeamUnknownF2) != 0; }
  bool HumanGivesTheOrder() const { return PadOf(turn_.player) && turn_.order != 0; }
  bool NextMotionIsAPreJump() const { return At<uint8_t>(motion_ + kMotionNextByte) == kKeeperPreJump; }
  bool KeeperDecidesAlone() const { return At<uint8_t>(team_ + kTeamUnknown6E7) != 0; }

  // A human's button. The caller hands it twice, as his turn's order and as an argument of its own; PES reads each where it does here.
  bool HasAButton() const { return button_ != 0; }
  void DropTheBrainForTheBall() { CallFromPesFrame(s_, pes_fn_142101910, self_ + kManBallBrain); }
  bool ButtonIsPressed() const { return turn_.order != 0 && Code(turn_.order) != 0; }
  int ActionOfTheButton() { return CallFromPesFrame<int>(s_, pes_fn_140A65C80, Code(button_)); }
  bool HasCaughtTheBall() const {
    return At<uint8_t>(analysis_ + kAnalysisKeeperHolds + side_) != 0 && At<int32_t>(ball_ + kBallState) == kBallHeld;
  }
  bool HasAPad() const { return n_ < kPlayers && PadOf(n_); }
  void NoteThePad() { Note(CallFromPesFrame<int>(s_, pes_fn_14043B870, Pads(), n_)); }

  // A dead ball he takes for a human.
  bool IsAHumanTakingADeadBall() {
    const bool takes = At<uint8_t>(turn_at_ + kTurnUnknown14) == 0 && Play() == kSetPiece && At<uint32_t>(match_ + kMatchTaker) == turn_.player && HasAPadThatMayTake();
    const Controller* own = PadOf(turn_.player);
    const bool alone = !MateStands();
    const uint64_t drill = At<uint64_t>(Main() + kMainDrillOfTheThrow);
    if (drill && CallFromPesFrame<bool>(s_, pes_fn_141F9C3B0, drill) && !CallFromPesFrame<bool>(s_, pes_fn_140A59AF0, drill, turn_.player)) return false;
    return takes && !(own && own->is_computer) && alone;
  }
  bool IsAThrowInHeTakes() {
    return At<int32_t>(match_ + kMatchRestart) == kThrowInRestart && CallFromPesFrame<bool>(s_, pes_fn_140A3C8F0, match_, turn_.player);
  }

  // His brain.
  int AskHisBrain() {
    CallFromPesFrame(s_, pes_fn_1421019D0, self_ + kManBallBrain, turn_at_, At<uint8_t>(team_ + kTeamHasTheBall) != 0, record_);
    return CallFromPesFrame<int>(s_, pes_fn_142101930, self_ + kManBallBrain);
  }
  bool TheBrainForTheBallAnswered() const { return At<uint8_t>(self_ + kBrainAnswered) != 0; }

  int KindOfMatch() const { return At<uint8_t>(match_ + kMatchKindAt); }
  bool SideHasTheBall() const { return At<uint8_t>(team_ + kTeamHasTheBall) != 0; }

  // What may overrule.
  bool HasAHumansPad() const {
    const Controller* pad = PadOf(turn_.player);
    return pad && !pad->is_computer;
  }
  int Order() const { return NumberOf(turn_.player) < kTeamSize ? At<int32_t>(team_ + kTeamOrders + 4 * NumberOf(turn_.player)) : int(kNothing); }
  bool IsKicking() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E340, int(Motion())); }
  int Frame() const { return Running_().frame; }
  int ContactFrame() const { return Running_().contact_frame; }
  bool WouldKick(int action) { return CallFromPesFrame<bool>(s_, pes_fn_140A6E320, CallFromPesFrame<int>(s_, pes_fn_140A6D420, teams_, turn_.player, action)); }

  // His motion.
  int8_t Motion() const { return int8_t(Running_().motion); }
  int Action() const { return At<int32_t>(body_ + kMotionAction); }
  bool MotionFlag() const { return At<uint8_t>(motion_ + kMotionUnknown145) != 0; }
  bool MayStillChange() {
    const int doing = Action(), motion = Motion();
    return CallFromPesFrame<bool>(s_, pes_fn_140509E50, AddressOf(doing), AddressOf(motion), 1);
  }
  bool MotionUnknownTest() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E220, motion_); }
  bool MotionUnknownTest2() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E1E0, int(Motion())); }
  void Complain() { CallFromPesFrame(s_, pes_fn_140A64680, kAssertKeeperMotion); }
  bool PreSaveMayEnd() { return CallFromPesFrame<bool>(s_, pes_fn_1406EBF80, At<uint64_t>(self_ + kManBody)); }
  int LastTouchFrame() {
    const uint32_t clip = At<uint16_t>(motion_ + kMotionClip);
    const uint32_t touches = CallFromPesFrame<uint32_t>(s_, pes_fn_1406B0250, CallFromPesFrame<uint64_t>(s_, pes_fn_1406B0ED0), clip, 0);
    constexpr float kRate = 1;
    return CallFromPesFrame<int>(s_, pes_fn_1406B03D0, CallFromPesFrame<uint64_t>(s_, pes_fn_1406B0ED0), uint32_t(At<uint16_t>(motion_ + kMotionClip)), kRate, touches - 1, uint8_t{0});
  }
  void NoteTheChange() { At<int32_t>(self_ + kManUnknownC6BC) = Now(); }
  bool IsAPenaltyBeingTaken() const { return Play() == kSetPiece && At<int32_t>(match_ + kMatchRestart) == kPenaltyRestart; }
  bool LastBallEventIsOfAPenalty() { return At<int32_t>(Event(0) + kEventRestart) == kPenaltyRestart; }

  // The last corrections.
  int AdjustForTheRestart(int action) { return CallFromPesFrame<int>(s_, pes_fn_1409F5360, action, turn_at_); }
  bool IsKeeper() const { return keeper_; }  // as his side had him when the think began
  int AdjustForTheKeeper(int action) { return CallFromPesFrame<int>(s_, pes_fn_1409F5260, action, turn_at_, button_); }
  bool WaitsInALoop() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E470, int(Motion())); }
  bool LastBallEventFlag2D() { return At<uint8_t>(Event(0) + kEventUnknown2D) != 0; }
  bool IsInPlay() const { return Play() == kInPlay; }
  bool IsTheManAfterTheKick() const { return At<uint32_t>(analysis_ + kAnalysisAfterTheKick) == turn_.player; }
  bool BallIsStopped() const { return Play() == kStopped; }
  bool StoppedForTheFirstReason() const { return At<int32_t>(match_ + kMatchStopReason) == 1; }
  bool SomeoneElseHoldsTheBall() { return LastTouch() != 0; }  // PES asks whether the holder is not man 0; surely meant "anybody"

 private:
  const Running& Running_() const { return At<Running>(motion_); }
  static uint8_t Code(uint64_t button) {  // of a button PES's controls report
    const uint8_t code = At<uint8_t>(button);
    return code < kNoButtonFrom ? code & kButtonCodeBits : 0;
  }
  // A pad of his side that may take it: the first one that is either his, or whose count at +0x68 is below 2 (OPEN: what it counts).
  bool HasAPadThatMayTake() {
    const uint64_t pads = At<uint64_t>(Main() + kMainPads);
    for (int i = 0; i < kControllers; ++i) {
      const auto& pad = At<Controller>(pads + i * sizeof(Controller));
      if (At<uint8_t>(AddressOf(pad) + kPadUnknown06) != 0 || pad.player >= kPlayers || SideOf(pad.player) != SideOf(turn_.player)) continue;
      if (CallFromPesFrame<int>(s_, pes_fn_141F9C3B0, AddressOf(pad) + kPadCount) < kPadCountNotHis || pad.player == turn_.player) return true;
    }
    return false;
  }
  bool MateStands() {
    bool any = false;
    const int first = SideOf(n_) * kTeamSize;
    for (int m = first; m < first + kTeamSize && m < kPlayers; ++m) any |= At<uint8_t>(Think(m) + kInfoUnknown4) != 0;
    return any;
  }

  const uint64_t self_, why_, turn_at_, told_, button_, record_;
  const Turn& turn_;
  const uint32_t n_;
  const uint64_t team_, motion_, body_;
  const bool keeper_;
};

// PES's frame: what it pushes and its locals, under the return address. The rules keep two numbers there that PES's functions are handed by address.
inline constexpr uint64_t kChooseFrame = 0x98;

// (the man, where why goes, his turn, what he is told, and on the stack: his button, his record)
inline void Choose(PesState& s) {
  constexpr int RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9;
  constexpr uint64_t kFifthArgument = 0x28, kSixthArgument = 0x30;
  const uint64_t entry = s.gpr[RSP];
  Chooser he(s, s.gpr[RCX], s.gpr[RDX], s.gpr[R8], s.gpr[R9], At<uint64_t>(entry + kFifthArgument), At<uint64_t>(entry + kSixthArgument));
  s.gpr[RSP] = entry - kChooseFrame;
  const int action = ChooseAction(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = uint32_t(action);
}

}  // namespace pes::think
