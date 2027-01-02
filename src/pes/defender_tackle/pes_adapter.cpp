// Between PES's match and tackle.hpp: may he tackle (0x140970E40 with 0x14096FDA0 and 0x140971450), may he slide (0x140971BA0). Both only answer; what the
// tackle then is made of stays PES's. docs/re/pes-re-defender-decisions.md 1 to 3.
#include <algorithm>
#include <cmath>

#include "../angles.hpp"
#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "tackle.hpp"

#define PES_FUNCTIONS(X)                                                                                                                         \
  X(140A489D0) X(140A3AF90) X(140A3B520) X(140A62FE0) X(140A3E7D0) X(140A3E840) X(140A3E8C0) X(140A60530) X(140A50E00) X(140A604D0) X(140A57710) \
  X(140A57650) X(14042D470) X(140A6C6D0) X(140A6C8F0) X(140A92C80) X(140A92950) X(140439F50) X(140474C40) X(140587E20) X(140A4DD60) X(140A4D280) \
  X(1404BCAD0) X(140591A10) X(140A8F7C0) X(140A8FF10) X(140A4FEA0) X(140A4F1E0) X(140A4C7A0) X(140A4EE40) X(140A539D0) X(140A53690) X(140A58550) \
  X(140A75BE0) X(14096F9A0) X(1409F9600) X(1405BEBD0) X(1406B4C10) X(1406B3D60) X(1406B3C50) X(1406B4580) X(140581B70) X(140973000) X(140972870) \
  X(140973460) X(141E5D4C0) X(140A6E300) X(140A6E3F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::defender_tackle;
using pes::AngleBetween;
using pes::At;
using pes::Call;
using pes::Wrapped;

enum { RAX = 0, RCX = 1 };

// What every one of his possible reactions is given.
struct Thinks {
  uint32_t frame;
  int32_t player;
  uint8_t unknown_08[0x20];
  uint64_t order, tables, teams, motions;
};
static_assert(offsetof(Thinks, order) == 0x28 && offsetof(Thinks, motions) == 0x40);

constexpr int kTackleTable = 0x3C, kTrapTable = 0x3E;
constexpr uint64_t kSideStepByItself = 0x6C, kSafetyLastLine = 0x74, kSafetyNoCover = 0x78, kFreeMoveMode = 0x84, kSideStepByHand = 0x88, kTouchAfterSeconds = 0x1B8;
constexpr int kFreeMoveModeOff = 2;
constexpr uint64_t kGiftsStyles = 0x48, kDestroyer = 12, kThinksPlace = 0x12B0, kMotionIsUnusual = 0x40;
constexpr uint64_t kAnalysisFromTheBall = 0x247D4, kAnalysisBearings = 0x23F7C, kBearingsOfAMan = 0x58, kAnalysisBallRanks = 0x247BE, kAnalysisTimeRanks = 0x248F2;
constexpr uint64_t kTeamFlagB8A2 = 0xB8A2;
constexpr uint64_t kPadBytes = 0x74, kPadKind = 0x00, kPadPlayer = 0x20, kPadHand = 0x72;
constexpr int kPads = 24, kUsualFrames = 17, kSlidesAllowed = 8, kPressuring = 6;
constexpr int8_t kStepMove = 3;
constexpr float kSpeedFloor = 0.6944444f;  // metres a second: a slower man goes where he looks

struct Way {
  float x, y, z;
};

class Defender : Match {
 public:
  Defender(PesState& s, const Thinks& he)
      : Match(s, he.teams, SideOf(uint32_t(he.player))), he_(he), me_(he.player), team_(TeamOf(side_)), body_(Body(he.player)), motion_(MotionOf(he.player)) {}

  bool MayTackle() {
    const auto& n = kPes.tackle;
    if (!Call<bool>(s_, pes_fn_1406B4C10, he_.motions, int(kTackles)) || Traps(motion_.motion) || motion_.motion == kDodges || HasJustPlayedIt()) return false;
    target_ = Call<uint32_t>(s_, pes_fn_140A50E00, teams_, me_);
    const Vec3 place = ContactPlace(kTackles);
    const int action = Action();
    if (IsSteeredByHand() && !HandAllowsATackle(action)) return false;
    if (action != kFreeRun && action != kWaitTimer && action != kDelay && action != kPress && action != kSandwich) {
      const Vec3 ball = BallIn(Fps() / n.ball_ahead_divides_second);
      if (AngleBetween(Wrapped(Course(body_)), Wrapped(Bearing(Position(), ball))) > n.ball_on_his_course || SquaredBetween(Position(), ball) > n.ball_near_squared) return false;
    }
    if (place.y > n.ball_height || !IsWellPlaced(place) || NeedsNoTackle(place)) return false;
    return !IsPlayer(target_) || !IsPlayer(LastTouch()) || action != kPress || !IsSteeredByHand() || !IsRightBehind(Body(target_));
  }

  bool MaySlide() {
    const auto& n = kPes.slide;
    if (Play() != kInPlay || Slides(motion_.motion) || (Now() & 1) == 0) return false;  // looks only every other frame
    if (IsPlayer(me_) && At<uint8_t>(analysis_ + kAnalysisTimeRanks + me_) > 1 && At<uint8_t>(analysis_ + kAnalysisBallRanks + me_) > 1) return false;  // the two nearest only
    if (HadEvent11Lately() || !TeamSlides() || At<uint8_t>(team_ + kTeamHasTheBall) || AHandForbids()) return false;
    const int8_t m = motion_.motion;
    if (m == kTackles || IsAKeepersSave(m) || Traps(m) || IsFalling(motion_)) return false;
    const Vec3 place = ContactPlace(kSlides);
    const float distance = Call<float>(s_, pes_fn_140A4DD60, teams_, me_, AddressOf(place)), towards = Call<float>(s_, pes_fn_140A4D280, teams_, me_, AddressOf(place));

    int boldness = SlideBoldness(SlideTemper());
    if (Call<bool>(s_, pes_fn_140A4C7A0, teams_, AddressOf(place), side_)) {
      if (boldness < n.in_the_box) return false;
      boldness = IsMostAggressive() ? n.in_the_box_counts : 0;
    }
    if (boldness == 3 && IsSteeredByHand()) boldness = 2;
    if (Call<bool>(s_, pes_fn_140A6E300, int(m)) || BallIn(n.ball_ahead_frames).y > n.ball_height || distance >= SlideReach(boldness)) return false;
    const Way& run = At<Way>(Call<uint64_t>(s_, pes_fn_140A6C6D0, body_, AddressOf(scratch_), kSpeedFloor / FpsAsFloat()));
    const float speed = std::sqrt(run.z * run.z + run.x * run.x);
    constexpr float kQuarterTurn = 90;  // the sine of so much more is the cosine
    if (KmPerHour(Sine(Wrapped(Course(body_) - towards) + kQuarterTurn, speed)) < SlideSpeed(boldness)) return false;
    const float to_the_place = PlainBearing(Position(), place), facing = Facing(body_);
    if (AngleBetween(facing, Wrapped(to_the_place)) >= n.ball_ahead) return false;
    if (SquaredBetween(Position(), At<Vec3>(Think(me_) + kThinksPlace)) > n.he_has_left_squared && AngleBetween(Wrapped(Course(body_)), Wrapped(to_the_place)) > n.off_his_way) return false;
    if (AngleBetween(facing, Call<float>(s_, pes_fn_140439F50, analysis_, me_)) >= n.sees_the_ball) return false;
    if (AMateSlides() || HitsAMan(place, boldness)) return false;
    if (AManIsInTheWay(n.way_to_each_side, 0) || Call<bool>(s_, pes_fn_140A53690, teams_, me_, Frames(kSlides, 0), 1.0f, 0)) return false;
    const uint32_t first = Call<uint32_t>(s_, pes_fn_140A4EE40, teams_, side_, AddressOf(place), 0);  // of ours at the place
    if (IsPlayer(first) && first != uint32_t(me_)) return false;
    if (!ReachesTheBall(place, boldness)) return false;

    Wish wish(*this);
    constexpr uint64_t kPlace = 0x7C, kKeepsTheBall = 0x88;
    At<Vec3>(wish.Field(kPlace)) = place;
    const bool keeps = Call<bool>(s_, pes_fn_140973460, AddressOf(he_), AddressOf(place));
    At<int32_t>(wish.Field(kKeepsTheBall)) = keeps;
    return wish.CanBeMoved(keeps ? kSlidesAndKeeps : kSlides);
  }

 private:
  // A motion asked for: is there one that does it?
  class Wish {
   public:
    explicit Wish(Defender& he) : he_(he) {
      Call(he.s_, pes_fn_1406B3C50, AddressOf(answer_));
      Call(he.s_, pes_fn_140581B70, AddressOf(wish_));
    }
    uint64_t Field(uint64_t what) { return AddressOf(wish_) + what; }
    bool CanBeMoved(int motion) { return Call<bool>(he_.s_, pes_fn_1406B4580, he_.he_.motions, motion, he_.ball_, AddressOf(wish_), AddressOf(answer_)); }

   private:
    Defender& he_;
    alignas(16) uint8_t wish_[0x150], answer_[0x80];
  };

  using Match::Position;
  const Vec3& Position() const { return PositionOf(body_); }
  int Action() const { return At<int32_t>(body_ + kMotionAction); }
  float KmPerHour(float per_frame) { return Call<float>(s_, pes_fn_14042D470, per_frame); }
  float Sine(float degrees, float times) { return Call<float>(s_, pes_fn_140A92C80, degrees, times); }
  float BallsCourse() { return At<float>(Call<uint64_t>(s_, pes_fn_140A57710, ball_)); }
  bool IsSteeredByHand() { return Match::IsSteeredByHand(me_); }
  bool IsMostAggressive() const { return At<int32_t>(team_ + kTeamDefends) == kMostAggressive; }
  uint64_t Table(int which) { return Call<uint64_t>(s_, pes_fn_141E5D4C0, he_.tables, which); }
  const Distances& NearestToHim() const { return NearestTo(uint32_t(me_)); }
  // The way from b to a as seen by one who looks there: x to his side, z ahead.
  Vec3 SeenAlong(const Vec3& a, const Vec3& b, float direction) {
    Vec3 way = {a.x - b.x, a.y - b.y, a.z - b.z};
    Call(s_, pes_fn_1404BCAD0, AddressOf(way), -direction);
    return way;
  }
  bool IsFalling(const Running& his) const {
    constexpr int kFallsNow = 13;
    return (his.flags >> kFallsNow & 1) || his.motion == 0x0F || Staggers(his.motion);
  }

  // Somebody stands or runs between him and the ball; counting the man who has it or not.
  bool AManIsInTheWay(float to_each_side, bool the_carrier_too) { return Call<bool>(s_, pes_fn_140A539D0, teams_, me_, to_each_side, int(the_carrier_too)); }

  // Frames until his foot is at the ball, by the kind of reach.
  int Frames(int motion, int reach) { return Call<uint16_t>(s_, pes_fn_1406B3D60, he_.motions, motion, reach); }
  int FramesOrUsual(int motion, int reach) {
    const int frames = Frames(motion, reach);
    return frames ? frames : kUsualFrames;
  }
  Vec3 ContactPlace(int motion) {
    Vec3 place;
    uint8_t unused = 0;
    Call(s_, pes_fn_1405BEBD0, teams_, me_, FramesOrUsual(motion, 0), AddressOf(place), 1, AddressOf(unused));
    return place;
  }

  // Of the tackle; the slide knows more.
  Temper TackleTemper() {
    const uint64_t gifts = Gifts(me_);
    const uint64_t record = Call<uint64_t>(s_, pes_fn_140A3AF90, Call<uint64_t>(s_, pes_fn_140A489D0, Main(), side_), me_);
    return {.is_destroyer = (At<uint32_t>(gifts + kGiftsStyles) >> kDestroyer & 1) != 0, .most_aggressive = IsMostAggressive(), .is_booked = Call<bool>(s_, pes_fn_140A3B520, record) && At<uint8_t>(record) != 0};
  }
  Temper SlideTemper() {
    const uint32_t marked = At<uint32_t>(team_ + kTeamMarks + 4 * NumberOf(uint32_t(me_)));
    Temper t = TackleTemper();
    t.pressuring_aggressive = Tactic(kPressuring) == 0;
    t.tight_marking = IsOrdered(kTightMarking, marked);
    t.chases_the_game = At<uint8_t>(team_ + kTeamChasesTheGame) == 1;
    t.is_tired = float(Call<uint8_t>(s_, pes_fn_140A58550, Think(me_))) < kPes.slide.is_tired;
    t.flag_b8a2 = At<uint8_t>(team_ + kTeamFlagB8A2) != 0;
    return t;
  }

  // ---- the tackle

  // Nobody has the ball, he had it last, and that is not a second ago.
  bool HasJustPlayedIt() {
    uint64_t now, before;
    Call(s_, pes_fn_140A3E7D0, Events(), AddressOf(now), 0);
    if (Call<bool>(s_, pes_fn_140A60530, AddressOf(now))) return false;
    Call(s_, pes_fn_140A3E7D0, Events(), AddressOf(before), 1);
    return before == Call<uint64_t>(s_, pes_fn_140A62FE0, teams_, me_) &&
           Call<uint32_t>(s_, pes_fn_140A3E840, Events(), 0) < uint32_t(Fps() * int(kPes.tackle.own_touch_seconds));
  }

  // A man steered by hand tackles by himself only when he is left to run, or waits and the ball is not already his.
  bool HandAllowsATackle(int action) {
    const uint64_t table = Table(kTackleTable);
    if (action == kDelay || action == kPress || action == kSandwich) return true;
    if (action == kFreeRun) {
      if (At<int32_t>(table + kFreeMoveMode) == kFreeMoveModeOff || motion_.motion != kStepMove) return true;
      return At<uint8_t>(table + (Call<int>(s_, pes_fn_140A75BE0, body_) == 2 ? kSideStepByHand : kSideStepByItself)) != 0;
    }
    if (action != kWaitTimer) return false;
    constexpr float kLooksAhead = 0.1f, kHalf = 0.5f, kOffTheBallsCourse = 20, kOffHisCourse = 15;
    constexpr uint64_t kMotionSpeed = 0x574;
    const Vec3 ball = BallNow();
    const float ahead = float(uint32_t(FpsAsFloat() * kLooksAhead + kHalf));
    const Vec3& speed = At<Vec3>(body_ + kMotionSpeed);
    const Vec3 next = {ahead * speed.x + Position().x, 0, ahead * speed.z + Position().z};
    const float off_the_balls = AngleBetween(BallsCourse(), Wrapped(PlainBearing(ball, next)));
    const float off_his = AngleBetween(Wrapped(Course(body_)), Wrapped(Bearing(Position(), BallIn(int(FpsAsFloat() * kLooksAhead + kHalf)))));
    return !(off_the_balls > kOffTheBallsCourse && off_his > kOffHisCourse);
  }
  bool IsRightBehind(uint64_t man) {
    constexpr float kToEachSide = 1.2f, kBehind = 2;
    return Call<bool>(s_, pes_fn_140A8FF10, AddressOf(Position()), AddressOf(PositionOf(man)), Facing(man), kToEachSide, 0.0f, kBehind);
  }

  Vec3 Soon(uint64_t body) {
    const float ahead = FpsAsFloat() * kPes.tackle.looks_ahead_seconds;
    const Way& speed = At<Way>(Call<uint64_t>(s_, pes_fn_140A6C8F0, body, AddressOf(scratch_)));
    const Vec3& at = PositionOf(body);
    return {at.x + ahead * speed.x, at.y + ahead * speed.y, at.z + ahead * speed.z};
  }

  bool IsWellPlaced(const Vec3& place) {
    const auto& n = kPes.tackle;
    if (KeeperHasTheBall()) return false;
    const uint64_t event = Event(0), his_body = Body(target_);
    const Running& his = MotionOf(target_);
    const int boldness = TackleBoldness(TackleTemper()), since = Since(event);
    const Vec3 me = Soon(body_), he = Soon(his_body);
    const float facing = Facing(body_), to_the_place = Bearing(me, place);
    float to_come = 1;
    if (his.contact_frame != 0 && At<uint8_t>(AddressOf(his) + kMotionIsUnusual) != 1 && his.frame <= his.contact_frame) to_come = Sine(TouchToCome(his.frame, his.contact_frame), 1);
    if (WasPlayedByUs(event)) return false;

    constexpr float kHalfTurn = 180;
    if (AngleBetween(Wrapped(Wrapped(At<float>(analysis_ + kAnalysisFromTheBall + 4 * me_) + kHalfTurn)), facing) > n.ball_in_his_sight) return false;
    const Vec3 ball = BallIn(1);
    const float my_way = Between(me, ball), his_way = Between(he, ball), to_the_ball = Bearing(me, ball), his_to_the_ball = Bearing(he, ball);
    if (AngleBetween(facing, Bearing(me, he)) > n.carrier_in_his_sight || his_way > n.ball_at_the_carrier) return false;
    if (std::abs(SeenAlong(me, he, his_to_the_ball).x) < n.in_line && my_way < his_way && AngleBetween(facing, Wrapped(to_the_ball)) < n.faces_the_ball &&
        (AngleBetween(facing, BallsCourse()) < n.ball_rolls_away || KmPerHour(Call<float>(s_, pes_fn_140A57650, ball_, 1)) < n.ball_is_slow))
      return false;
    if (!IsPlayer(LastTouch()) && IsBehindTheMan(place, he, ball)) return false;
    if (!Call<bool>(s_, pes_fn_140A6E300, int(motion_.motion))) {
      if (boldness == 0 && Call<bool>(s_, pes_fn_14096F9A0, teams_, me_, 0, 0)) return false;
      if (ComesFromBehind(his, his_body, to_the_place, boldness)) return false;
    }
    if (Action() != kPress && Action() != kSandwich && IsTooRisky(me, to_come, since)) return false;
    if (IsTooLateForTheKick(his, Between(me, place), boldness) || AMateHasIt(his)) return false;

    Wish wish(*this);
    constexpr uint64_t kPlace = 0x8C, kWhom = 0x98, kHow = 0x9C, kByHimself = 0xA0, kIsOrdered = 0xA1;
    constexpr int kFromARun = 5;
    At<Vec3>(wish.Field(kPlace)) = place;
    At<uint8_t>(wish.Field(kByHimself)) = 1;
    At<uint32_t>(wish.Field(kWhom)) = target_;
    if (HasMarkingOrder()) At<uint8_t>(wish.Field(kIsOrdered)) = 1;
    if (Action() == kFreeRun || (Action() == kWaitTimer && IsSteeredByHand())) At<int32_t>(wish.Field(kHow)) = kFromARun;
    if (!wish.CanBeMoved(kTackles)) return false;
    return !IsSteeredByHand() || Action() == kPress || HandSeesThePlace(place);
  }

  // The last thing that happened to the ball was one of our own passes or shots, or event 8.
  bool WasPlayedByUs(uint64_t event) {
    constexpr int kEvent8 = 8;
    const int kind = At<int32_t>(event);
    return kind == kEvent8 || (IsStrike(kind) && SideOf(EventBy(event)) == side_);
  }

  bool IsBehindTheMan(const Vec3& place, const Vec3& he, const Vec3& ball) {
    return std::abs(SeenAlongWrapped(place, he, Bearing(place, ball)).x) < kPes.tackle.through_the_man && SquaredBetween(place, he) < SquaredBetween(place, ball);
  }
  Vec3 SeenAlongWrapped(const Vec3& a, const Vec3& b, float direction) {
    Vec3 way = {a.x - b.x, a.y - b.y, a.z - b.z};
    const float back = Wrapped(-1.0f * Wrapped(direction));
    Call(s_, pes_fn_140591A10, AddressOf(way), AddressOf(back));
    return way;
  }

  bool ComesFromBehind(const Running& his, uint64_t his_body, float to_the_place, int boldness) {
    const auto& n = kPes.tackle;
    if (!Call<bool>(s_, pes_fn_140A6E3F0, int(his.motion))) return false;  // he kicks, falls or tackles
    const float to_me = Bearing(PositionOf(his_body), Position());
    return AngleBetween(Facing(his_body), Wrapped(to_me)) > n.is_behind && AngleBetween(to_the_place, Wrapped(to_me)) < n.straight_behind[boldness] &&
           AngleBetween(Facing(body_), to_the_place) <= n.straight_ahead;
  }

  // He is not told to press and nobody is behind him: only while the carrier's touch has just begun.
  bool IsTooRisky(const Vec3& me, float to_come, int since) {
    const auto& n = kPes.tackle;
    const float back = OwnGoalwards(team_), to_the_goal = Call<float>(s_, pes_fn_140587E20, analysis_, At<int8_t>(team_ + kTeamForward), me_);
    const float between = Call<float>(s_, pes_fn_140A92950, back, to_the_goal, AngleBetween(Wrapped(back), Wrapped(to_the_goal)) * n.cover_turn);
    const bool covered = Call<bool>(s_, pes_fn_140A4FEA0, teams_, side_, AddressOf(me), between, n.cover_cone, n.cover_within, 1.0f, 0);
    constexpr int kOurThird = 2;  // INF
    if (covered || since <= int(uint32_t(Fps()) / uint32_t(n.touch_is_fresh_divides_second))) return false;
    const uint64_t table = Table(kTackleTable);
    const float line = At<float>(analysis_ + kAnalysisOffsideLines + kOffsideLineBytes * side_);
    return (Call<int>(s_, pes_fn_140A4F1E0, AddressOf(me), At<int8_t>(team_ + kTeamForward)) == kOurThird && to_come < At<float>(table + kSafetyNoCover)) ||
           (std::abs(line - Position().x) < n.last_line_within && to_come < At<float>(table + kSafetyLastLine));
  }

  bool IsTooLateForTheKick(const Running& his, float distance, int boldness) {
    if (!Kicks(his.motion) || his.contact_frame == 0) return false;
    const int left = int(his.contact_frame) - int(his.frame);
    return left > 0 && left < FramesNeeded(FramesOrUsual(kTackles, KindOfReach(distance)), boldness, Fps());
  }

  // One of ours within 10 m is at it: he tackles already (by the carrier's frame, not his own), or has the ball and is much nearer.
  bool AMateHasIt(const Running& carriers) {
    const auto& n = kPes.tackle;
    for (int nth = 0; nth < kTeamSize; ++nth) {
      const Nearest& mate = NearestToHim().of[side_][nth];
      if (!IsPlayer(mate.player)) continue;
      if (mate.distance_squared > n.mates_within_squared) break;
      const Running& his = MotionOf(mate.player);
      if (his.contact_frame == 0) continue;
      if (his.motion == kTackles) {
        if (carriers.frame <= his.contact_frame && his.contact_frame / 2 <= carriers.frame) return true;
      } else if (Traps(his.motion) && his.frame <= his.contact_frame) {
        const Vec3 ball = BallIn(1);
        if (Between(Position(mate.player), ball) * n.mate_much_nearer < Between(Position(), ball)) return true;
      }
    }
    return false;
  }

  bool HasMarkingOrder() const {
    constexpr uint8_t kNoOrder = 0xF8, kOrderBits = 0x7F;
    if (!he_.order) return false;
    const uint8_t order = At<uint8_t>(he_.order);
    return order < kNoOrder && (order & kOrderBits) >= kMark && (order & kOrderBits) <= kContact;
  }

  bool HandSeesThePlace(const Vec3& place) {
    constexpr float kRuns = 8, kSees = 90, kSeesRunning = 65;
    const Way& run = At<Way>(Call<uint64_t>(s_, pes_fn_140A6C6D0, body_, AddressOf(scratch_), kSpeedFloor / FpsAsFloat()));
    const bool runs = !(KmPerHour(std::sqrt(run.z * run.z + run.x * run.x)) < kRuns);
    return !(AngleBetween(Facing(body_), Bearing(Position(), place)) > (runs ? kSeesRunning : kSees));
  }

  // The carrier does not have the ball under control, or he gets it anyway.
  bool NeedsNoTackle(const Vec3& place) {
    const auto& n = kPes.unneeded;
    const uint64_t his_body = Body(target_);
    const Running& his = MotionOf(target_);
    const float facing = Facing(body_), turned = AngleBetween(facing, Facing(his_body));
    const uint32_t touch = LastTouch();
    if (IsPlayer(touch) && !Call<bool>(s_, pes_fn_1409F9600, AddressOf(he_), AddressOf(target_), FramesOrUsual(7, -1))) return false;
    const float off = AngleBetween(facing, Bearing(Position(), place));
    if (off < n.head_on_faces && turned > n.head_on_turned) {
      const float to_him = At<float>(analysis_ + kAnalysisBearings + (me_ < kPlayers ? me_ * int64_t(kBearingsOfAMan) : 0) + 4 * uint64_t(target_));
      if (AngleBetween(facing, Wrapped(to_him)) < n.head_on_faces && std::sqrt(NearestToHim().Squared(target_)) < n.head_on_within) return false;
    }
    const bool turns = At<uint8_t>(his_body + 4) != 0;
    if (Dribbles(his.motion)) {
      if (his.contact_frame != 0 && his.frame < his.contact_frame + n.after_kick_frames && turns) return false;
    } else {
      if (Traps(his.motion)) return false;
      if (Staggers(his.motion) || !IsPlayer(touch)) return true;
    }
    const float from_him = SquaredBetween(PositionOf(his_body), place);
    if (!(Speed(his_body) < n.carrier_stands) || turns) {
      if (off < n.faces_the_place && TakesItWithoutATackle(turned, from_him, SquaredBetween(Position(), place))) {
        const float seconds = IsPlayer(touch) && uint32_t(me_) != touch ? At<float>(Table(kTrapTable) + kTouchAfterSeconds) : 0;
        if (int(FpsAsFloat() * seconds) < Since(Event(0))) return true;
      }
    } else if (from_him > n.standing_carrier_squared) {
      return true;
    }
    return AManIsInTheWay(n.way_to_each_side, 1);
  }

  // ---- the slide

  bool HadEvent11Lately() {
    constexpr int kEvent11 = 11, kLast = 4;
    const uint64_t mine = Call<uint64_t>(s_, pes_fn_140A62FE0, teams_, me_);
    const int events = std::min(kLast, Call<int>(s_, pes_fn_140A3E8C0, Events(), 0));
    for (int nth = 0; nth < events; ++nth) {
      const uint64_t event = Event(nth);
      if (uint32_t(int64_t(FpsAsFloat() * kPes.slide.after_event11_seconds + 0.5f)) < uint32_t(Since(event))) return false;
      if (At<int32_t>(event) == kEvent11 && At<uint64_t>(event + kEventBy) == mine) return true;
    }
    return false;
  }
  bool TeamSlides() {
    const int level = At<uint8_t>(team_ + kTeamLevelIsOff) ? 0 : At<int32_t>(team_ + kTeamLevel);
    return Call<bool>(s_, pes_fn_140A604D0, AddressOf(level), kSlidesAllowed);
  }

  // Someone at a pad on his side, or steering him, is in state 1 or 2 (INF: helps himself).
  bool AHandForbids() {
    bool forbids = false;
    const uint64_t pads = At<uint64_t>(Main() + kMainPads);
    for (int nth = 0; nth < kPads; ++nth) {
      const uint64_t pad = pads + nth * kPadBytes;
      if ((At<uint8_t>(pad + kPadKind) & 0xFD) != 0) continue;
      const int player = At<int32_t>(pad + kPadPlayer), hand = At<uint8_t>(pad + kPadHand);
      const bool acts = hand == 1 || hand == 2;
      if (player == me_) return acts;
      if (SideOf(uint32_t(player)) == side_) forbids |= acts;
    }
    return forbids;
  }

  bool AMateSlides() {
    for (int nth = 0; nth < kTeamSize; ++nth) {
      const Nearest& mate = NearestToHim().of[side_][nth];
      if (!IsPlayer(mate.player)) continue;
      if (mate.distance_squared > kPes.slide.men_within_squared) break;
      if (Slides(MotionOf(mate.player).motion)) return true;
    }
    return false;
  }

  bool HitsAMan(const Vec3& place, int boldness) {
    const auto& n = kPes.slide;
    for (int nth = 0; nth < kTeamSize; ++nth) {
      const Nearest& other = NearestToHim().of[Opposite(side_)][nth];
      if (!IsPlayer(other.player) || other.distance_squared > n.men_within_squared) break;
      if (!IsOnThePitch(other.player)) continue;
      float way;
      Call(s_, pes_fn_140474C40, AddressOf(Position()), AddressOf(way), AddressOf(place));
      const uint64_t his = Body(other.player);
      if (boldness < 3 && SquaredBetween(PositionOf(his), place) < n.opponent_at_the_ball_squared && AngleBetween(Wrapped(way), Facing(his)) < n.opponent_faces_him) return true;
      constexpr float kHalf = 0.5f;
      const float half = Between(Position(), place) * kHalf, ahead = Wrapped(way);
      Vec3 middle = Position();
      Call(s_, pes_fn_140A8F7C0, AddressOf(middle), AddressOf(ahead), half);
      if (Call<bool>(s_, pes_fn_140A8FF10, AddressOf(PositionOf(his)), AddressOf(middle), way, n.path_half_width - float(boldness) * n.path_narrower_per_boldness, half * n.path_ahead, half + n.path_behind_adds)) return true;
    }
    return false;
  }

  // The rest of it is PES's: a loose ball, or one an opponent has.
  bool ReachesTheBall(const Vec3& place, int boldness) {
    const uint32_t touch = LastTouch();
    if (IsPlayer(touch)) return SideOf(touch) != side_ && Call<bool>(s_, pes_fn_140972870, AddressOf(he_), AddressOf(place), touch, boldness);
    const uint32_t goer = At<uint32_t>(TeamOf(Opposite(side_)) + kTeamGoesForTheBall);
    if (IsPlayer(goer) && SquaredBetween(Position(), Position(goer)) > kPes.slide.loose_ball_opponent_squared) return false;
    return Call<bool>(s_, pes_fn_140973000, AddressOf(he_), AddressOf(place), boldness);
  }

  const Thinks& he_;
  const int me_;
  const uint64_t team_, body_;
  const Running& motion_;
  uint32_t target_ = kNobody;
  Way scratch_;
};

// (what he knows): whether he may tackle now
void MayTackle(PesState& s) { s.gpr[RAX] = Defender(s, At<Thinks>(s.gpr[RCX])).MayTackle(); }
void MaySlide(PesState& s) { s.gpr[RAX] = Defender(s, At<Thinks>(s.gpr[RCX])).MaySlide(); }

// What PES's motions keep of the last question put to them.
uint64_t MemoryOfTheMotions(const PesState& s) { return At<Thinks>(s.gpr[RCX]).motions + 0xD48; }
constexpr uint64_t kMemoryBytes = 0x100;

}  // namespace

PES_REPLACE_ANSWERS(140970E40, MayTackle, 1, {MemoryOfTheMotions(s), kMemoryBytes})
PES_REPLACE_ANSWERS(140971BA0, MaySlide, 1, {MemoryOfTheMotions(s), kMemoryBytes})
