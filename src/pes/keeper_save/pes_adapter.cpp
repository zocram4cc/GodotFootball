// Between PES's match and save.hpp: what the goalkeeper does about the ball in play (0x142112A50, with 0x142113390 while a man has the ball, 0x1421139A0
// while nobody has it and 0x140586A10 for catch, punch or push). docs/re/pes-re-goalkeeper.md 11 and 12.
#include <cmath>

#include "../angles.hpp"
#include "../defence_match.hpp"
#include "../keeper_memory.hpp"
#include "../pes_replace.hpp"
#include "save.hpp"

// PES's own answers to single questions: is there a motion with which he reaches the ball so.
#define PES_FUNCTIONS(X)                                                                                                                           \
  X(14058BCF0) X(14058E680) X(14058EB90) X(14058C870) X(14058BD90) X(1405879E0) X(140587EC0) X(140585020) X(1405863D0) X(14058F600) X(140588B60)   \
  X(140506BA0) X(14058F220) X(14058F430) X(1406B4580) X(1406B3C50) X(140581B70) X(140A6E050) X(140A6E220) X(140A6E320) X(140A76240) X(140A75BE0) X(140A6CBD0)   \
  X(140A6C6D0) X(140A6C990) X(140A57650) X(14042D470) X(141E5D4C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::keeper;
using namespace pes::keeper_save;
using pes::AngleBetween;
using pes::At;
using pes::Call;
using pes::Wrapped;

enum { RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

// What he can do (PES's names, 0x1434A4D50).
enum Save : int32_t {
  kCatches = 0x43, kPunches = 0x44, kPushesAway = 0x46, kBlocksIt = 0x47, kBlocksLate = 0x48, kTacklesIt = 0x49, kScoopsOut = 0x4A, kSnapsUnder = 0x4B, kMakeshift = 0x4C,
  kSavingMove = 0x4D, kSeesItOff = 0x50, kPicksUp = 0x57
};
constexpr uint64_t kCommandDirect = 0xFD9, kCommandIsDone = 0x197D, kCommandFrames = 0x1995, kCommandHow = 0x1996, kCommandHow2 = 0x1997, kCommandKind = 0x1998, kCommandIsLow = 0x1999, kCommandHow3 = 0x199A,
                   kCommandUnsure = 0x199B, kCommandOpponentFrames = 0x199C, kCommandPlace = 0x19A0, kCommandNoTackle = 0x19AC;  // the meaning of most INF
constexpr uint64_t kThinksMotion = 0x14, kMotionNumber = 0x18, kTeamWaits = 0x6A4, kAnalysisNext = 0x2483C, kAnalysisBallIsStill = 0x251FC;  // INF, the last three
constexpr uint64_t kGiftsHeight = 0x31, kGiftsCatching = 0x22, kEventPlace = 0x50, kMotionSpeed = 0x574;
constexpr uint64_t kSettings = 0x1437F4808, kCollapsingSeconds = 0x20;
constexpr int kGoalkeeperTable = 0x2F, kLastFrameKnown = 249, kFramesKnown = 250;
constexpr int8_t kJostles = 0x48, kKeeperMoves = 0x37, kPicksUpMotion = 0x45;

class KeepersSave : Match {
 public:
  KeepersSave(PesState& s, Answer& answer, const Thinks& he, uint64_t command, const uint8_t& may_not_clear, uint64_t memory)
      : Match(s, he.teams, SideOf(he.player)), answer_(answer), he_(he), me_(he.player), command_(command), may_not_clear_(may_not_clear), memory_(memory), body_(Body(he.player)), motion_(MotionOf(he.player)) {}

  void Decide() {
    const float half = FieldAt(kFieldHalfLength);
    LookWhereItGoes(half);
    if (At<uint8_t>(command_ + kCommandIsDone) == 1) return;
    const int32_t shown = At<int32_t>(Think(me_) + kThinksMotion);
    constexpr int16_t kMotion2013 = 0x7DD;
    if (Call<bool>(s_, pes_fn_140A6E050, shown) && At<int16_t>(AddressOf(motion_) + kMotionNumber) != kMotion2013) {
      if (shown != kLongPass) return;
      uint8_t how = 0;
      if (MayClear(how)) {
        if (!IsLyingBeforeAFastBall(half) || !BlocksLate()) Clear(how);
        return;
      }
    }
    if (!At<uint8_t>(analysis_ + kAnalysisBallInBox + side_)) return OutsideTheBox();
    if (he_.order && IsToldOtherwise()) return;
    if (Play() == 2) return CatchAtARestart();
    if (float(uint32_t(Fps())) * kPes.free.far_seconds < TimeOfMine() && IsPlayer(me_) && BallDistances().Squared(me_) > kPes.free.far_squared) {
      int frames = 0;
      if (!Blocks() && !BlocksLate(frames) && SeesItOff(false, frames)) answer_.order = kSeesItOff;
      return;
    }
    if (!IsFreeToAct()) return;
    touch_ = LastTouch();
    if (!IsPlayer(touch_)) return WhenNobodyHasIt();
    if (SideOf(touch_) != side_ || (!goes_wide_ && (over_the_line_ < Fps() || (Action() == kKeeperPress && over_the_line_ < int(FpsAsFloat() * kPes.free.goal_seconds_out))))) WhenAManHasIt();
  }

 private:
  // When the ball will be over our line or the other one, and whether beside the goal.
  void LookWhereItGoes(float half) {
    const auto& n = kPes.free;
    over_the_line_ = int(uint8_t(int8_t(int(FpsAsFloat() * n.view_seconds))));
    if (!(std::abs(BallIn(kLastFrameKnown).x) > half)) return;
    const float post = FieldAt(kFieldGoalHalfWidth);
    for (int frame = 0; frame < kFramesKnown; ++frame) {
      const Vec3 ball = BallIn(frame);
      const float at_the_post = post - std::abs(ball.z) <= n.near_the_post ? n.post_counts : 0;
      if (!(half - at_the_post < std::abs(ball.x))) continue;
      over_the_line_ = frame;
      goes_wide_ = FieldAt(kFieldBarHeight) + n.misses_by < ball.y || post + n.misses_by < std::abs(ball.z);
      return;
    }
  }

  int Action() const { return At<int32_t>(body_ + kMotionAction); }
  bool IsFreeToAct() const { return answer_.order == kNothing || answer_.order == kKeeperPress || answer_.order == kSavingMove; }
  const Distances& Times() const { return At<Distances>(analysis_ + kAnalysisBallTimes); }
  const Distances& BallDistances() const { return At<Distances>(analysis_ + kAnalysisBallDistances); }
  float TimeOfMine() const { return Times().Squared(me_); }
  const Nearest& FirstOfTheirs() const { return Times().of[Opposite(side_)][0]; }
  float KmPerHour(float per_frame) { return Call<float>(s_, pes_fn_14042D470, per_frame); }
  float BallSpeed(int frame) { return Call<float>(s_, pes_fn_140A57650, ball_, frame); }
  uint64_t Me() const { return AddressOf(he_); }

  void Put(uint64_t what, int value) { At<uint8_t>(command_ + what) = uint8_t(value); }
  void Do(Save what, int frames) {
    answer_.order = what;
    Put(kCommandFrames, frames);
  }
  void Clear(uint8_t how) {
    answer_.order = pes::defence::kClear;
    Put(kCommandHow, how);
  }
  void DoCatch(int frames, uint8_t how) {
    Do(kCatches, frames);
    Put(kCommandHow, how);
    Put(kCommandKind, At<uint8_t>(memory_ + kMemoryCatchKind));
  }
  void DoScoop(int frames, bool low) {
    Do(kScoopsOut, frames);
    Put(kCommandIsLow, low);
  }

  // ---- PES's answers

  struct Hold {
    int frames = 0, until = 0;
    uint8_t how = 0, unsure = 0;
  };
  bool Catches(Hold& hold, const int& until, const uint8_t& wide) {
    return Call<bool>(s_, pes_fn_14058BCF0, AddressOf(hold.frames), AddressOf(hold.until), memory_, AddressOf(until), AddressOf(wide), AddressOf(hold.how), AddressOf(hold.unsure), Me(), command_);
  }
  bool Punches(int& frames) { return Call<bool>(s_, pes_fn_14058E680, AddressOf(frames), memory_, AddressOf(over_the_line_), AddressOf(goes_wide_), Me(), command_); }
  bool Snaps(int& frames) { return Call<bool>(s_, pes_fn_14058EB90, AddressOf(frames), memory_, Me(), AddressOf(goes_wide_)); }
  bool PushesOrScoops(int& frames, uint8_t& scoops, uint8_t& unsure) {
    return Call<bool>(s_, pes_fn_14058C870, AddressOf(frames), AddressOf(scoops), AddressOf(unsure), memory_, AddressOf(over_the_line_), AddressOf(goes_wide_), Me(), command_);
  }
  bool Tackles(int& frames) { return Call<bool>(s_, pes_fn_140587EC0, AddressOf(frames), memory_, Me()); }
  bool MayClear(uint8_t& how) { return !may_not_clear_ && CanClear(how); }
  bool CanClear(uint8_t& how) { return Call<bool>(s_, pes_fn_140585020, Me(), memory_, AddressOf(over_the_line_), AddressOf(how)); }
  bool MakesShift() { return !may_not_clear_ && Call<bool>(s_, pes_fn_1405863D0, Me()); }
  bool SeesItOff(bool late, int frames) { return Call<bool>(s_, pes_fn_140506BA0, Me(), int(late), uint8_t(frames)); }
  bool NobodyDisturbs(int frames) { return Call<bool>(s_, pes_fn_14058F430, teams_, me_, uint8_t(frames)); }
  bool Blocks() {
    if (!Call<bool>(s_, pes_fn_14058F600, Me(), command_, memory_)) return false;
    answer_.order = kBlocksIt;
    return true;
  }
  bool BlocksLate() {
    int frames = 0;
    return BlocksLate(frames);
  }
  bool BlocksLate(int& frames, uint8_t unsure = 0) {
    Vec3 place;
    uint8_t how3 = 0, how = 0, how2 = 0;
    if (!Call<bool>(s_, pes_fn_140588B60, AddressOf(frames), memory_, Me(), AddressOf(place), AddressOf(how3), AddressOf(how), AddressOf(how2), unsure)) return false;
    Do(kBlocksLate, frames);
    Put(kCommandHow, how);
    Put(kCommandHow2, how2);
    Put(kCommandHow3, how3);
    At<Vec3>(command_ + kCommandPlace) = place;
    return true;
  }

  // ---- the simple cases

  bool IsLyingBeforeAFastBall(float half) {
    const auto& n = kPes.free;
    const Vec3 &me = PositionOf(body_), ball = BallNow();
    const float line = half - n.in_front_of_line, post = FieldAt(kFieldGoalHalfWidth);
    return line < std::abs(me.x) && std::abs(me.z) < post && line < std::abs(ball.x) && std::abs(ball.z) < post && std::sqrt(BallDistances().Squared(me_)) < n.ball_at_his_feet &&
           std::abs(me.x) < std::abs(ball.x) && KmPerHour(BallSpeed(0)) > n.ball_is_fast && answer_.order == kNothing && (Action() == kNothing || Action() == kKeeperPress);
  }

  void OutsideTheBox() {
    const uint32_t touch = LastTouch();
    uint8_t how = 0;
    if (MayClear(how)) return Clear(how);
    if (MakesShift()) {
      answer_.order = kMakeshift;
      return;
    }
    if (!Blocks() && IsPlayer(touch)) BlocksLate();
  }

  bool IsToldOtherwise() const {
    constexpr uint8_t kNone = 0xF8, kOrderBits = 0x7F, kOffsideTrap = 0x3B, kJostle = 0x0F;
    const uint8_t order = At<uint8_t>(he_.order);
    return order < kNone && ((order & kOrderBits) == kOffsideTrap || (order & kOrderBits) == kJostle);
  }

  void CatchAtARestart() {
    constexpr int kSeconds = 3;
    const int until = Fps() * kSeconds;
    Hold hold = {.until = until};
    uint8_t wide = 0;
    if (Catches(hold, until, wide)) DoCatch(hold.frames, hold.how);
  }

  // ---- a man has the ball

  void WhenAManHasIt() {
    if (HasAPad(me_)) return WhenSteeredByHand();
    Hold hold = {.until = over_the_line_};
    if (int frames = 0; Tackles(frames)) {
      Do(kTacklesIt, frames);
    } else {
      if (Catches(hold, over_the_line_, goes_wide_)) {
        DoCatch(hold.frames, hold.how);
        uint8_t scoops = 0;
        if (!NobodyDisturbs(hold.frames) && !goes_wide_ && PushesOrScoops(hold.frames, scoops, hold.unsure)) scoops ? DoScoop(hold.frames, false) : Do(kPushesAway, hold.frames);
      } else if (hold.frames < 1) {
        if (!(BallNow().y > kPes.free.low)) {
          if (Call<bool>(s_, pes_fn_1405879E0, AddressOf(hold.frames), memory_, Me())) DoScoop(hold.frames, true);
        } else if (Punches(hold.frames)) {
          Do(Save::kPunches, hold.frames);
        }
      }
      if ((answer_.order == kNothing || answer_.order == kKeeperPress) && hold.frames < 1) {
        uint8_t how = 0;
        if (MayClear(how)) Clear(how);
        else if (MakesShift()) answer_.order = kMakeshift;
      }
    }
    if (IsFreeToAct() && !Blocks()) BlocksLate();
    if (answer_.order == kNothing && KicksOrSlides() && FramesOf(motion_) >= FramesOfTheMan()) ClearAtOnce();
  }

  void WhenSteeredByHand() {
    Hold hold = {.until = over_the_line_};
    if (Catches(hold, over_the_line_, goes_wide_)) return DoCatch(hold.frames, hold.how);
    if (hold.frames > 0) return;
    if (Action() == kKeeperPress && Tackles(hold.frames)) return Do(kTacklesIt, hold.frames);
    if (hold.frames > 0) return;
    if (uint8_t how = 0; CanClear(how)) return Clear(how);
    constexpr int8_t kDribbles = 4;
    if (IsFreeToAct() && MotionOf(touch_).motion == kDribbles) Blocks();
  }

  bool KicksOrSlides() const { return motion_.motion == kLongPass || motion_.motion == kSlides; }
  static uint16_t FramesOf(const Running& his) { return his.frame < his.contact_frame ? uint16_t(his.contact_frame - his.frame) : 0; }
  // Until the man touches the ball again; he must have it at his feet.
  uint32_t FramesOfTheMan() {
    const Running& his = MotionOf(touch_);
    if (!Dribbles(his.motion) && !Traps(his.motion)) return ~0u;
    return his.contact_frame == 0 || his.contact_frame < his.frame ? uint16_t(int(FpsAsFloat() * kPes.free.kick_seconds)) : uint16_t(his.contact_frame - his.frame);
  }
  void ClearAtOnce() {
    answer_.order = pes::defence::kClear;
    Put(kCommandDirect, 1);
  }

  // ---- nobody has it: a shot, a cross, a ball that got away

  void WhenNobodyHasIt() {
    const int waits = At<int32_t>(TeamOf(side_) + kTeamWaits + 4 * NumberOf(me_));
    const int worked_out = At<int32_t>(memory_ + kMemoryCatchWorkedOut);
    const int8_t m = motion_.motion;
    if (IsBusy(m)) return InAMotion(m);
    if (PicksUpALyingBall()) {
      answer_.order = kPicksUp;
      return;
    }

    Hold hold = {.until = over_the_line_};
    const bool catches = Catches(hold, over_the_line_, goes_wide_);
    Put(kCommandUnsure, hold.unsure);
    Put(kCommandOpponentFrames, At<uint8_t>(memory_ + kMemoryOpponentFrames));
    if (catches && Call<bool>(s_, pes_fn_14058F220, teams_, me_, uint8_t(hold.frames))) {
      DoCatch(hold.frames, hold.how);
      At<uint8_t>(memory_ + kMemoryCatchesFast) = 1;
      return;
    }
    UseHands(hold, catches, waits);
    int frames = hold.frames;
    if (frames > 0 && waits != 0) frames = InTime(frames, waits);
    if (frames > 0) return WhenHeGetsThere(frames);
    AtLast(frames, hold.unsure, worked_out);
  }

  // He is in a motion he has to finish first.
  bool IsBusy(int8_t m) {
    constexpr int kSavesFrom = 0x43, kSaves = 9;
    const bool moves = m == 2 || m == 3 || m == kKeeperMoves, saves_already = uint32_t(Action() - kSavesFrom) < uint32_t(kSaves);
    return (!moves || saves_already) && m != kPreJump && m != kJostles && !Traps(m) && answer_.order != kSavingMove && !IsOverHisSave(m);
  }
  bool IsOverHisSave(int8_t m) {
    if (!IsAKeepersSave(m)) return false;
    return motion_.contact_frame < motion_.frame || (motion_.contact_frame == 0 && !Call<bool>(s_, pes_fn_140A6E220, AddressOf(motion_)));
  }
  void InAMotion(int8_t m) {
    if (answer_.order != kNothing || !KicksOrSlides()) {
      Hold hold = {.until = over_the_line_};
      if (IsAKeepersSave(m)) Catches(hold, over_the_line_, goes_wide_);  // only so that his memory knows
      return;
    }
    const uint32_t next = At<uint32_t>(analysis_ + kAnalysisNext);
    if (!IsPlayer(next) || next == me_ || SideOf(next) == side_) return;
    const Running& his = MotionOf(next);
    if ((Dribbles(his.motion) || Traps(his.motion)) && !(his.frame < his.contact_frame && FramesOf(motion_) < FramesOf(his))) ClearAtOnce();
  }

  bool PicksUpALyingBall() {
    constexpr float kSecondsInAnHour = 3600;
    const auto& n = kPes.free;
    if (may_not_clear_ || !At<uint8_t>(analysis_ + kAnalysisBallIsStill + side_) || !(BallNow().y < n.lying)) return false;
    if (!(BallSpeed(0) < n.lying_speed / (FpsAsFloat() * kSecondsInAnHour))) return false;
    if (const uint32_t first = FirstOfTheirs().player; IsPlayer(first) && Call<bool>(s_, pes_fn_140A6E320, int(MotionOf(first).motion))) return false;  // he is about to kick it
    alignas(16) uint8_t wish[0x150], answer[0x80];
    Call(s_, pes_fn_1406B3C50, AddressOf(answer));
    Call(s_, pes_fn_140581B70, AddressOf(wish));
    return Call<bool>(s_, pes_fn_1406B4580, he_.motions, int(kPicksUpMotion), ball_, AddressOf(wish), AddressOf(answer));
  }

  // Hands, by the speed of the ball; then what else can be done if they do not reach it. `hold.frames` is when, 0 never.
  void UseHands(Hold& hold, bool catches, int waits) {
    int thinks = 0;
    const Hands hands = HandsForIt(hold.until, thinks);
    if (hands == Hands::kCatch && (catches || hold.frames > 0)) return HoldIt(hold, catches);
    if (hands != Hands::kPushAway && !TryBefore(hold)) return;
    PushItAway(hold, catches, thinks, waits);
  }

  void HoldIt(Hold& hold, bool catches) {
    const int frames = hold.frames;
    if (catches) {
      if (!NobodyDisturbs(frames)) {
        if (goes_wide_ && Action() != kKeeperPress) return;
        if (Snaps(hold.frames) && At<int16_t>(memory_ + kMemorySnaps) < kPes.clears.snaps) return Then(kSnapsUnder, hold, frames);
        if (Punches(hold.frames)) return Then(Save::kPunches, hold, frames);
        if (hold.frames > 0) return HoldItAgainst(hold, frames);
      }
      DoCatch(frames, hold.how);
      At<uint8_t>(memory_ + kMemoryIsAfterTheBall) = 1;
      hold.frames = frames ? frames : hold.frames;
      return;
    }
    HoldItAgainst(hold, 0);
  }
  void Then(Save what, Hold& hold, int frames) {
    Do(what, hold.frames);
    if (frames != 0) hold.frames = frames;
  }

  // Somebody can disturb him: out of the box he clears it, else he waits for it or punches.
  void HoldItAgainst(Hold& hold, int frames) {
    const auto& n = kPes.clears;
    const Vec3& meets = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A76240, body_));
    const float margin = Speed(body_) < n.slow ? n.box_margin_slow : n.box_margin;
    if (!NobodyDisturbs(hold.until)) {
      frames = hold.frames;
      if (Punches(hold.frames)) return Then(Save::kPunches, hold, frames);
      if (frames != 0) hold.frames = frames;
      return;
    }
    uint8_t how = 0;
    if (!may_not_clear_ && (std::abs(meets.x) < margin + FieldAt(kFieldBoxLine) || FieldAt(kFieldBoxHalfWidth) - margin < std::abs(meets.z)) && CanClear(how)) {
      Clear(how);
    } else if (Action() == kKeeperPress || (Action() == kSavingMove && Times().of[side_][0].player == me_)) {
      if (!IsAKeepersSave(motion_.motion) || !(TimeOf(FirstOfTheirs()) <= FpsAsFloat() + TimeOfMine())) {
        constexpr int kHalves = 3;  // 1.5 s
        const int late = int(uint32_t(Fps() * kHalves) >> 1);
        if (late < hold.frames && hold.frames < late + n.waits_frames && Speed(body_) < n.waits_speed) At<int32_t>(command_ + kCommandRun) = kRunHard;
        At<uint8_t>(memory_ + kMemoryIsAfterTheBall) = 1;
      }
    }
    if (frames != 0) hold.frames = frames;
  }

  // Too fast to hold, or no catch reaches it. False: something was found.
  bool TryBefore(Hold& hold) {
    if (Snaps(hold.frames)) {
      Do(kSnapsUnder, hold.frames);
      At<uint8_t>(memory_ + kMemoryIsAfterTheBall) = 1;
      return false;
    }
    if (hold.frames >= 1) return false;
    if (!Punches(hold.frames)) return true;
    Do(Save::kPunches, hold.frames);
    return false;
  }

  void PushItAway(Hold& hold, bool catches, int thinks, int waits) {
    if (thinks != 0 && waits == 0) {
      const float ahead = float(uint32_t(thinks));
      const Vec3 &speed = At<Vec3>(body_ + kMotionSpeed), &at = PositionOf(body_);
      const Vec3 there = {ahead * speed.x + at.x, ahead * speed.y + at.y, ahead * speed.z + at.z};
      const int moves = Call<int>(s_, pes_fn_140A75BE0, body_), after = thinks;
      const float facing = Facing(body_);
      constexpr float kSlowest = 0.6944444f;
      Vec3 run;
      const uint64_t runs = Call<uint64_t>(s_, pes_fn_140A6C6D0, body_, AddressOf(run), kSlowest / FpsAsFloat());
      uint8_t unused = 0;
      if (Call<bool>(s_, pes_fn_14058BD90, AddressOf(hold.frames), AddressOf(hold.until), AddressOf(after), AddressOf(there), runs, facing, AddressOf(moves), AddressOf(over_the_line_), AddressOf(hold.how),
                     AddressOf(unused), AddressOf(hold.unsure), Me(), command_) ||
          (catches && int(uint32_t(Fps()) >> 1) < At<int32_t>(memory_ + kMemoryCatchTime)))
        return;  // he will have it later
    }
    if (Snaps(hold.frames)) return Do(kSnapsUnder, hold.frames);
    uint8_t scoops = 0;
    if (!hold.unsure && (!goes_wide_ || At<uint8_t>(memory_ + kMemoryMayDeflectWide) || Action() == kKeeperPress) && PushesOrScoops(hold.frames, scoops, hold.unsure) && !Traps(motion_.motion))
      scoops ? DoScoop(hold.frames, false) : Do(kPushesAway, hold.frames);
  }

  // He reacts late: is the ball in by then.
  int InTime(int frames, int waits) {
    constexpr int kNotAnyMore = -1;
    const auto& n = kPes.clears;
    if (uint32_t(frames + waits) >= uint32_t(kFramesKnown)) return kNotAnyMore;
    if (FieldAt(kFieldHalfLength) - n.before_the_line < std::abs(BallIn(frames + waits).x)) frames = kNotAnyMore;
    return frames - waits <= int(FpsAsFloat() * n.reacts_seconds + 0.5f) ? kNotAnyMore : frames;
  }

  // The ball will be his: outside the box, or with nobody near, he clears it instead.
  void WhenHeGetsThere(int frames) {
    const auto& n = kPes.clears;
    uint8_t how = 0;
    if (!IsPlayer(At<uint32_t>(analysis_ + kAnalysisNext))) {
      if (!(FieldAt(kFieldBoxLine) + n.out_of_the_box <= std::abs(BallIn(frames).x)) && CanClear(how)) Clear(how);
      return;
    }
    const float margin = Speed(body_) < n.slow ? n.later_box_margin_slow : n.later_box_margin;
    const Vec3& me = PositionOf(body_);
    const bool at_the_edge = std::abs(me.x) < margin + FieldAt(kFieldBoxLine) || FieldAt(kFieldBoxHalfWidth) - margin - n.side_adds < std::abs(me.z);
    if (at_the_edge && At<uint8_t>(analysis_ + kAnalysisBallInBox + side_) && TimeOf(FirstOfTheirs()) < float(uint32_t(frames + Fps() * int(n.others_later_seconds))) && CanClear(how)) return Clear(how);
    Blocks();
  }

  void AtLast(int frames, uint8_t unsure, int worked_out) {
    if ((!unsure || (Action() == kKeeperPress && BallNow().y < kPes.free.lying)) && !At<uint8_t>(command_ + kCommandNoTackle) && Tackles(frames)) {
      Do(kTacklesIt, frames);
      if (!At<uint8_t>(memory_ + kMemoryOpponentIsUnsure) && int(uint32_t(Fps()) >> 1) < At<int32_t>(memory_ + kMemoryCatchTime)) At<uint8_t>(memory_ + kMemoryIsAfterTheBall) = 1;
      return;
    }
    if (Blocks()) return;
    if (worked_out != Now() && BlocksLate(frames, unsure)) {
      if (SeesItOff(true, frames)) answer_.order = kSeesItOff;
      return;
    }
    if (!unsure && SeesItOff(false, frames)) {
      answer_.order = kSeesItOff;
      return;
    }
    uint8_t how = 0;
    if (MayClear(how)) return Clear(how);
    if (MakesShift()) answer_.order = kMakeshift;
  }

  // Catch, punch or push, as if he reached it. `thinks`: so many frames he still needs before he can do more than push.
  Hands HandsForIt(int until, int& thinks) {
    const auto& n = kPes.hands;
    const int frame = until < 0 ? 0 : until > kLastFrameKnown ? kLastFrameKnown : until;
    const uint64_t gifts = Gifts(me_), event = Event(0);
    constexpr float kBest = 99, kCentimetre = 0.01f, kHalfTurn = 180, kSlowest = 0.6944444f;
    const float catching = float(At<uint8_t>(gifts + kGiftsCatching));
    Ball ball = {.speed = KmPerHour(BallSpeed(frame)), .catching = catching > 0 ? catching < kBest ? catching / kBest : 1 : 0};
    Vec3 kicked;
    Call(s_, pes_fn_140A6CBD0, event + kEventPlace, AddressOf(kicked));
    const Vec3 &me = PositionOf(body_), there = BallIn(frame);
    ball.from_the_kick = Between(me, kicked);
    const Vec3 step = BallMoves(frame);
    float heading;
    const float ball_heading = At<float>(Call<uint64_t>(s_, pes_fn_14046F230, AddressOf(step), AddressOf(heading)));
    const float from_the_ball = At<float>(analysis_ + kAnalysisFromTheBall + 4 * uint64_t(me_)), facing = Facing(body_);
    if (AngleBetween(Wrapped(ball_heading), Wrapped(from_the_ball)) < n.at_him && there.y < float(At<uint8_t>(gifts + kGiftsHeight)) * kCentimetre * n.reach)
      ball.easier = Easier(ball.from_the_kick, AngleBetween(Wrapped(Wrapped(from_the_ball + kHalfTurn)), Wrapped(facing)));

    Vec3 run;
    const Vec3& runs = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6C990, body_, AddressOf(run), kSlowest / FpsAsFloat()));
    if (KmPerHour(std::sqrt(runs.y * runs.y + runs.x * runs.x + runs.z * runs.z)) > n.runs && !IsAKeepersSave(motion_.motion)) {
      const float course = At<float>(Call<uint64_t>(s_, pes_fn_14046F230, body_ + kMotionSpeed, AddressOf(heading)));
      if (RunsTheWrongWay(facing, course, PlainBearing(me, there))) return Hands::kPushAway;
    }
    const uint64_t table = Call<uint64_t>(s_, pes_fn_141E5D4C0, At<uint64_t>(kSettings), kGoalkeeperTable);
    const int since = Since(event);
    const bool is_ours = At<int32_t>(event + kEventBy) == side_;
    constexpr float kThird = 3, kRound = 0.5f;
    const float collapses = At<float>(table + kCollapsingSeconds);
    const int drops = int(FpsAsFloat() * ((collapses + collapses) / kThird) + kRound), needs = ThinksFor(ball.catching, FpsAsFloat());
    if (is_ours || (since >= drops && needs <= since)) return HandsFor(ball);
    thinks = (since < drops ? drops : needs) - since;
    return Hands::kPushAway;
  }

  Answer& answer_;
  const Thinks& he_;
  const uint32_t me_;
  const uint64_t command_;
  const uint8_t& may_not_clear_;
  const uint64_t memory_, body_;
  const Running& motion_;
  int over_the_line_ = 0;  // the frame
  uint8_t goes_wide_ = 0;
  uint32_t touch_ = kNobody;
};

constexpr uint64_t kFifth = 0x28;  // argument, above the return address
uint64_t MemoryOf(const PesState& s) { return At<uint64_t>(s.gpr[4] + kFifth); }

// (his answer, what he knows, the command to his body, he may not clear the ball, his memory)
void SaveIt(PesState& s) { KeepersSave(s, At<Answer>(s.gpr[RCX]), At<Thinks>(s.gpr[RDX]), s.gpr[R8], At<uint8_t>(s.gpr[R9]), MemoryOf(s)).Decide(); }

// What PES's own answers write: his memory, the command, and what his motions remember with the number they draw next.
constexpr uint64_t kCommandBytes = 0x1A00, kMemoryFrom = 0x1200, kMemoryBytes = 0x200, kMotionsBytes = 0x3400;

}  // namespace

PES_REPLACE(142112A50, SaveIt, {s.gpr[RCX] + offsetof(Answer, order), sizeof(int32_t)}, {s.gpr[R8], kCommandBytes}, {MemoryOf(s) + kMemoryFrom, kMemoryBytes},
            {At<Thinks>(s.gpr[RDX]).motions, kMotionsBytes})
