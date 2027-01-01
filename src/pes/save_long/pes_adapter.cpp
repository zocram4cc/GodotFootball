// Between PES's match and rules.hpp: 0x14058F600 (the goalkeeper's think, its record, its memory), one of the questions of src/pes/keeper_save.
// The answer: can he block the strike of an opponent now.
#include <cmath>
#include <cstdint>

#include "../defence_match.hpp"
#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                              \
  X(140A48910) X(140A489F0) X(14124DAD0) X(1406B4C10) X(140456EA0) X(14043B8B0) X(140439FE0) X(14043A0A0) X(140A627E0) X(140A3E190)   \
  X(140A48A10) X(140A57650) X(141E532E0) X(141E532D0) X(140A6CF70) X(140439EF0) X(140A57450) X(14046F230) X(140A6E450) X(140458740)   \
  X(140A6D400) X(140A48A30) X(140A71480) X(140587E70) X(140439E50) X(140A92D40) X(140470D60) X(140A92C80) X(140477130) X(14043A020)   \
  X(14057D930) X(14058CF90)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::save_long;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RSP = 4, R8 = 8 };

constexpr uint64_t kMain = 0x1436F3DC8;
constexpr uint64_t kBallTimes = 0x24840, kBallDistances = 0x2470C, kDistancesToMen = 0x22E4C, kManBytes = 200, kNextMan = 0x2483C, kWayToHim = 0x247D4,
                   kBallInBox = 0x251FA;
constexpr uint64_t kAction = 1, kFlags = 8, kKind = 0x18, kFrame = 0x1A, kTouch = 0x1C, kOtherFrame = 0x22, kSlideKind = 0x34, kBodyFacing = 0x124;  // his body
constexpr uint64_t kFacing = 0x554, kPlace = 0x55C, kSpeed = 0x574, kMotionKind = 0x5D0, kStrikeWay = 0x5E4;                                            // a motion
constexpr uint64_t kRolls = 0x1329, kRollFrame = 0x132C, kAskedAt = 0x1358, kAskedMan = 0x135C, kAskedAnswer = 0x1360, kAskedPlace = 0x1364,
                   kAskedByte = 0x1370, kAskedDirection = 0x1371;  // the keeper's memory
constexpr float kDegrees = 57.2957763671875f, kTurn_rad = 6.2831854820251465f;

struct Entry {  // one of the soonest at the ball
  int32_t man;
  float time;
};

int SideOfMan(int man) { return man >= 11 ? 1 : 0; }

class Block {
 public:
  Block(PesState& s, uint64_t he, uint64_t memory) : s_(s), he_(he), memory_(memory) {}

  bool Can() {
    const Numbers& n = kNumbers;
    teams_ = At<uint64_t>(he_ + 0x38);
    me_ = At<int32_t>(he_ + 4);
    side_ = me_ >= 11 && me_ < 22 ? 1 : 0;
    block_ = At<uint64_t>(teams_ + 0x18);
    body_ = Body(me_);
    const uint64_t info = Call<uint64_t>(s_, pes_fn_140A489F0, Main(), At<int32_t>(he_ + 4));
    gift_ = At<uint8_t>(Call<uint64_t>(s_, pes_fn_14124DAD0, info) + 0x16);
    share_ = GiftShare(gift_);
    if (!Call<bool>(s_, pes_fn_1406B4C10, At<uint64_t>(he_ + 0x40), 61)) return false;
    if (AMateHasIt()) return false;
    if (!ChooseHim()) return false;
    his_body_ = Body(him_);
    his_motion_ = Motion(him_);
    if (his_body_ == 0) return false;
    if (!AmInTheWay()) return false;
    return AmThereInTime() && AmInTheRightPlace() && CloseEnough() && AskedThisFrame();
  }

 private:
  uint64_t Main() const { return At<uint64_t>(kMain); }
  uint64_t Body(int man) { return Call<uint64_t>(s_, pes_fn_140A48910, Main(), man); }
  uint64_t Motion(int man) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }
  uint64_t BallAt(int frame) { return Call<uint64_t>(s_, pes_fn_140A6CF70, ball_, frame); }
  uint32_t WholeRate() { return Call<uint32_t>(s_, pes_fn_141E532E0); }
  float Rate() { return Call<float>(s_, pes_fn_141E532D0); }
  float BearingOf(const Vec3& from, const Vec3& to) { return Call<float>(s_, pes_fn_140439EF0, AddressOf(from), AddressOf(to)); }
  float Between(float a, float b) { return std::abs(Call<float>(s_, pes_fn_14043A0A0, a, b)); }
  float ManToMan(int from, int to) { return Call<float>(s_, pes_fn_140439FE0, block_, from, to); }
  const Distances& ToBall() const { return At<Distances>(block_ + kBallDistances); }
  float ToBallOf(int man) const { return std::sqrt(ToBall().of[SideOfMan(man)][ToBall().rank[man]].distance_squared); }
  float MineTo(int man) const {
    const Distances& mine = At<Distances>(block_ + kDistancesToMen + kManBytes * (uint32_t(me_) < 22 ? me_ : 0));
    return std::sqrt(mine.of[SideOfMan(man)][mine.rank[man]].distance_squared);
  }
  const Entry& Soonest(int side, int place) const { return At<Entry>(block_ + kBallTimes + 8 * (11 * side + place)); }

  // One of my side's three soonest is at a touch that makes this his ball, or he stands between me and the man I would block.
  bool AMateHasIt() {
    const Numbers& n = kNumbers;
    for (int place = 0; place < n.mates_asked; ++place) {
      const int mate = Soonest(side_, place).man;
      if (uint32_t(mate) > 21 || mate == me_) continue;
      const uint64_t body = Body(mate);
      if (uint8_t(At<uint8_t>(body + kAction) - n.touch_actions_from) >= n.touch_actions) continue;
      if (!TouchStillToCome(At<uint16_t>(body + kFrame), At<uint16_t>(body + kTouch))) continue;
      int32_t side = side_;
      const int other = Call<int32_t>(s_, pes_fn_140456EA0, AddressOf(side));
      const int their_side = other < 2 ? other : 0;
      const int theirs = Soonest(their_side, 0).man;
      if (uint32_t(theirs) > 21) continue;
      const float apart = Call<float>(s_, pes_fn_14043B8B0, block_, theirs, mate);
      const float their_time = Soonest(their_side, 0).time, mate_time = Soonest(side_, place).time;
      const float mate_to_ball = ToBallOf(mate), theirs_to_ball = ToBallOf(theirs);
      if (MateIsNearerAndSooner(mate_to_ball, theirs_to_ball, their_time, mate_time)) return true;
      const float to_mate = MineTo(mate);
      if (!(n.mate_marks_m > apart)) continue;
      if (theirs_to_ball > mate_to_ball) return true;
      if (!ManIsBehindMate(to_mate, MineTo(theirs))) continue;
      const float way_to_theirs = ManToMan(me_, theirs);
      const float way_to_mate = ManToMan(me_, mate);
      if (SameLine(Between(way_to_mate, way_to_theirs))) return true;
    }
    return false;
  }

  // The man I would block: who has the ball; if nobody, who it is meant for if he is theirs, else their soonest.
  bool ChooseHim() {
    const int32_t holder = Call<int32_t>(s_, pes_fn_140A627E0, teams_, 0);
    next_ = At<int32_t>(At<uint64_t>(teams_ + 0x18) + kNextMan);
    holder_ = holder;
    him_ = holder;
    if (uint32_t(holder) > 21) {
      const uint64_t event = Call<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(teams_ + 0xE0), 0);
      bool mine_meant = false;
      if (At<int32_t>(event) != 5) {
        him_ = next_;
        mine_meant = uint32_t(next_) <= 21 && side_ == SideOfMan(next_);
      }
      if (mine_meant || uint32_t(him_) > 21) him_ = Soonest(side_ == 0 ? 1 : 0, 0).man;
    }
    return uint32_t(him_) <= 21;
  }

  // His strike: when it comes, and whether I stand in its way.
  bool AmInTheWay() {
    const Numbers& n = kNumbers;
    now_ = At<uint16_t>(his_body_ + kFrame);
    touch_ = At<uint16_t>(his_body_ + kTouch);
    until_ = uint16_t(touch_ - now_);
    ball_ = At<uint64_t>(Main() + 0x40);
    my_motion_ = Motion(At<int32_t>(he_ + 4));
    action_ = At<int8_t>(his_body_ + kAction);
    if (action_ == n.loose_action) {
      // PES also reads the same bit of a second flag word here, into a byte nothing reads on this path.
      loose_ = (At<uint32_t>(his_body_ + kFlags) >> n.loose_flag_bit) & 1;
      return NotTooLate();
    }
    if (side_ != SideOfMan(him_)) {
      if (action_ == n.kick_action) {
        if (touch_ != 0 && now_ < touch_) return StandsBeforeHisStrike(false);
      } else if (action_ == n.run_up_action) {
        if (touch_ != 0) {
          if (now_ < touch_) return StandsBeforeHisStrike(false);
        } else if (Call<float>(s_, pes_fn_140A57650, ball_, 0) > n.ball_moves) {
          now_ = 0;
          touch_ = uint16_t(WholeRate() / uint32_t(n.strike_delay_divisor));
          until_ = touch_;
          return StandsBeforeHisStrike(false);
        }
      } else if (action_ == n.aimed_action) {
        if (touch_ != 0 && now_ < touch_) return StandsBeforeHisStrike(true);
      }
    }
    return OtherThanAStrike();
  }

  bool NotTooLate() {
    return !(now_ > touch_);
  }

  bool StandsBeforeHisStrike(bool aimed) {
    const Numbers& n = kNumbers;
    const uint64_t spot = BallAt(until_);
    const Vec3& mine = At<Vec3>(my_motion_ + kPlace);
    const float squared = SquaredFrom(At<Vec3>(spot), mine);
    const uint64_t motion = Motion(him_);
    const float to_me = BearingOf(At<Vec3>(spot), mine);
    float his_way = At<float>(Body(him_) + kBodyFacing);
    Reaches reach{n.near_m, n.middle_m, 0.f};
    if (At<int32_t>(my_motion_ + kMotionKind) == n.motion_of_kind) reach.near = n.near_of_kind_m;
    if (action_ == n.run_up_action) {
      reach = {n.run_up_near_m, n.run_up_middle_m, n.run_up_any_m};
      if (At<uint16_t>(his_body_ + kTouch) > 0) {
        const uint32_t rate = WholeRate();
        if (!(uint32_t(until_) * 10 > rate)) his_way = At<float>(motion + kStrikeWay);
      }
    } else if (aimed) {
      reach = {n.near_m, n.middle_m, 0.f};
      his_way = BearingOf(At<Vec3>(motion + kPlace), At<Vec3>(spot));
    }
    if (!InTheWayOfHisStrike(reach, squared, Between(to_me, his_way))) return false;
    in_line_ = 1;
    return !(now_ > touch_);
  }

  // No strike of his is coming: a slide, or a ball he let go that rolls at me.
  bool OtherThanAStrike() {
    const Numbers& n = kNumbers;
    if (At<uint8_t>(his_body_ + kAction) == n.slide_action) {
      if (uint16_t(At<uint16_t>(his_body_ + kSlideKind) - n.slide_kind_first) >= n.slide_kinds) return false;
      loose_ = true;
      return NotTooLate();
    }
    if (uint32_t(holder_) <= 21 || At<uint8_t>(memory_ + kRolls) == 0) return false;
    if (side_ == SideOfMan(him_)) return false;
    if (uint32_t(next_) <= 21 && side_ == SideOfMan(next_)) return false;
    if (At<uint8_t>(block_ + kBallInBox + side_) == 0) return false;
    const uint64_t spot = BallAt(At<int32_t>(memory_ + kRollFrame));
    const Vec3& mine = At<Vec3>(my_motion_ + kPlace);
    const float squared = SquaredFrom(mine, At<Vec3>(spot));
    Motion(him_);
    const float to_me = BearingOf(At<Vec3>(spot), mine);
    Vec3 step;
    const uint64_t moves = Call<uint64_t>(s_, pes_fn_140A57450, ball_, AddressOf(step), 0);
    float rolls = 0;
    const float off = Between(to_me, At<float>(Call<uint64_t>(s_, pes_fn_14046F230, moves, AddressOf(rolls))));
    if (!NearTheRollingBall(squared, off)) return false;
    const uint32_t soon = WholeRate() >> 2;
    if (At<uint32_t>(memory_ + kRollFrame) > soon) return false;
    if (!(n.roll_deg > off)) return false;
    until_ = At<uint16_t>(memory_ + kRollFrame);
    rolling_ = true;
    in_line_ = 1;
    return true;
  }

  static float SquaredFrom(const Vec3& a, const Vec3& b) {
    const float z = a.z - b.z, x = a.x - b.x;
    return z * z + x * x;
  }

  // The ball at his strike is at his man, and the strike is neither too far off nor too soon for my dive.
  bool AmThereInTime() {
    const Numbers& n = kNumbers;
    strike_ = until_;
    const Vec3& ball = At<Vec3>(BallAt(strike_));
    const float frames = float(strike_);
    const float x = frames * At<float>(his_motion_ + kSpeed) + At<float>(his_motion_ + kPlace);
    const float z = frames * At<float>(his_motion_ + kSpeed + 8) + At<float>(his_motion_ + kPlace + 8);
    const float dx = ball.x - x, dz = ball.z - z;
    if (std::sqrt(dz * dz + dx * dx) > n.he_reaches_m && !rolling_) return false;

    const int me = At<int32_t>(he_ + 4);
    const float far = FarShare(std::sqrt(uint32_t(me) > 21 ? 0.f : ToBall().of[SideOfMan(me)][ToBall().rank[me]].distance_squared));
    float wait = Frames(Rate(), n.wait_s);
    const float off = Frames(Rate(), n.far_off_s);
    wait -= off * far;
    const float least = Frames(Rate(), n.least_s);
    if (Call<bool>(s_, pes_fn_140A6E450, int(At<int8_t>(body_ + kAction)))) {
      const uint16_t other = At<uint16_t>(body_ + kOtherFrame), frame = At<uint16_t>(body_ + kFrame), kind = At<uint16_t>(body_ + kKind);
      if (kind == n.old_kind || uint32_t(kind - n.new_kinds_from) <= uint32_t(n.new_kinds_early - 1)) {
        wait += Frames(Rate(), n.handling_more_s);
        if (frame < other && Frames(Rate(), n.handling_early_s) > frames) return false;
      }
    } else if (At<int32_t>(my_motion_ + kMotionKind) == n.motion_of_kind) {
      const float per_frame = n.kind_heading_mps / Rate();
      const float heading = Call<float>(s_, pes_fn_140458740, my_motion_, per_frame);
      const float to_ball = BearingOf(At<Vec3>(my_motion_ + kPlace), ball);
      if (n.kind_toward_deg > Between(heading, to_ball)) wait = Frames(Rate(), n.kind_wait_s);
    }
    const uint32_t rate = WholeRate();
    wait *= share_;
    if (StrikeTooFarOff(rate, least, wait, strike_)) return false;
    return !StrikeAtOnce(least, strike_) || rolling_ || in_line_ != 0;
  }

  // Low enough, inside my own box, close to the line from the ball to my goal, and facing him.
  bool AmInTheRightPlace() {
    const Numbers& n = kNumbers;
    spot_ = BallAt(strike_);
    const Vec3& ball = At<Vec3>(spot_);
    const uint64_t info = Call<uint64_t>(s_, pes_fn_140A489F0, Main(), At<int32_t>(he_ + 4));
    const float gift = float(At<uint8_t>(Call<uint64_t>(s_, pes_fn_14124DAD0, info) + 0x31));
    const float height = Call<float>(s_, pes_fn_140A6D400, n.height_question, gift * n.height_share * n.height_scale / n.height_half_turn);
    if (ball.y > height) return false;

    const int8_t direction = At<int8_t>(Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side_) + 0x254);
    const uint8_t was_in_line = in_line_;
    in_line_ = uint8_t(direction);
    uint32_t ahead = WholeRate() >> 3;
    const uint64_t field = At<uint64_t>(Main() + 0x2AA8);
    const float my_x = (float(ahead) * At<float>(my_motion_ + kSpeed) + At<float>(my_motion_ + kPlace)) * float(int32_t(direction));
    if (my_x > -At<float>(field + 0x18) - n.inside_box_m) return false;
    ahead = WholeRate() >> 3;
    const uint64_t field_again = At<uint64_t>(Main() + 0x2AA8);
    const float my_z = std::abs(float(ahead) * At<float>(my_motion_ + kSpeed + 8) + At<float>(my_motion_ + kPlace + 8));
    if (my_z > At<float>(field_again + 0x1C) - n.inside_box_m) return false;
    if (was_in_line == 0) {
      const float his = Call<float>(s_, pes_fn_140A71480, block_, uint8_t(direction));
      if (Call<float>(s_, pes_fn_140587E70, block_, uint8_t(direction), At<int32_t>(he_ + 4)) > his) return false;
    }

    const uint64_t pitch = At<uint64_t>(Main() + 0x2AA8);
    const float towards = float(-int32_t(direction));
    const Vec3 goal{towards * At<float>(pitch), 0.f, 0.f};
    Call(s_, pes_fn_140439E50, AddressOf(ball_from_goal_), AddressOf(goal), spot_);
    const Vec3& mine = At<Vec3>(my_motion_ + kPlace);
    const Vec3& speed = At<Vec3>(my_motion_ + kSpeed);
    const float lead = float(uint32_t(touch_) - uint32_t(now_));
    const Vec3 then{lead * speed.x + mine.x, lead * speed.y + mine.y, lead * speed.z + mine.z};
    float way = 0;
    Call(s_, pes_fn_140439E50, AddressOf(way), AddressOf(goal), AddressOf(then));
    Call(s_, pes_fn_140439E50, AddressOf(way), AddressOf(goal), AddressOf(mine));

    const uint64_t pitch_again = At<uint64_t>(Main() + 0x2AA8);
    const float goal_x = towards * At<float>(pitch_again);
    const float post = (At<float>(pitch_again + 8) + n.post_widened_m) * towards;
    const float first_post = BearingToPoint(goal_x, post, ball);
    const float second_post = BearingToPoint(goal_x, post * -1.f, ball);
    Call(s_, pes_fn_140439E50, AddressOf(way), spot_, AddressOf(mine));
    const float half = Between(first_post, second_post) * n.cone_share;
    const float cone = n.cone_least_deg > half ? n.cone_least_deg : half;
    float back = 0;
    const float to_goal = At<float>(Call<uint64_t>(s_, pes_fn_140470D60, AddressOf(ball_from_goal_), AddressOf(back), 180.f));
    const float off_line = std::abs(WrapOnce(way - to_goal));
    const float apart = std::sqrt(SquaredFrom(ball, mine));
    const float centre = BearingToPoint(goal_x, 0.f, ball);
    const float to_me = BearingOf(ball, mine);
    const float off_centre = Between(centre, to_me);
    off_side_m_ = std::abs(Call<float>(s_, pes_fn_140A92C80, off_centre, apart));
    if (off_side_m_ > n.off_ball_line_m) return false;

    const float distance = std::sqrt(SquaredFrom(ball, mine));
    if (WellInTheCone(cone, off_line) && n.still_kmh > Call<float>(s_, pes_fn_140477130, my_motion_)) {
      if (distance > n.still_far_m) return false;
    } else if (distance > n.far_m) {
      return false;
    }
    if (ball.y > n.high_ball_m && distance > n.still_far_m) return false;

    const float way_to_him = ManToMan(At<int32_t>(he_ + 4), him_);
    return !(Call<float>(s_, pes_fn_14043A020, way_to_him, my_motion_ + kFacing) > n.facing_him_deg);
  }

  // From the ball to a place on my goal line: 0..360.
  float BearingToPoint(float x, float z, const Vec3& ball) {
    if (z == ball.z && x == ball.x) return 0.f;
    const float dz = z - ball.z;
    float radians = Call<float>(s_, pes_fn_140A92D40, x - ball.x, dz);
    if (0.f > radians) radians += kTurn_rad;
    return radians * kDegrees;
  }

  // Running as I do now, I am close enough to the ball when he strikes it.
  bool CloseEnough() {
    const Numbers& n = kNumbers;
    const float frames = float(strike_);
    const float x = frames * At<float>(my_motion_ + kSpeed) + At<float>(my_motion_ + kPlace);
    const float z = frames * At<float>(my_motion_ + kSpeed + 8) + At<float>(my_motion_ + kPlace + 8);
    const Vec3& ball = At<Vec3>(BallAt(strike_));
    const float dz = z - ball.z, dx = x - ball.x;
    const float miss = std::sqrt(dz * dz + dx * dx);
    float reach = n.reach_m;
    if (loose_) {
      const uint64_t clock = At<uint64_t>(Main() + 0x270);
      if (HoldsBackThisFrame(At<uint32_t>(clock + 0x1198), gift_)) return false;
      reach = ReachAtALooseBall(share_);
    } else {
      if (Call<float>(s_, pes_fn_140477130, my_motion_) > n.running_kmh) {
        float way = At<float>(block_ + kWayToHim + 4 * At<int32_t>(he_ + 4)) + 180.f;
        if (0.f > way)
          way += 360.f;
        else if (!(way < 360.f))
          way += -360.f;
        const float per_frame = n.kind_heading_mps / Rate();
        const float heading = Call<float>(s_, pes_fn_140458740, my_motion_, per_frame);
        if (n.running_toward_deg > Between(way, heading))
          reach = At<int32_t>(my_motion_ + kMotionKind) == n.motion_of_kind ? n.running_kind_reach_m : n.running_reach_m;
        if (Call<float>(s_, pes_fn_14057D930, block_, in_line_, At<int32_t>(he_ + 4)) > n.crowd_over && off_side_m_ > n.crowd_off_line_m)
          reach = n.crowd_reach_m;
      }
      if (Call<bool>(s_, pes_fn_140A6E450, int(At<int8_t>(Body(At<int32_t>(he_ + 4)) + kAction)))) reach = n.handling_reach_m;
      const uint16_t kind = At<uint16_t>(body_ + kKind);
      if (kind == n.old_kind || uint32_t(kind - n.new_kinds_from) <= uint32_t(n.new_kinds_late - 1)) reach = n.new_kind_reach_m;
    }
    return !(miss > reach);
  }

  // PES's last word, asked once a frame and kept in the keeper's memory.
  bool AskedThisFrame() {
    const uint64_t clock = At<uint64_t>(Main() + 0x270);
    Vec3 place{0.f, 0.f, 0.f};
    int32_t man = -1;
    if (At<uint32_t>(memory_ + kAskedAt) != At<uint32_t>(clock + 0x1198)) {
      const uint8_t answer = Call<uint8_t>(s_, pes_fn_14058CF90, AddressOf(man), he_, AddressOf(place), AddressOf(ball_from_goal_), AddressOf(in_line_));
      At<uint8_t>(memory_ + kAskedAnswer) = answer;
      At<uint32_t>(memory_ + kAskedAt) = At<uint32_t>(clock + 0x1198);
      At<int32_t>(memory_ + kAskedMan) = man;
      At<Vec3>(memory_ + kAskedPlace) = place;
      At<uint8_t>(memory_ + kAskedByte) = At<uint8_t>(AddressOf(ball_from_goal_));
      At<uint8_t>(memory_ + kAskedDirection) = in_line_;
    }
    return At<uint8_t>(memory_ + kAskedAnswer) != 0;
  }

  PesState& s_;
  const uint64_t he_, memory_;
  uint64_t teams_ = 0, block_ = 0, body_ = 0, his_body_ = 0, his_motion_ = 0, my_motion_ = 0, ball_ = 0, spot_ = 0;
  int me_ = 0, side_ = 0, him_ = 0, holder_ = 0, next_ = 0, action_ = 0;
  uint16_t now_ = 0, touch_ = 0, until_ = 0, strike_ = 0;
  uint8_t gift_ = 0, in_line_ = 0;
  bool loose_ = false, rolling_ = false;
  float share_ = 0, off_side_m_ = 0, ball_from_goal_ = 0;
};

// (he, record (unused), memory) -> al
void CanBlock(PesState& s) {
  constexpr uint64_t kBelow = 0x188;  // five registers and 0x160 bytes
  const uint64_t he = s.gpr[RCX], memory = s.gpr[R8];
  s.gpr[RSP] -= kBelow;
  const bool can = Block(s, he, memory).Can();
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = can;
}

}  // namespace

PES_REPLACE_ANSWERS(14058F600, CanBlock, 1, {s.gpr[R8] + kAskedAt, kAskedDirection + 1 - kAskedAt})
