// Between PES's match and reach.hpp: 0x140585020, may the goalkeeper clear the ball.
#include <cmath>
#include <cstring>

#include "../defence_match.hpp"
#include "../keeper_memory.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"
#include "reach.hpp"

#define PES_FUNCTIONS(X)                                                                                                                    \
  X(14043A0A0) X(14044E020) X(140439F50) X(140458740) X(140477130) X(140581B00) X(140581B70) X(1406B3C50) X(1406B4580) X(140A3E900)         \
  X(140A48A30) X(140A489D0) X(140A4D350) X(140A4F890) X(140A62D90) X(140A6D400) X(140A6E050) X(140A6E320) X(140A71540) X(140A75BE0)         \
  X(140A76240) X(140A92D40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::save_reach;
using pes::At;
using pes::CallFromPesFrame;
using pes::keeper::Thinks;

constexpr uint64_t kFrame = 0x498;  // PES's own stack below the return address: four pushes and 0x478
constexpr uint64_t kPitch = 0x2AA8, kBodyBusyFrames = 0x142C, kBodyUnknown20 = 0x20, kBodyGiftsHeight = 0x31;  // OPEN the second
constexpr uint64_t kMotionPlace = 0x55C, kMotionStep = 0x574, kMotionTurn = 0x554, kMotionDoes = 0x5D0;
constexpr uint64_t kPadsMen = 0x20, kPadsManBytes = 116, kTeamWay = 0x254;
constexpr int kPadsMenKept = 24;
constexpr uint64_t kAnalysisForWhom = 0x2483C;  // INF: the man the ball is for
constexpr uint64_t kMemoryHasTime = 0x1329, kMemoryTime = 0x132C;  // INF
constexpr uint64_t kClipKind = 0x1, kClipFrom = 0x1A, kClipTo = 0x1C, kClipNumber = 0x34;
constexpr float kRadians = 6.2831855f, kDegrees = 57.295776f, kSlowest_mPerS = 0.6944444f;

class Clearing : Match {
 public:
  Clearing(PesState& s, const Thinks& he, uint64_t teams, uint32_t me, uint64_t memory, const int32_t& over_the_line, uint8_t& how)
      : Match(s, teams, me >= 11 && me < 22), he_(he), me_(me), memory_(memory), over_the_line_(over_the_line), how_(how) {}

  bool May() {
    how_ = 0;
    body_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), me_);
    const float busy = float(At<int32_t>(body_ + kBodyBusyFrames));
    if (busy > FpsAsFloat() * kPes.busy_seconds) return false;
    motion_ = Body(me_);
    if (IsHeldByAPad()) return false;
    if (IsPlayer(me_) && At<Distances>(analysis_ + kAnalysisBallDistances).Squared(me_) > kPes.near_squared) return false;
    busy_ = int64_t(busy);
    const float ticks = float(busy_);
    place_ = &BallAt(busy_);
    const float at_x = place_->x;
    const Vec3 &from = At<Vec3>(motion_ + kMotionPlace), &step = At<Vec3>(motion_ + kMotionStep);
    if (SquareSum(at_x - (ticks * step.x + from.x), place_->z - (ticks * step.z + from.z)) > kPes.near_squared) return false;
    unknown_20_ = At<uint32_t>(body_ + kBodyUnknown20);
    if (IsMotionThatNeverClears(At<int8_t>(Clip(me_) + kClipKind))) return false;

    pitch_ = At<uint64_t>(Main() + kPitch);
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side_);
    from_ = from;
    way_ = At<int8_t>(team + kTeamWay);
    const uint64_t gifts = Gifts_();
    height_ = float(At<uint8_t>(gifts + kBodyGiftsHeight)) / 180.0f;
    const float back = place_->x * float(way_);
    if (!(back <= kPes.in_our_half)) return false;

    if (Field(kBoxLine) > AbsOf(place_->x) || AbsOf(place_->z) > Field(kBoxHalfWidth)) return OutsideTheBox(ticks);
    if (-back <= Field(kGoalAreaLine)) return ShortOfTheGoalArea(ticks);
    return Deep();
  }

 private:
  static constexpr uint64_t kHalfLength = 0x00, kGoalHalfWidth = 0x08, kGoalAreaLine = 0x10, kBoxLine = 0x18, kBoxHalfWidth = 0x1C;

  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

  float Field(uint64_t what) const { return At<float>(pitch_ + what); }
  static float AbsOf(float value) { return std::abs(value); }
  static float SquareSum(float x, float z) { return z * z + x * x; }
  const Vec3& BallAt(int64_t frames) { return At<Vec3>(Ask<uint64_t>(pes_fn_140A6CF70, ball_, frames)); }
  const Vec3& Ball() { return At<Vec3>(Ask<uint64_t>(pes_fn_140A57800, ball_)); }
  uint64_t Clip(uint32_t player) { return Ask<uint64_t>(pes_fn_140A48910, Main(), player); }
  uint64_t Gifts_() { return Ask<uint64_t>(pes_fn_14124DAD0, body_); }
  uint32_t Holder() { return Ask<uint32_t>(pes_fn_140A627E0, teams_, 0); }
  bool IsMine(uint32_t player) const { return IsPlayer(player) && int(player >= 11) == side_; }
  const Nearest& FirstOfTheirs(uint64_t list) const { return At<Distances>(analysis_ + list).of[side_ ^ 1][0]; }
  float Reach(int how, float height) { return Ask<float>(pes_fn_140A6D400, how, height); }
  uint32_t ThirdOfASecond() { return uint32_t(Fps()) / 3; }
  float Turn(float from, float to) { return std::abs(Ask<float>(pes_fn_14043A0A0, from, to)); }
  float BearingOf(float x, float z) {  // degrees from 0 to 360
    float bearing = Ask<float>(pes_fn_140A92D40, x, z);
    if (0 > bearing) bearing += kRadians;
    return bearing * kDegrees;
  }

  // A man at a pad who is doing one of two things is left to do them.
  bool IsHeldByAPad() {
    const uint64_t pads = Pads();
    if (!IsPlayer(me_)) return false;
    for (int nth = 0; nth < kPadsMenKept; ++nth) {
      if (At<uint32_t>(pads + kPadsMen + nth * kPadsManBytes) != me_) continue;
      if (!he_.order) return false;
      const int32_t does = At<int32_t>(motion_ + kMotionDoes);
      return does == 5 || does == 2;
    }
    return false;
  }

  // ---- the ball beyond the goal area's line

  // The first frame of the next second at which, running straight on, he is on the ball. 0 none.
  uint32_t Meets() {
    const uint32_t second = uint32_t(Fps());
    if (second <= 1) return 0;
    for (uint32_t frame = 1;;) {
      if (int32_t(frame) > over_the_line_) return 0;
      const float ahead = float(uint64_t(frame));
      const Vec3 &step = At<Vec3>(motion_ + kMotionStep), &from = At<Vec3>(motion_ + kMotionPlace);
      const float z = ahead * step.z + from.z, x = ahead * step.x + from.x;
      const Vec3& ball = BallAt(frame);
      if (kPes.meets > std::sqrt(SquareSum(x - ball.x, z - ball.z))) return frame;
      if (!(++frame < uint32_t(Fps()))) return 0;
    }
  }

  bool IsAtTheGoalLine() {
    if (!(Field(kGoalHalfWidth) > AbsOf(Ball().z))) return false;
    if (FpsAsFloat() * 0.5f <= float(busy_)) return false;
    const float half = Field(kHalfLength);
    return AbsOf(Ball().x) + kPes.post_slack > half;
  }

  bool CrossesSoon() {
    const double frames = double(over_the_line_);
    if (frames > double(int64_t(uint32_t(Fps()))) * kPes.crosses_seconds) return false;
    const int32_t frame = over_the_line_;
    if (frame >= 250) return false;
    const Vec3& ball = BallAt(uint32_t(frame));
    return Field(kHalfLength) - kPes.before_the_line <= AbsOf(ball.x);
  }

  bool Deep() {
    flag_ = false;
    const uint32_t meets = Meets();
    if (!IsAtTheGoalLine() && !CrossesSoon() && (meets == 0 || over_the_line_ <= int32_t(meets))) return false;

    events_ = At<uint64_t>(teams_ + kTeamsBallEvents);
    const uint32_t frame = At<uint32_t>(match_ + kMatchFrame);
    const uint32_t quarter = uint32_t(uint64_t(FpsAsFloat() * 0.25f + 0.5f));
    if (frame - At<uint32_t>(Event(0) + kEventFrame) < quarter && Ask<int32_t>(pes_fn_140A75BE0, motion_) >= 3) {
      const float course = Ask<float>(pes_fn_140458740, motion_, kSlowest_mPerS / FpsAsFloat());
      const float bearing = Ask<float>(pes_fn_140439F50, analysis_, me_);
      const float off = Turn(course, bearing);
      if (off > 80 && 120 > off) return false;
    }

    const bool in_box = At<uint8_t>(analysis_ + side_ + pes::keeper::kAnalysisBallInBox) != 0;
    if (in_box && !GoesForIt(meets)) return false;

    if (IsStrike(At<int32_t>(Event(0)))) {
      uint64_t name = 0;
      const uint64_t by = Ask<uint64_t>(pes_fn_140A3E900, events_, AddressOf(name));
      if (Ask<uint32_t>(pes_fn_140A62EA0, teams_, At<uint64_t>(by)) == he_.player) return false;
    }

    const Vec3& in_two = BallAt(uint32_t(Fps()) * 2);
    const Vec3& in_one = BallAt(uint32_t(Fps()));
    float radii = in_box ? 0.0f : 1.0f;  // metres to spare: none to speak of, or a metre
    if (Field(kGoalHalfWidth) > AbsOf(Ball().z) && FpsAsFloat() * 0.5f > float(busy_)) {
      const float half = Field(kHalfLength);
      if (AbsOf(Ball().x) + kPes.post_slack > half) radii = kPes.ball_radius;
    }
    const float inside_post = std::abs(Field(kGoalHalfWidth) - AbsOf(place_->z));
    if (kPes.post_slack > inside_post) radii = 2 * kPes.ball_radius;

    const float theirs = FirstOfTheirs(kAnalysisBallTimes).distance_squared;  // frames until he is there
    const float way = float(way_);
    // Not asked when GoesForIt took the ball off the last strike.
    if (!flag_ && Field(kHalfLength) - radii > -(way * in_two.x) && !(FpsAsFloat() * kPes.reach_seconds > theirs) && meets == 0) return false;
    if (-(way * in_two.x) > Field(kHalfLength) + kPes.low_over_line && in_two.y > kPes.high_over_line) return false;

    const uint32_t holder = Holder();
    if (IsMine(holder)) return MateHasIt(holder, meets);

    const float posts = Field(kGoalHalfWidth);
    if (AbsOf(in_two.z) <= posts) return true;
    if (AbsOf(in_one.z) <= posts + kPes.wide_of_post) return true;
    if (IsPlayer(holder)) {
      const uint64_t clip = Clip(holder);
      if (IsMotionThatBarsTheirRun(At<uint8_t>(clip + kClipKind), At<int16_t>(clip + kClipNumber))) return false;
    }
    if (kPes.soon_far <= theirs) return true;
    const Vec3& ball = BallAt(int64_t(theirs));
    const float ball_to_him = SquareSum(from_.x - ball.x, from_.z - ball.z), other = SquareSum(from_.x - in_one.x, from_.z - in_one.z);
    return (ball_to_him < other ? ball_to_him : other) <= kPes.near_both;
  }

  // Their first man is coming: is the ball still his to take? Sets how it is answered.
  bool GoesForIt(uint32_t meets) {
    const uint32_t holder = Holder();
    const float mine_way = Ask<float>(pes_fn_140A71540, analysis_, uint8_t(way_));
    const float turned = At<float>(motion_ + kMotionTurn);
    const Nearest& theirs = FirstOfTheirs(kAnalysisBallTimes);
    const bool has_time = At<uint8_t>(memory_ + kMemoryHasTime) != 0;
    const float soon = has_time && !IsPlayer(holder) ? float(uint64_t(At<uint32_t>(memory_ + kMemoryTime))) : theirs.distance_squared;
    if (soon >= kPes.soon_far) return false;
    if (has_time && At<uint32_t>(memory_ + kMemoryTime) < ThirdOfASecond()) return false;
    if (At<int32_t>(Event(0) + kEventBy) != side_) {
      const Vec3& ball = BallAt(int64_t(soon));
      if (AbsOf(ball.x) > Field(kHalfLength) + kPes.their_slack) return false;
      if (soon > float(over_the_line_)) return false;
    }
    if (IsMine(holder) && holder != he_.player) return true;

    if (kPes.facing_ball > Turn(turned, mine_way) && AbsOf(place_->x) > Field(kHalfLength) - kPes.at_the_line) {
      const Vec3& ball = BallAt(ThirdOfASecond());
      if (Reach(3, height_) > ball.y) {
        how_ = 1;
        return true;
      }
    }
    if (FpsAsFloat() * 0.5f <= soon) return false;
    if (Reach(2, height_) <= place_->y) return false;
    const Vec3& ball = BallAt(int64_t(soon));
    if (Reach(2, height_) <= ball.y) return false;
    if (At<int32_t>(Event(0)) != kPes.last_strike) return false;
    flag_ = true;
    return true;
  }

  // A mate (or he) has the ball beyond the goal area's line.
  bool MateHasIt(uint32_t holder, uint32_t meets) {
    const uint64_t his = Body(holder);
    const float facing = At<float>(his + kMotionTurn);
    const float way = Ask<float>(pes_fn_140A71540, analysis_, uint8_t(way_));
    const uint64_t time = uint64_t(Ask<float>(pes_fn_14044E020, analysis_ + kAnalysisBallTimes, holder));
    const int8_t kind = At<int8_t>(Clip(holder) + kClipKind);
    const float theirs = FirstOfTheirs(kAnalysisBallTimes).distance_squared;
    if (kPes.turned_to_goal > Turn(facing, way) && FpsAsFloat() * kPes.mate_seconds > theirs && !Ask<bool>(pes_fn_140A6E320, int64_t(kind))) return true;
    if (time < 250 && AbsOf(BallAt(int64_t(time)).x) > Field(kHalfLength)) return true;
    return meets != 0 && time > meets;
  }

  // ---- in the box, short of the goal area's line

  bool ShortOfTheGoalArea(float ticks) {
    const uint32_t holder = Holder();
    if (IsMine(holder)) {
      if (unknown_20_ != 21) return false;
    } else if (!IsPlayer(holder)) {
      const uint32_t whom = At<uint32_t>(analysis_ + kAnalysisForWhom);
      if (whom != he_.player && IsMine(whom) && FirstOfTheirs(kAnalysisBallDistances).distance_squared > kPes.far_of_theirs_squared) {
        const float theirs = FirstOfTheirs(kAnalysisBallTimes).distance_squared;
        if (theirs > float(uint64_t(uint32_t(Fps()) * uint32_t(kPes.mate_to_come_seconds)))) return false;
      }
    }
    if (Field(kBoxLine) + kPes.deep_from > AbsOf(place_->x) || AbsOf(place_->z) > Field(kBoxHalfWidth) - kPes.deep_inside) return StillShort(ticks);

    const Nearest& first = FirstOfTheirs(kAnalysisBallTimes);
    const uint32_t them = first.player;
    float theirs = first.distance_squared;
    if (IsPlayer(them)) {
      const uint64_t clip = Clip(them);
      const uint16_t to = At<uint16_t>(clip + kClipTo);
      const int8_t kind = At<int8_t>(clip + kClipKind);
      if (to != 0 && Ask<bool>(pes_fn_140A6E050, int32_t(kind))) {
        const uint16_t from = At<uint16_t>(clip + kClipFrom);
        if (to > from) theirs = float(int32_t(to) - int32_t(from));
      } else if (At<uint8_t>(memory_ + kMemoryHasTime) != 0) {
        theirs = float(uint64_t(At<uint32_t>(memory_ + kMemoryTime)));
      }
    }
    const float soonest = FpsAsFloat() * kPes.no_time;
    if (soonest > theirs) return false;
    if (theirs > FpsAsFloat() * kPes.some_time) {
      const uint64_t his = Body(them);
      const Vec3 &step = At<Vec3>(his + kMotionStep), &from = At<Vec3>(his + kMotionPlace);
      const float x = ticks * step.x + from.x, z = ticks * step.z + from.z;
      if (At<uint8_t>(analysis_ + side_ + pes::keeper::kAnalysisBallInBox) != 0) return false;
      const Vec3& heads = At<Vec3>(Ask<uint64_t>(pes_fn_140A76240, motion_));
      if (SquareSum(heads.x - x, heads.z - z) > kPes.turn_room_squared) return false;
    }
    const Vec3& ball = BallAt(int64_t(soonest));
    if (ball.y > Reach(4, height_)) {
      if (At<uint8_t>(analysis_ + side_ + pes::keeper::kAnalysisBallInBox) != 0) return false;
      how_ = 0;
    }
    if (SquareSum(from_.x - ball.x, from_.z - ball.z) > kPes.there_squared) return false;
    float bearing = 0;
    if (ball.z != from_.z || ball.x != from_.x) bearing = BearingOf(ball.x - from_.x, ball.z - from_.z);
    const float away = std::sqrt(SquareSum(from_.x - ball.x, from_.z - ball.z));
    if (Ask<bool>(pes_fn_140A4F890, teams_, AddressOf(from_), bearing, away, 0.5f, side_ ^ 1)) return false;

    alignas(16) uint8_t found[0x70] = {}, asked[0x150] = {}, from_way[0x160] = {};
    Ask(pes_fn_1406B3C50, AddressOf(found[0]));
    Ask(pes_fn_140581B70, AddressOf(asked[0]));
    Ask(pes_fn_140581B00, AddressOf(from_way[0]));
    const Vec3& now = Ball();
    float towards = 0;
    if (now.z != from_.z || now.x != from_.x) towards = BearingOf(now.x - from_.x, now.z - from_.z);
    Write(asked, 0xC0, AddressOf(from_way[0]));
    Write(from_way, 0x00, towards);
    Write(from_way, 0x08, 1.0f);
    Write(from_way, 0x14, uint32_t(255));
    Write(asked, 0xB8, uint32_t(8));
    Write(asked, 0xD4, uint32_t(21));
    const uint64_t ball_object = At<uint64_t>(Main() + kMainBall);
    const uint64_t motions = At<uint64_t>(AddressOf(he_) + 0x40);
    if (!Ask<bool>(pes_fn_1406B4580, motions, 8, ball_object, AddressOf(asked[0]), AddressOf(found[0]))) return false;
    const float second = FpsAsFloat();
    int32_t needs;
    std::memcpy(&needs, found + 4, sizeof(needs));
    if (float(needs) + second * kPes.clear_time > theirs) return false;
    how_ = 1;
    if (ball.y > kPes.low_ball) how_ = 0;
    return true;
  }

  template <typename Value>
  static void Write(uint8_t* record, size_t at, const Value& value) {
    std::memcpy(record + at, &value, sizeof(value));
  }

  // The ball still short: only a keeper already running goes, and only with them not far off.
  bool StillShort(float ticks) {
    const float theirs = FirstOfTheirs(kAnalysisBallTimes).distance_squared;
    if (ticks > theirs) return false;
    if (theirs > FpsAsFloat() * kPes.nobody_seconds) return false;
    return !(kPes.running_kmh > Ask<float>(pes_fn_140477130, motion_));
  }

  // ---- outside the box

  bool OutsideTheBox(float ticks) {
    if (IsMine(Holder())) return false;
    const Nearest& first = FirstOfTheirs(kAnalysisBallTimes);
    const uint32_t them = first.player;
    if (!IsPlayer(them)) return false;
    const float theirs = first.distance_squared;
    const Vec3& ball = BallAt(busy_);
    const uint64_t his = Body(them);
    const Vec3 &step = At<Vec3>(his + kMotionStep), &from = At<Vec3>(his + kMotionPlace);
    const float apart = SquareSum(ball.x - (ticks * step.x + from.x), ball.z - (ticks * step.z + from.z));
    const bool close = !(kPes.free_way_squared <= apart);
    if (!close) {
      if (apart > kPes.out_of_reach_squared) return false;
      if (ticks > FpsAsFloat() * kPes.keeper_seconds + theirs) return false;
      if (ticks > theirs) how_ = 1;
      if (theirs > FpsAsFloat() * kPes.latest_seconds) return false;
    }
    Ask(pes_fn_140A489D0, Main(), side_);
    if (Ask<uint32_t>(pes_fn_140A62D90, teams_, he_.player, 0) == 33185 && !close && theirs > FpsAsFloat() * kPes.ordered_seconds) return false;
    const uint32_t room = Ask<uint32_t>(pes_fn_140A4D350, ball_, Ask<uint64_t>(pes_fn_140A76240, motion_));
    if (unknown_20_ != 21 && room > uint32_t(Fps()) * 2u / 3) return false;
    if (close) {
      const Vec3& soon = BallAt(ThirdOfASecond());
      if (Reach(3, height_) > soon.y) how_ = 1;
    }
    return true;
  }

  const Thinks& he_;
  const uint32_t me_;
  const uint64_t memory_;
  const int32_t& over_the_line_;
  uint8_t& how_;
  uint64_t body_ = 0, motion_ = 0, pitch_ = 0, events_ = 0;
  int64_t busy_ = 0;  // frames
  const Vec3* place_ = nullptr;  // the ball when he is free
  Vec3 from_{};                  // where he is
  float height_ = 0;             // his, against 180 cm
  uint32_t unknown_20_ = 0;
  int8_t way_ = 0;               // along x, our attack
  bool flag_ = false;
};

// (what he knows, his memory, the frame the ball is over a line, how he would: written)
void MayHeClear(PesState& s) {
  const Thinks& he = At<Thinks>(s.gpr[1]);
  const uint64_t memory = s.gpr[2], teams = At<uint64_t>(s.gpr[1] + 0x38);
  const int32_t& over_the_line = At<int32_t>(s.gpr[8]);
  uint8_t& how = At<uint8_t>(s.gpr[9]);
  const uint64_t stack = s.gpr[4];
  s.gpr[4] = stack - kFrame;
  const bool may = Clearing(s, he, teams, he.player, memory, over_the_line, how).May();
  s.gpr[4] = stack;
  s.gpr[0] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(140585020, MayHeClear, 1, {s.gpr[9], 1})
