// Between PES's match and passes.hpp: which mates the man on the ball sees (0x142117C30) and how open a pass to each is (0x1421174F0 with
// 0x142118700).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>

#include "../angles.hpp"
#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "passes.hpp"

#define PES_FUNCTIONS(X)                                                                                                                          \
  X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(14124DAD0) X(140A714E0) X(140A638C0) X(140A3C8F0) X(140A6CF70) X(140A57650) X(140A57720)    \
  X(140A8F860) X(140A8F890) X(140A8F7C0) X(140474C40) X(14046F230) X(14043A0A0) X(140A58320) X(140477130) X(140A63950) X(140A79640) X(140A53DF0)    \
  X(140A91120) X(140A6E450) X(140A6E110) X(140A6E5E0) X(140A6C6D0) X(140A92D40) X(140A92C80) X(140A4DDC0) X(141E532D0) X(141E532E0) \
  X(1404583B0) X(140470D60)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::carrier_passes;
using pes::AngleBetween;
using pes::At;
using pes::Call;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kTeamHeading = 0x250, kMotionPosition = 0x55C, kMotionSpeed = 0x574, kMotionAction = 0x5D0;
constexpr uint64_t kMatchPlay = 0x116C, kMatchRestart = 0x1554, kMatchPlays = 0x1748;  // the last: a byte for each man, is he on the pitch
constexpr uint64_t kInfoAction = 0x01, kInfoFlags = 0x08, kInfoActionFrame = 0x1A, kInfoTouchFrame = 0x1C;
constexpr uint64_t kGiftLowPass = 0x1B;
constexpr int kOneTouchPass = 12;
constexpr uint64_t kBallMeetingPlace = 0x27FC;  // of the man who has it; its y is below 0 if there is none
constexpr uint64_t kFieldHalfLength = 0x00, kFieldHalfWidth = 0x04, kFieldBoxLine = 0x18;
constexpr float kTurn = 360, kHalfTurn = 180;

float Wrapped(float angle) { return angle < 0 ? angle + kTurn : angle >= kTurn ? angle - kTurn : angle; }
Vec3 Ahead(const Vec3& at, const Vec3& speed, float frames) { return {frames * speed.x + at.x, frames * speed.y + at.y, frames * speed.z + at.z}; }
float FlatLength(float x, float z) { return std::sqrt(z * z + x * x); }

class Seeing {
 public:
  Seeing(PesState& s, uint64_t teams, const Himself& he, const Senses& senses) : s_(s), teams_(teams), he_(he), senses_(senses) {}

  // Every mate, or only one: can he get it, and what of a pass to him.
  void AllMates(Passes& passes, uint32_t views, uint32_t only) {
    constexpr uint32_t kToFeet = 2, kIntoSpace = 4;
    if (!IsPlayer(he_.player)) return;
    const auto& n = n_.receivers;
    passes.offside_frames = uint32_t(int64_t(float(Rate()) * n.offside_ahead_s));
    passes.offside_line = OffsideLine(passes.offside_frames);
    passes.kick_frames = FramesToTheKick();
    for (int nth = 0; nth < kTeamSize; ++nth) {
      const uint32_t mate = uint32_t(he_.side * kTeamSize + nth);
      if (IsPlayer(only) && only != mate) continue;
      passes.mate[nth] = StateOf(mate, passes);
      PassTo &to_feet = passes.to_feet[nth], &into_space = passes.into_space[nth];
      if (passes.mate[nth] != kCanGetIt) {
        to_feet.openness = into_space.openness = 0;
        to_feet.room = into_space.room = 0;
        continue;
      }
      const uint64_t motion = Motion(mate);
      if (views & kToFeet) {
        Clear(to_feet);
        const float frames = float(int64_t(RateF() * n_.kick.at_least_s + kRound));
        Look(to_feet, Ahead(At<Vec3>(motion + kMotionPosition), At<Vec3>(motion + kMotionSpeed), frames), passes.kick_frames, false);
        ++passes.with_openness[to_feet.openness];
        ++passes.with_way[to_feet.way];
        ++passes.with_way[to_feet.side];
      }
      if (views & kIntoSpace) {
        Clear(into_space);
        Look(into_space, SpaceAheadOf(mate, motion), passes.kick_frames, true);
      }
    }
  }

  // One pass to one place.
  void Look(PassTo& pass, const Vec3& to, uint32_t kick_frames, bool into_space) {
    const auto& n = n_.lane;
    const Vec3 place = to;
    pass.to = place;
    pass.distance = Distance(senses_.ball, place);
    pass.direction = Bearing(senses_.ball, place);
    pass.from_attack = AngleBetween(At<float>(Team() + kTeamHeading), pass.direction);
    pass.way = WayOf(pass.from_attack);
    pass.from_his_facing = AngleBetween(pass.direction, senses_.facing);
    pass.side = SideOfHim(pass.from_his_facing);
    pass.difficulty = DifficultyOf(PasserNow(pass.direction), pass.distance, pass.from_his_facing);
    pass.room = n.no_opponent_near;
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    bool has_opponents = false;
    for (int player = 0; player < kPlayers; ++player) {
      if (!At<uint8_t>(match + kMatchPlays + player)) continue;
      const int side = SideOf(player);
      const uint64_t motion = Motion(player);
      const Vec3 &at = At<Vec3>(motion + kMotionPosition), &speed = At<Vec3>(motion + kMotionSpeed);
      if (side != he_.side) {
        has_opponents = true;
        Consider(pass, motion, at, speed, kick_frames, into_space);
      }
      const Vec3 then = Ahead(at, speed, float(int32_t(kick_frames)));
      pass.men[side][pass.men_count[side]++] = {player, Distance(then, place)};
    }
    Call(s_, pes_fn_140A79640, AddressOf(pass.men), 0);
    constexpr int kWideOpen = 5;
    pass.openness = has_opponents ? OpennessOf(pass.room) : kWideOpen;
  }

 private:
  static constexpr const Numbers& n_ = kPes;
  static constexpr float kRound = 0.5f;

  uint32_t Rate() { return Call<uint32_t>(s_, pes_fn_141E532E0); }
  float RateF() { return Call<float>(s_, pes_fn_141E532D0); }
  uint64_t Motion(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  uint64_t Info(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48910, Main(), player); }
  uint64_t Team() { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), he_.side); }
  uint64_t Analysis() const { return At<uint64_t>(teams_ + kTeamsAnalysis); }
  static uint64_t Ball() { return At<uint64_t>(Main() + kMainBall); }
  const Vec3& BallIn(uint32_t frames) { return At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6CF70, Ball(), frames)); }
  float Distance(const Vec3& a, const Vec3& b) { return Call<float>(s_, pes_fn_140A8F860, AddressOf(a), AddressOf(b)); }
  float SquaredDistance(const Vec3& a, const Vec3& b) { return Call<float>(s_, pes_fn_140A8F890, AddressOf(a), AddressOf(b)); }
  float Bearing(const Vec3& from, const Vec3& to) {
    float bearing;
    Call(s_, pes_fn_140474C40, AddressOf(from), AddressOf(bearing), AddressOf(to));
    return bearing;
  }
  Vec3 Towards(Vec3 from, float bearing, float distance) {
    Call(s_, pes_fn_140A8F7C0, AddressOf(from), AddressOf(bearing), distance);
    return from;
  }
  float Kmh(uint64_t motion) { return Call<float>(s_, pes_fn_140477130, motion); }

  static void Clear(PassTo& pass) {
    constexpr int kUnknown = 6, kNobody = 255;
    constexpr uint8_t kNoPlace = 10;
    pass = {.openness = 0, .way = kUnknown, .side = kUnknown};
    for (auto& team : pass.men)
      for (auto& man : team) man = {kNobody, 0};
    for (uint8_t& place : pass.place) place = kNoPlace;
  }

  // --- Who can get it

  float OffsideLine(uint32_t frames) {
    const auto& n = n_.receivers;
    float line = 0;
    const auto farther = [&](float x) {
      if (he_.forward * x > he_.forward * line) line = x;
    };
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    const int opponents = he_.side == 0 ? kTeamSize : 0;
    for (int nth = 0; nth < n.offside_men; ++nth) {
      const uint64_t nearest_to_goal = Call<uint64_t>(s_, pes_fn_140A714E0, Analysis(), int(he_.forward));
      const uint32_t man = At<uint32_t>(nearest_to_goal + 8 * (opponents + nth));
      if (!IsPlayer(man)) break;
      if (!At<uint8_t>(match + kMatchPlays + man) || Call<bool>(s_, pes_fn_140A638C0, teams_, man)) continue;
      const uint64_t motion = Motion(man);
      farther(float(frames) * At<Vec3>(motion + kMotionSpeed).x + At<Vec3>(motion + kMotionPosition).x);
    }
    farther(BallIn(frames).x);
    return line;
  }

  Mate StateOf(uint32_t mate, const Passes& passes) {
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    if (!IsPlayer(mate) || !At<uint8_t>(match + kMatchPlays + mate)) return kNotPlaying;
    if (mate == uint32_t(he_.player)) return kHimself;
    const uint64_t motion = Motion(mate), info = Info(mate);
    const int action = At<int8_t>(info + kInfoAction);
    constexpr int kInjury = 87, kDive = 15, kFallDown = 17;  // PES's actions
    constexpr uint8_t kIsDown = 4;
    if (action == kInjury) return kInjured;
    if (Call<bool>(s_, pes_fn_140A6E110, action)) return kInAScene;
    if (Call<bool>(s_, pes_fn_140A6E450, action)) return kHandlesTheBall;
    if ((action >= kDive && action <= kFallDown) || (At<uint8_t>(info + kInfoFlags) & kIsDown)) return kDown;
    const Vec3 &at = At<Vec3>(motion + kMotionPosition), &speed = At<Vec3>(motion + kMotionSpeed);
    constexpr int kRestart = 3, kKick = 5, kThrowInToCorner[] = {2, 4};
    const int restart = At<int32_t>(match + kMatchRestart);
    const bool is_restart = At<int32_t>(match + kMatchPlay) == kRestart;
    if (!is_restart || restart < kThrowInToCorner[0] || restart > kThrowInToCorner[1]) {
      const float line = he_.forward * passes.offside_line;
      if (at.x * he_.forward > line || (float(passes.offside_frames) * speed.x + at.x) * he_.forward > line) return kOffside;
    }
    if (is_restart && restart == kKick && Call<bool>(s_, pes_fn_140A3C8F0, match, mate)) return kTakesTheKick;
    const float frames = float(Rate() / n_.receivers.off_the_pitch_part_of_s);
    if (std::abs(frames * speed.x + at.x) > FieldAt(kFieldHalfLength) || std::abs(frames * speed.z + at.z) > FieldAt(kFieldHalfWidth)) return kOffThePitch;
    return kCanGetIt;
  }

  // --- When

  uint32_t FramesToTheKick() {
    const auto& n = n_.kick;
    constexpr float kMinute = 60, kKilometre = 1000;
    const float ball_kmh = RateF() * kMinute * kMinute / kKilometre * Call<float>(s_, pes_fn_140A57650, Ball(), 0);
    const uint32_t at_least = uint32_t(int64_t(RateF() * n.at_least_s + kRound));
    if (!senses_.has_the_ball) {
      const uint64_t info = Info(he_.player);
      const int now = At<uint16_t>(info + kInfoActionFrame), touch = At<uint16_t>(info + kInfoTouchFrame);
      if (Call<bool>(s_, pes_fn_140A6E5E0, int(At<int8_t>(info + kInfoAction))) && touch >= now) return uint32_t(touch - now);  // he is taking it down
    }
    if (!(ball_kmh > n.ball_faster_than)) return at_least;
    if (!senses_.has_the_ball) return FramesUntilNearest(senses_.ball);
    const Vec3& meeting = At<Vec3>(Ball() + kBallMeetingPlace);
    return !(meeting.y >= 0) ? at_least : FramesUntilNearest(meeting);
  }
  uint32_t FramesUntilNearest(const Vec3& place) {
    float nearest = SquaredDistance(BallIn(0), place);
    uint32_t frames = 1;
    while (true) {
      const float then = SquaredDistance(BallIn(frames), place);
      if (then > nearest) break;
      ++frames;
      nearest = then;
      if (Rate() < frames || frames >= n_.kick.frames_at_most) break;
    }
    return frames - 1;
  }

  // --- Where to

  Vec3 SpaceAheadOf(uint32_t mate, uint64_t motion) {
    const auto& n = n_.space;
    const float heading = At<float>(Team() + kTeamHeading);
    const Vec3& at = At<Vec3>(motion + kMotionPosition);
    const float side = 0 > Call<float>(s_, pes_fn_14043A0A0, Bearing(At<Vec3>(Motion(he_.player) + kMotionPosition), at), heading) ? -1.0f : 1.0f;
    const float way = side * n.to_the_side * Rise(DistanceFromHim(mate), n.farther) + heading;
    const float ahead = Rise(Kmh(motion) * PartAlong(motion, heading), n.runs) * n.ahead_in_a_run + n.ahead;
    const Vec3 to = Towards(at, Wrapped(way), ahead);
    if (!(to.x * he_.forward > FieldAt(kFieldBoxLine))) return to;
    const float free = Call<float>(s_, pes_fn_140A4DDC0, teams_, AddressOf(at), way);
    return Towards(at, Wrapped(way), free * n.part_of_the_way_near_the_box);
  }
  float DistanceFromHim(uint32_t mate) {
    constexpr uint64_t kDistances = 0x22E4C, kOfAMan = 200, kPlaceOf = 0xB2;  // for every man all others, squared, nearest first
    const int32_t me = int32_t(he_.player);  // from 22 on (signed) man 0's list, as PES
    const uint64_t table = Analysis() + kDistances + (me < 22 ? kOfAMan * uint64_t(int64_t(me)) : 0);
    return std::sqrt(At<float>(table + 8 * (SideOf(mate) * kTeamSize + At<uint8_t>(table + kPlaceOf + mate)) + 4));
  }
  // How much of his run goes that way, 0 to 1 and below 0 for back.
  float PartAlong(uint64_t motion, float heading) {
    constexpr float kSmoothing = 0.6944444179534912f, kFullCircle = 6.2831854820251465f, kDegrees = 57.2957763671875f;
    Vec3 run;
    const Vec3& going = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6C6D0, motion, AddressOf(run), kSmoothing / RateF()));
    float bearing = 0;
    if (going.x != 0 || going.z != 0) {
      bearing = Call<float>(s_, pes_fn_140A92D40, going.x, going.z);
      if (bearing < 0) bearing += kFullCircle;
      bearing *= kDegrees;
    }
    constexpr float kQuarterTurn = 90;
    return Call<float>(s_, pes_fn_140A92C80, std::abs(Call<float>(s_, pes_fn_14043A0A0, heading, bearing)) + kQuarterTurn, 1.0f);
  }

  // --- How open

  Passer PasserNow(float direction) {
    const uint64_t info = Call<uint64_t>(s_, pes_fn_140A489F0, Main(), he_.player), gifts = Call<uint64_t>(s_, pes_fn_14124DAD0, info);
    constexpr uint64_t kSkills = 0x40;
    constexpr int kAnyValue = 255;
    Passer he{.first_time = !senses_.unknown_6D,
              .has_one_touch_pass = (At<uint32_t>(gifts + kSkills) >> kOneTouchPass & 1) != 0,
              .is_marked = Call<int>(s_, pes_fn_140A58320, info) == n_.difficulty.marked_by,
              .ball_height = senses_.ball.y,
              .low_pass = float(At<uint8_t>(gifts + kGiftLowPass)),
              .passes_like_the_best = Call<bool>(s_, pes_fn_140A63950, teams_, he_.side, n_.difficulty.team_instruction, kAnyValue)};
    if (he.is_marked) he.speed = Kmh(Motion(he_.player));
    if (he.first_time) {
      constexpr float kKmhOfMetresPerSecond = 3.5999999046325684f;
      const Vec3 movement = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A57720, Ball()));
      float comes_to;
      Call(s_, pes_fn_14046F230, AddressOf(movement), AddressOf(comes_to));
      he.ball_speed = std::sqrt(movement.x * movement.x + movement.z * movement.z) * kKmhOfMetresPerSecond;
      he.ball_turned = AngleBetween(comes_to, direction);
    }
    return he;
  }

  void Consider(PassTo& pass, uint64_t motion, const Vec3& at, const Vec3& speed, uint32_t kick_frames, bool into_space) {
    const auto& n = n_.lane;
    const Vec3 ball = senses_.ball;
    const Vec3 then = Ahead(at, speed, float(int64_t(float(int32_t(kick_frames)) * Rise(Distance(ball, at), n.looks_ahead_over))));
    const Vec3& his = At<Vec3>(Motion(he_.player) + kMotionPosition);
    if (AngleBetween(pass.direction, Wrapped(Bearing(his, at))) > n.seen_to_side) return;
    if (IsInTheWay(pass, motion, at, then)) {
      pass.room = 0;
      return;
    }
    const Vec3 end = Towards(ball, Bearing(ball, pass.to), pass.distance);
    float part = -1;
    if (!Call<bool>(s_, pes_fn_140A91120, AddressOf(part), AddressOf(ball), AddressOf(end), AddressOf(then)) || part < 0) return;
    const float within = part < 1 ? part : 1.0f;  // 1 for a NaN
    const Vec3 passes_him = {(end.x - ball.x) * within + ball.x, 0, (end.z - ball.z) * within + ball.z};
    float counts = 1;
    if (part > 1) counts = Rise(Call<float>(s_, pes_fn_1404583B0, AddressOf(pass.direction), BearingAt(passes_him, then)), n.past_the_end);
    if (into_space) counts = 1;
    const float along = FlatLength(ball.x - passes_him.x, ball.z - passes_him.z), off = FlatLength(then.x - passes_him.x, then.z - passes_him.z);
    if (along < n.nearest_to_ball) return;
    if (const float room = RoomLeft(along, off, counts, pass.difficulty); room < pass.room) pass.room = room;
  }
  bool IsInTheWay(const PassTo& pass, uint64_t motion, const Vec3& at, const Vec3& then) {
    const auto& n = n_.lane;
    const Vec3 ball = senses_.ball, start = Towards(Towards(ball, pass.direction, 1), Opposite(pass.direction), n.band_starts_behind);
    const float length = pass.distance - n.band_ends_before + n.band_starts_behind;
    if (Call<bool>(s_, pes_fn_140A53DF0, teams_, AddressOf(at), AddressOf(start), pass.direction, n.band_width, length, n.band_starts_behind)) return true;
    float part;
    if (!Call<bool>(s_, pes_fn_140A91120, AddressOf(part), AddressOf(ball), AddressOf(pass.to), AddressOf(at)) || !(part > 0) || !(part <= 1)) return false;
    const float off = FlatLength(then.x - (ball.x + (pass.to.x - ball.x) * part), then.z - (ball.z + (pass.to.z - ball.z) * part));
    constexpr int kOnTheGround[] = {51, 52};
    const int action = At<int32_t>(motion + kMotionAction);
    const float nearer = action == kOnTheGround[0] || action == kOnTheGround[1] ? n.line_nearer_than_on_the_ground : n.line_nearer_than;
    return Distance(ball, then) > n.line_from && off < nearer;
  }
  float Opposite(float bearing) {
    float opposite;
    return At<float>(Call<uint64_t>(s_, pes_fn_140470D60, AddressOf(bearing), AddressOf(opposite), kHalfTurn));
  }
  uint64_t BearingAt(const Vec3& from, const Vec3& to) {
    static thread_local float bearing;
    bearing = Bearing(from, to);
    return AddressOf(bearing);
  }

  PesState& s_;
  uint64_t teams_;
  const Himself& he_;
  const Senses& senses_;
};

uint64_t Argument(const PesState& s, int nth) {  // from the fifth on they are on the stack
  constexpr uint64_t kFirst = 0x28;
  return At<uint64_t>(s.gpr[RSP] + kFirst + 8 * (nth - 5));
}

// (his passes, the teams, himself, his senses, which views, only this mate)
void SeeAllMates(PesState& s) {
  Passes& passes = At<Passes>(s.gpr[RCX]);
  const uint32_t views = uint32_t(Argument(s, 5)), only = uint32_t(Argument(s, 6));
  Seeing(s, s.gpr[RDX], At<Himself>(s.gpr[R8]), At<Senses>(s.gpr[R9])).AllMates(passes, views, only);
}

}  // namespace

PES_REPLACE(142117C30, SeeAllMates, {s.gpr[RCX], sizeof(Passes)})
