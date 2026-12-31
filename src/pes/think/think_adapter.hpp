// Between PES's match and think.hpp: the top of a man's think (0x140929A00).
#pragma once
#include <cmath>
#include <cstdint>

#include "../defence_match.hpp"
#include "../play_log.hpp"
#include "../think_memory.hpp"
#include "think.hpp"

#define PES_FUNCTIONS(X) \
  X(140928710) X(14092A340) X(14092A010) X(14044E0D0) X(140A489D0) X(140A62E40) X(140A92D40) X(140481B00) X(140A6E6B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::think {

using pes::CallFromPesFrame;

inline constexpr uint64_t kMatchCounter = 0x11B0;
inline constexpr uint64_t kManState = 0xC718, kManStateTicks = 0xC724, kBodyUnknown2459 = 0x2459;
inline constexpr uint64_t kAnalysisNamedSide = 0x24F40, kToldMovement = 0x8D4, kEventUnknown20 = 0x20;
inline constexpr int kState7 = 7, kUnknownClip = 1350, kUnknown72 = 0x48;
inline constexpr int kDiveButton = 0x6A;  // INF: the button code with which a human picks his keeper's side against a penalty

class Thinker : public Match {
 public:
  Thinker(PesState& s, uint64_t self, uint64_t turn_at, uint64_t told, uint64_t record)
      : Match(s, At<Turn>(turn_at).teams, SideOf(At<Turn>(turn_at).player)), self_(self), turn_at_(turn_at), told_(told), record_(record), turn_(At<Turn>(turn_at)) {}

  bool HasTeams() const { return teams_ != 0; }
  int MatchCounter() const { return At<uint8_t>(match_ + kMatchCounter); }
  bool ThinksNow() {
    const uint32_t n = turn_.player;
    const Controller* pad = n < kPlayers ? PadOf(n) : nullptr;
    const bool human = pad && !pad->is_computer;
    return CallFromPesFrame<bool>(s_, pes_fn_140928710, self_, turn_at_, int(human));
  }
  void Act() { CallFromPesFrame(s_, pes_fn_14092A340, self_, turn_at_, told_, record_); }
  void GoOn() { CallFromPesFrame(s_, pes_fn_14092A010, self_, turn_at_, told_); }

  bool HesitatesLongerThan(double seconds) {
    return At<uint8_t>(self_ + kManState) == kState7 && double(At<uint32_t>(self_ + kManStateTicks)) > double(uint32_t(Fps())) * seconds;
  }
  bool BallIsInTheOtherHalf() { return float(At<int8_t>(TeamOf(side_) + kTeamForward)) * BallNow().x > 0; }
  void Mark(int movement) { At<int32_t>(told_ + kToldMovement) = movement; }
  bool IsKeeperOnGuard() {
    anim_ = AddressOf(MotionOf(At<uint32_t>(self_ + kManPlayer)));
    return turn_.keeper_on_guard != 0 && Look();
  }

  bool AnalysisNamesHisSide() const { return At<int32_t>(analysis_ + kAnalysisNamedSide) == side_; }

  void MarkAfterHisTouch(const ThinkNumbers& n) {
    const Running& motion = At<Running>(anim_);
    const uint16_t contact = motion.contact_frame;
    const bool deflects = contact != 0 && int8_t(motion.motion) == kKeeperDeflect && At<uint16_t>(anim_ + kMotionClip) != kUnknownClip &&
                          At<uint8_t>(At<uint64_t>(self_ + kManBody) + kBodyUnknown2459) == kUnknown72;
    if (!deflects && !(contact != 0 && int8_t(motion.motion) == kKeeperSnapUnderMotion)) return;
    if (motion.frame <= contact) return;
    constexpr float kRound = 0.5f;
    if (motion.frame >= contact + uint32_t(int64_t(FpsAsFloat() * n.after_the_touch_s + kRound))) return;

    const Vec3 next = BallIn(1);
    const Vec3& him = PositionOf(body_);
    float bearing_deg = 0;
    if (next.z != him.z || next.x != him.x) {
      constexpr float kTurn = 6.28318548f, kDegrees = 57.2957764f;
      float radians = CallFromPesFrame<float>(s_, pes_fn_140A92D40, next.x - him.x, next.z - him.z);
      if (radians < 0) radians += kTurn;
      bearing_deg = radians * kDegrees;
    }
    const bool snaps = int8_t(motion.motion) == kKeeperSnapUnderMotion;
    if (CallFromPesFrame<float>(s_, pes_fn_140481B00, body_ + kMotionFacing, bearing_deg) > n.turned_away_deg || snaps) {
      constexpr uint32_t kJustNow = 2, kNoSide = 2;
      if (uint32_t(now_ - At<int32_t>(event_ + kEventFrame)) < kJustNow && At<uint32_t>(event_ + kEventBy) != kNoSide &&
          At<uint32_t>(turn_at_ + offsetof(Turn, player)) ==
              CallFromPesFrame<uint32_t>(s_, pes_fn_140A62E40, CallFromPesFrame<uint64_t>(s_, pes_fn_140A489D0, Main(), At<uint32_t>(event_ + kEventBy)), At<uint64_t>(event_ + kEventBy)))
        Mark(kMovement27);
    }
    if (At<uint8_t>(At<uint64_t>(self_ + kManBody) + kBodyUnknown2459) != kUnknown72) return;
    const uint32_t kind = At<uint32_t>(event_ + kEventUnknown20);
    if (kind - 7 <= 4 || kind == 15) Mark(kMovement27);
    if (CallFromPesFrame<float>(s_, pes_fn_14044E0D0, analysis_, At<uint32_t>(self_ + kManPlayer)) > n.far_from_him) Mark(kMovement27);
  }

  void MarkAsTheBallLeaves(const ThinkNumbers& n) {
    constexpr uint32_t kNoSide = 2;
    const uint32_t by = At<uint32_t>(event_ + kEventBy);
    if (by == kNoSide || by == uint32_t(side_)) return;
    if (action_ != kKeeperSavingMove && action_ != kKeeperBasePosition) return;
    constexpr int8_t kMove = 2;
    if (const int8_t motion = int8_t(At<Running>(anim_).motion); motion != kMove && motion != kStepMove) return;
    const uint64_t field = At<uint64_t>(Main() + kMainField);
    if (!(double(std::abs(At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6CF70, ball_, 0) + 8))) >
          double(At<float>(field + kFieldGoalHalfWidth)) + double(n.out_wide_of_the_goal_m)))
      return;
    const float line = At<float>(field + kFieldHalfLength) + n.at_the_goal_line_m;
    if (!(std::abs(BallIn(1).x) > line)) return;
    if (line > std::abs(BallIn(0).x)) Mark(kMovement25);
  }

  void MarkByButton() {
    int way = -1;
    if (const uint64_t button = turn_.order; button && At<uint8_t>(button) < kNoButtonFrom && (At<uint8_t>(button) & kButtonCodeBits) == kDiveButton) {
      const int which = CallFromPesFrame<uint8_t>(s_, pes_fn_140A6E6B0, button);
      if (which >= 1 && which <= 4) way = which - 1;
    }
    if (turn_.shootout_waits != 0) way = -1;
    if (At<int32_t>(match_ + kMatchRestart) == kPenaltyRestart) {
      if (SideOf(At<uint32_t>(match_ + kMatchTaker)) == SideOf(turn_.player)) way = -1;
    } else if (At<int32_t>(match_ + kMatchPeriod) != kShootOutPeriod) {
      return;
    }
    constexpr int kByWay[] = {kMovement28, kMovement29, kMovement20, kMovement19};
    if (way >= 0) Mark(kByWay[way]);
  }

 private:
  // What the goalkeeper's marks read, in PES's order. Always true: it stands in a condition.
  bool Look() {
    event_ = Event(0);
    body_ = Body(turn_.player);
    now_ = Now();
    action_ = At<int32_t>(body_ + kMotionAction);
    return true;
  }

  static constexpr uint64_t kFieldGoalHalfWidth = 0x08;
  const uint64_t self_, turn_at_, told_, record_;
  const Turn& turn_;
  uint64_t anim_ = 0, event_ = 0, body_ = 0;
  int32_t now_ = 0, action_ = 0;
};

// (the man, his turn, what he is told, his record)
inline void Ponder(PesState& s) {
  constexpr int RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9;
  constexpr uint64_t kFrame = 0x128;
  const uint64_t entry = s.gpr[RSP];
  Thinker he(s, s.gpr[RCX], s.gpr[RDX], s.gpr[R8], s.gpr[R9]);
  if (pes::play_log::IsOn()) pes::play_log::Tick(At<Turn>(s.gpr[RDX]).teams);
  s.gpr[RSP] = entry - kFrame;
  Think(he);
  s.gpr[RSP] = entry;
}

}  // namespace pes::think
