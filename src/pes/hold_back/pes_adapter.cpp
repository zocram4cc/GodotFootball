// Between PES's match and hold.hpp (0x14062AF10).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "hold.hpp"

#define PES_FUNCTIONS(X)                                                                                                                     \
  X(140A48A30) X(140A41190) X(140A71540) X(140A71240) X(140A48A10) X(140A489F0) X(140A627E0) X(140A48910) X(140A6E5E0) X(140A6E3F0)          \
  X(140A6E150) X(1404583B0) X(140439FE0) X(140481B00) X(140439E50) X(140587E20) X(14043A0A0) X(140A62960) X(141E532D0) X(140A57800)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x108;  // PES's stack below its caller's
// What PES lends its callees lies on its stack; two of the places held something else before.
constexpr uint64_t kOfMate = 0x110, kOfAim = 0x118, kOfBall = 0x120;
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersBall = 0x40, kPlayersField = 0x2AA8;
constexpr uint64_t kMatchAnalysis = 0x18, kAnalysisHolder = 0x24838, kAnalysisAim = 0x2482C, kAnalysisLists = 0x2470C;
constexpr uint64_t kTeamDirection = 0x254, kTeamManOfNote = 0x78, kFieldBoxLine = 0x18;
constexpr uint64_t kMotionFacing = 0x554, kMotionPosition = 0x55C, kMotionAction = 0x5D0, kBodyPoint = 0x1414, kBodyTicks = 0x1438;
constexpr uint64_t kClipMotion = 0x01, kClipPhase = 0x40;

struct Vec {
  float x, y, z;
};

class Man {
 public:
  Man(PesState& s, uint64_t match, uint64_t who, uint64_t stack) : s_(s), match_(match), who_(who), stack_(stack) {}

  void LooksUp() {
    const int me = Me();
    side_ = me >= 11 && me < 22 ? 1 : 0;
    analysis_ = At<uint64_t>(match_ + kMatchAnalysis);
    field_ = At<uint64_t>(Players() + kPlayersField);
    team_ = Ask<uint64_t>(pes_fn_140A48A30, Players(), uint32_t(side_));
    ball_ = At<uint64_t>(Players() + kPlayersBall);
  }
  int Me() const { return At<int32_t>(who_); }
  bool HeIsListed() { return Ask<int32_t>(pes_fn_140A41190, team_, who_) >= 0; }
  void LooksUpHimself() {
    direction_ = At<uint8_t>(team_ + kTeamDirection);
    // PES asks these three and reads none of the answers.
    Ask<void>(pes_fn_140A71540, analysis_, direction_);
    Ask<void>(pes_fn_140A71240, analysis_, direction_);
    Ask<void>(pes_fn_140A71540, analysis_, direction_);
    mine_ = Ask<uint64_t>(pes_fn_140A48A10, Players(), uint32_t(Me()));
    body_ = Ask<uint64_t>(pes_fn_140A489F0, Players(), uint32_t(Me()));
  }
  int Holder() {
    const uint32_t holder = Ask<uint32_t>(pes_fn_140A627E0, match_, 0u);
    return holder <= 21 ? int(holder) : At<int32_t>(analysis_ + kAnalysisHolder);
  }
  bool IsOfTheOtherSide(int holder) const { return (holder >= 11 ? 1 : 0) != side_; }

  void LooksAtHolder(int holder) {
    holder_ = Motion(holder);
    clip_ = Ask<uint64_t>(pes_fn_140A48910, Players(), uint32_t(holder));
  }
  bool HolderTouchMotion() {
    return Ask<bool>(pes_fn_140A6E5E0, Kind()) || Ask<bool>(pes_fn_140A6E3F0, Kind()) || Ask<bool>(pes_fn_140A6E150, Kind());
  }
  bool HolderClipAllows() const {
    const int8_t phase = At<int8_t>(clip_ + kClipPhase);
    return phase == 1 || phase == 5;  // OPEN
  }
  float FacingsApart() { return Ask<float>(pes_fn_1404583B0, holder_ + kMotionFacing, mine_ + kMotionFacing); }
  float HolderTurnedFromMe(int holder) {
    const float to_me = Ask<float>(pes_fn_140439FE0, analysis_, uint32_t(holder), At<uint32_t>(who_));
    return Ask<float>(pes_fn_140481B00, holder_ + kMotionFacing, to_me);
  }
  float HolderForward() { return Ask<float>(pes_fn_140A71540, analysis_, direction_); }
  float WayToHisGoalPoint() {
    return Angle(Ask<uint64_t>(pes_fn_140439E50, stack_ + kOfMate, mine_ + kMotionPosition, body_ + kBodyPoint));
  }
  bool HolderIsDeep() const {
    return !(-At<float>(field_ + kFieldBoxLine) <= float(At<int8_t>(team_ + kTeamDirection)) * At<float>(holder_ + kMotionPosition));
  }
  float DeepWay(int holder) {
    return Ask<float>(pes_fn_140587E20, analysis_, uint64_t(int64_t(At<int8_t>(team_ + kTeamDirection))), uint32_t(holder));
  }
  float Difference(float from, float to) { return Ask<float>(pes_fn_14043A0A0, from, to); }

  void LooksAtTheList() { Ask<void>(pes_fn_140A62960, match_, uint32_t(side_)); }
  int ManAt(int place) const { return At<int32_t>(Entry(place)); }
  void LooksAtMate(int man) {
    mate_ = Motion(man);
    mate_body_ = Ask<uint64_t>(pes_fn_140A489F0, Players(), uint32_t(man));
  }
  int MateAction() const { return At<int32_t>(mate_ + kMotionAction); }
  int TheirManOfNote() {
    const uint64_t theirs = Ask<uint64_t>(pes_fn_140A48A30, Players(), uint32_t(side_ ^ 1));
    return At<int32_t>(theirs + kTeamManOfNote);
  }
  // How many ticks the mate's body clock is ahead of their man's is asked of the share of a second given. OPEN: what +0x1438 counts.
  bool MateIsNotAheadBy(int other, float share) {
    const uint64_t his = Ask<uint64_t>(pes_fn_140A489F0, Players(), uint32_t(other));
    const float second = Ask<float>(pes_fn_141E532D0);
    return At<int32_t>(mate_body_ + kBodyTicks) - At<int32_t>(his + kBodyTicks) <= int32_t(int64_t(second * share));
  }

  float FromAimToMate() { return FromAimTo(kOfAim, mate_ + kMotionPosition); }
  float FromAimToMe() { return FromAimTo(kOfMate, mine_ + kMotionPosition); }
  float FromAimToBall() { return FromAimTo(kOfBall, Ask<uint64_t>(pes_fn_140A57800, ball_)); }
  float MyDistanceToAimSquared() const { return Squared(mine_ + kMotionPosition); }
  float MateDistanceToAimSquared() const { return Squared(mate_ + kMotionPosition); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Players() { return At<uint64_t>(kPlayers); }
  uint64_t Motion(int man) { return Ask<uint64_t>(pes_fn_140A48A10, Players(), uint32_t(man)); }
  int Kind() const { return At<int8_t>(clip_ + kClipMotion); }
  static float Angle(uint64_t at) { return At<float>(at); }
  float FromAimTo(uint64_t slot, uint64_t to) {
    return Angle(Ask<uint64_t>(pes_fn_140439E50, stack_ + slot, analysis_ + kAnalysisAim, to));
  }
  float Squared(uint64_t position) const {
    const Vec& aim = At<Vec>(analysis_ + kAnalysisAim);
    const Vec& at = At<Vec>(position);
    const float x = aim.x - at.x, z = aim.z - at.z;
    return z * z + x * x;
  }
  uint64_t Entry(int place) const { return analysis_ + kAnalysisLists + uint64_t(side_ * 11 + place) * 8; }

  PesState& s_;
  const uint64_t match_, who_, stack_;
  int side_ = 0;
  uint32_t direction_ = 0;
  uint64_t analysis_ = 0, field_ = 0, team_ = 0, ball_ = 0, mine_ = 0, body_ = 0, holder_ = 0, clip_ = 0, mate_ = 0, mate_body_ = 0;
};

// (the match's teams, where his number stands) -> whether he holds back
void ShouldHoldBack(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, s.gpr[RCX], s.gpr[RDX], entry - kFrame);
  s.gpr[RSP] = entry - kFrame;
  const bool holds = pes::hold_back::HoldsBack(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = holds;
}

}  // namespace

PES_REPLACE_ANSWERS(14062AF10, ShouldHoldBack, 1)
