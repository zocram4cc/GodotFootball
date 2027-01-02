// Between PES's match and rush.hpp: does the goalkeeper come out (0x142115100, with 0x142115620 for a man who has the ball and 0x1421162C0 for a ball
// nobody has). docs/re/pes-re-goalkeeper.md 11 and 12.
#include <cmath>

#include "../angles.hpp"
#include "../defence_match.hpp"
#include "../keeper_memory.hpp"
#include "../pes_replace.hpp"
#include "../player_skills/on_the_pitch.hpp"
#include "rush.hpp"

#define PES_FUNCTIONS(X)                                                                                                              \
  X(1421153C0) X(140509E10) X(140A62D90) X(1405083A0) X(1405082D0) X(140507770) X(140A4D340) X(140A6E050) X(140A55D40) X(14234E8E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::keeper;
using namespace pes::keeper_rush;
using pes::AngleBetween;
using pes::At;
using pes::Call;
using pes::Wrapped;

enum { RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

// What PES has worked out of each man and the ball, in his thinking record.
constexpr uint64_t kMeetsLow = 0x1408, kMeetsAnyhow = 0x1414, kReachesTheCarrier = 0x1430, kReachesTheBall = 0x1438, kMeetsHigh = 0x143C;  // the places and frames; which is which INF
constexpr uint64_t kTeamMayComeOut = 0xB6DE, kAnalysisOwnerToCome = 0x24838;  // INF
constexpr uint64_t kAnalysisFromTheGoal[] = {0x22A7C, 0x22C64}, kAnalysisGoalToTheBall[] = {0x228E0, 0x228E8};  // bearings, by the way the team attacks
constexpr uint64_t kGiftsAwareness = 0x16;
constexpr uint64_t kMotionActionBefore = 0x5D4, kMotionKickHeading = 0x120, kEventReceiver = 0x38;
constexpr uint64_t kMainDrill = 0x3B0, kMatchPlayedFrames = 0x119C;
constexpr int kLastFrameKnown = 249, kNever = 250;  // of the ball's way

class KeepersRush : Match {
 public:
  KeepersRush(PesState& s, Answer& answer, const Thinks& he, uint64_t command, uint64_t memory)
      : Match(s, he.teams, SideOf(he.player)), answer_(answer), he_(he), me_(he.player), command_(command), memory_(memory), forward_(At<int8_t>(TeamOf(side_) + kTeamForward)) {}

  void Decide() {
    if (DrillSendsHim()) return ComeOut();
    if (answer_.order != kNothing && answer_.order != kKeeperPress) return;
    if (he_.order != 0 && HasAPad(me_)) return;
    if (At<int32_t>(match_ + kMatchPlayedFrames) == 1 && Play() == kInPlay) return;
    body_ = Body(me_);
    touch_ = LastTouch();
    already_ = IsOnHisWay();
    if (IsPlayer(touch_) ? GoesAtTheMan() : GoesForTheBall()) return ComeOut();
    At<uint8_t>(memory_ + kMemoryIsOut) = 0;
  }

 private:
  void ComeOut() {
    answer_.order = kKeeperPress;
    At<uint8_t>(memory_ + kMemoryIsOut) = 1;
  }

  bool DrillSendsHim() {
    constexpr int kAlways = 0x14, kInTheBox = 0x17;
    const uint64_t drill = At<uint64_t>(Main() + kMainDrill);
    if (!drill) return false;
    const int kind = Call<int>(s_, pes_fn_14234E8E0, drill);
    if (kind == kAlways) return true;
    const Vec3 ball = BallNow();
    return kind == kInTheBox && std::abs(ball.x) > FieldAt(kFieldBoxLine) && std::abs(ball.z) < FieldAt(kFieldBoxHalfWidth) && IsPlayer(LastTouch());
  }

  // He came out before, and the ball has not just gone from one man to another.
  bool IsOnHisWay() {
    constexpr int kFramesToSeeIt = 2, kPassGet = 5;
    const int action = At<int32_t>(body_ + kMotionAction);
    const int8_t motion = MotionOf(me_).motion;
    if ((action != kPassGet && action != kPress && action != kKeeperPress) || At<uint8_t>(memory_ + kMemoryIsOut) != 1 || IsAKeepersSave(motion) || motion == kPreJump) return false;
    const uint64_t last = Event(0);
    return At<int32_t>(last + kEventFrame) + kFramesToSeeIt != Now() || At<uint64_t>(last + kEventBy) == At<uint64_t>(Event(1) + kEventBy);
  }

  float FromTheBall() const { return At<float>(analysis_ + kAnalysisFromTheBall + 4 * uint64_t(me_)); }
  // The ball rolls towards him, give or take so much.
  float BallMissesHimBy() { return AngleBetween(Wrapped(BallHeading()), Wrapped(FromTheBall())); }
  Vec3 OurGoal() const { return {forward_ != -1 ? -FieldAt(kFieldHalfLength) : FieldAt(kFieldHalfLength), 0, 0}; }
  Style StyleOf(uint32_t styles) const { return styles >> kOffensiveKeeper & 1 ? Style::kOffensive : styles >> kDefensiveKeeper & 1 ? Style::kDefensive : Style::kNone; }
  const Distances& Times() const { return At<Distances>(analysis_ + kAnalysisBallTimes); }  // frames until each is at the ball, in the place of the distance
  const Nearest* FirstOf(int side) const { return Times().of[side]; }
  float Time(uint64_t think, uint64_t which) const { return float(At<int32_t>(think + which)); }

  // ---- somebody has the ball

  bool GoesAtTheMan() {
    const auto& n = kPes.at_the_man;
    if (SideOf(touch_) == side_) return Call<bool>(s_, pes_fn_1421153C0, AddressOf(he_), AddressOf(touch_), AddressOf(already_));  // one of ours
    const uint64_t team = TeamOf(side_);
    if (!At<uint8_t>(team + kTeamMayComeOut)) return false;
    const Running& his = MotionOf(touch_);
    const float turn_adds = already_ ? n.already_degrees_add : 0;
    if (his.motion == kShoots) return GoesIntoTheShot(his, turn_adds);
    bool traps_near = false;
    if (Traps(his.motion)) {
      traps_near = !(At<Distances>(analysis_ + kAnalysisBallDistances).Squared(me_) > n.trap_near_squared);
    } else if (his.motion == kLongPass || his.motion == kShortPass) {
      if (his.contact_frame != 0 && his.frame < his.contact_frame && ReadsThePass(his)) return false;
    } else if (BallMissesHimBy() > turn_adds + n.ball_comes_at_him && (std::abs(BallNow().x) < FieldAt(kFieldBoxLine) || std::abs(BallNow().z) > FieldAt(kFieldGoalAreaLine))) {
      return false;
    }

    const uint64_t his_body = Body(touch_), think = Think(me_), gifts = Gifts(me_);
    const Vec3 &he = PositionOf(his_body), &me = PositionOf(body_), goal = OurGoal();
    const float line = FieldAt(kFieldBoxLine) + n.line_adds, to_the_goal = PlainBearing(he, goal), fps = FpsAsFloat();
    // written as PES asks it, for a NaN: the course is asked only of a man who does not look at the goal
    const bool faces = !(AngleBetween(Facing(his_body), Wrapped(to_the_goal)) > n.faces_the_goal && AngleBetween(Wrapped(Course(his_body)), Wrapped(to_the_goal)) > n.faces_the_goal);
    const Style style = StyleOf(At<uint32_t>(gifts + kGiftsStyles));
    const bool from_the_side = ComesFromTheSide(to_the_goal, style);
    float width = (FieldAt(kFieldGoalAreaHalfWidth) + FieldAt(kFieldGoalHalfWidth)) * 0.5f, later_than = fps * n.opponent_later_than;
    if (style == Style::kOffensive) {
      later_than = fps * n.opponent_later_than_offensive;
      if (!from_the_side) width = FieldAt(kFieldBoxHalfWidth) - n.offensive_width_less;
    }
    const float his_time = TimeOfTheCarrier(), my_time = Time(think, kReachesTheCarrier);
    const bool sure = his_time > my_time || (later_than < his_time && my_time < fps * n.first_by_seconds);
    const bool wide = !Call<bool>(s_, pes_fn_140A55D40, Pads(), side_, 2) && !from_the_side && Level(team) >= 2 && WideAfter(my_time, later_than, fps, style) < his_time;
    const float unsure = (1 - float(At<uint8_t>(gifts + kGiftsAwareness)) / n.reads_fully) * n.unsure_turn;
    const float turn = unsure + n.turned_adds + turn_adds, place = unsure + n.place_turn_adds + turn_adds, from_the_goal = PlainBearing(goal, me);
    const float near = SquaredBetween(goal, he) * n.nearer_than_share + (already_ ? n.already_squared_adds : 0);

    const int frames = int8_t(int(fps * n.looks_ahead_seconds));
    for (int ahead = 0; ahead < frames; ++ahead) {
      if (his_time < float(ahead)) return false;
      const Vec3 ball = BallIn(ahead);
      const float aside = std::abs(ball.z);
      if (faces ? !already_ && !(wide && aside < width + n.wide_adds) && aside > width : std::abs(ball.x) < line || aside > width) continue;
      if (!sure && !traps_near && !wide && !(SquaredBetween(me, ball) < near)) continue;
      if (sure || (AngleBetween(Facing(body_), Wrapped(PlainBearing(me, ball))) < turn && AngleBetween(Wrapped(from_the_goal), Wrapped(PlainBearing(goal, ball))) < place)) return true;
    }
    return false;
  }
  int Level(uint64_t team) const { return (At<uint8_t>(team + kTeamLevelIsOff) ? 0 : At<int32_t>(team + kTeamLevel)) / 100; }

  // The shot is still to come, and he stands before the man's feet.
  bool GoesIntoTheShot(const Running& his, float turn_adds) {
    const auto& n = kPes.at_the_man;
    if (his.frame >= his.contact_frame || SquaredBetween(PositionOf(body_), BallIn(his.contact_frame - his.frame)) > n.shot_from_squared) return false;
    if (!already_ && AngleBetween(Wrapped(Course(body_)), Wrapped(Course(Body(touch_)))) <= n.not_beside_him) return false;
    if (BallMissesHimBy() > turn_adds + n.ball_comes_at_him) return false;
    constexpr float kHalfTurn = 180;
    const float me = At<float>(analysis_ + kAnalysisFromTheGoal[forward_ != 1] + 4 * uint64_t(me_)), ball = At<float>(analysis_ + kAnalysisGoalToTheBall[forward_ != 1]);
    return AngleBetween(Wrapped(me), Wrapped(Wrapped(ball) + kHalfTurn)) <= n.stands_in_the_way;
  }

  bool ReadsThePass(const Running& his) {
    const Reading reading = ReadsAPass(At<uint8_t>(Gifts(me_) + kGiftsAwareness), FpsAsFloat());
    return his.contact_frame - his.frame <= reading.last_frames && reading.after_frames < his.frame &&
           AngleBetween(Wrapped(At<float>(AddressOf(his) + kMotionKickHeading)), Wrapped(FromTheBall())) > kPes.at_the_man.pass_goes_past;
  }

  // Frames until the carrier touches the ball again.
  float TimeOfTheCarrier() {
    const Nearest& first = FirstOf(Opposite(side_))[0];
    float time = first.player == touch_ ? Time(Think(touch_), kReachesTheBall) : TimeOf(first);
    const Running& his = MotionOf(touch_);
    if (!Call<bool>(s_, pes_fn_140A6E050, int(his.motion))) return time;
    if (his.contact_frame != 0 && his.frame < his.contact_frame) return float(his.contact_frame - his.frame);
    constexpr int8_t kDribbles = 4;
    return his.motion == kDribbles ? Times().Squared(touch_) : time;
  }

  // ---- nobody has it

  bool GoesForTheBall() {
    const auto& n = kPes.at_the_ball;
    const uint64_t think = Think(me_);
    const float my_time = Time(think, kReachesTheBall), lead = already_ ? my_time * n.already_lead : 0;
    const bool is_first = !IsPlayer(me_) || Times().rank[me_] == 0;  // of ours
    if (!already_) answer_.rival = kNobody;
    if (my_time >= kNever || FpsAsFloat() * n.not_after_seconds < my_time) return false;
    const uint64_t event = Event(0);
    if (Call<bool>(s_, pes_fn_140509E10, event, ball_)) return false;
    const uint32_t rival = FirstOf(Opposite(side_))[0].player;
    const bool other_rival = answer_.rival != rival;
    if (other_rival) answer_.rival = rival;
    const float rivals_time = IsPlayer(rival) ? Time(Think(rival), kReachesTheBall) : 0;
    const bool is_high = Call<bool>(s_, pes_fn_1405083A0, AddressOf(he_));
    const bool is_ours = At<int32_t>(event + kEventBy) == side_;
    if (!is_ours && GoesOut(rivals_time, my_time, is_first)) return false;
    const Style style = StyleOf(At<uint32_t>(Gifts(me_) + kGiftsStyles));
    if (is_high) return GoesForAHighBall({think, event, style, my_time, lead, rivals_time, is_first, is_ours, other_rival});
    return GoesForALowBall({think, event, style, my_time, lead, rivals_time, is_first, is_ours, other_rival}, rival);
  }

  struct Race {
    uint64_t think, event;
    Style style;
    float my_time, lead, rivals_time;
    bool is_first, is_ours, other_rival;
  };

  // An opponent's ball that leaves the field: he lets it go, or everybody else is far away.
  bool GoesOut(float rivals_time, float my_time, bool is_first) {
    const auto& n = kPes.at_the_ball;
    const float half = FieldAt(kFieldHalfLength);
    const Vec3 there = Beyond(rivals_time, kLastFrameKnown);
    if (std::abs(there.x) <= (already_ ? n.past_the_post_already : n.past_the_post) + half) return std::abs(there.z) > FieldAt(kFieldHalfAcross) + n.wide_of_the_field;
    const Vec3 now = BallNow();
    if (half + n.behind_the_goal <= std::abs(now.x)) return true;
    const float until_the_line = std::abs(half + n.ball_radius - std::abs(now.x)) / std::abs(BallMoves(0).x);
    Vec3 at_the_line;
    if (until_the_line >= kNever) {
      const Vec3 step = BallMoves(0);
      at_the_line = {0, now.y + until_the_line * step.y, now.z + until_the_line * step.z};
    } else {
      at_the_line = BallIn(int(until_the_line));
    }
    const bool misses = std::abs(at_the_line.y) > FieldAt(kFieldBarHeight) + n.over_the_bar || std::abs(at_the_line.z) > FieldAt(kFieldGoalHalfWidth) + n.beside_the_post;
    if (!misses) return false;  // also for a ball that lies still behind the line
    if (!is_first) return true;
    float clear = FpsAsFloat() * n.goes_out_seconds;
    if (std::abs(at_the_line.z) < FieldAt(kFieldGoalAreaHalfWidth)) clear *= n.goes_out_near_goal;
    clear += my_time;
    return rivals_time < clear || TimeOf(FirstOf(side_)[1]) < clear;
  }
  Vec3 Beyond(float frames, int last_known) {
    if (frames < kNever) return BallIn(int(frames));
    const Vec3 last = BallIn(last_known), step = BallMoves(last_known);
    return {last.x + (frames - kNever) * step.x, 0, last.z + (frames - kNever) * step.z};
  }

  void RunHard() { At<int32_t>(command_ + kCommandRun) = kRunHard; }
  bool BallIsInTheBox() const { return At<uint8_t>(analysis_ + kAnalysisBallInBox + side_) != 0; }

  // He can get his hands to it.
  bool GoesForAHighBall(const Race& race) {
    const auto& n = kPes.at_the_ball;
    const float half = FieldAt(kFieldHalfLength), hands = float(Call<uint32_t>(s_, pes_fn_140507770, teams_, me_, int(kKeeperCatches)));
    if (!BallIsInTheBox()) return false;
    if ((!already_ || FpsAsFloat() * n.already_seconds <= race.my_time || race.other_rival) && hands < race.my_time * n.hands_later - race.lead)
      if (!race.is_ours || std::abs(BallIn(kLastFrameKnown).x) <= half) return false;
    const Vec3& place = At<Vec3>(race.think + kMeetsHigh);
    const float up = std::abs(place.x), aside = std::abs(place.z);
    if (!already_ && (up <= FieldAt(kFieldBoxLine) + n.box_less || aside > FieldAt(kFieldBoxHalfWidth) - n.box_less)) return false;
    const float adds = race.style == Style::kOffensive ? n.goal_area_adds : race.style == Style::kDefensive ? -n.goal_area_adds : 0;
    const bool in_goal_area = up > FieldAt(kFieldGoalAreaLine) - adds && aside < FieldAt(kFieldGoalAreaHalfWidth);
    if (!race.is_first && !already_ && !in_goal_area && TimeOf(FirstOf(side_)[0]) < race.my_time) {
      constexpr int kCorner = 4;
      const float before = FpsAsFloat() * (At<int32_t>(race.event + kEventRestart) == kCorner ? n.mate_before_seconds_corner : n.mate_before_seconds);
      if (hands < before + race.my_time) return false;
    }
    if (race.rivals_time + race.lead <= race.my_time && hands <= race.my_time) return false;
    At<uint8_t>(memory_ + kMemoryIsAfterTheBall) = 1;
    if (At<int32_t>(body_ + kMotionActionBefore) != kKeeperPress && race.my_time > FpsAsFloat() * n.runs_from_seconds && std::abs(BallIn(int(race.my_time)).x) < half) RunHard();
    return true;
  }

  bool GoesForALowBall(Race race, uint32_t rival) {
    const auto& n = kPes.at_the_ball;
    const Vec3 ball = BallIn(int(race.my_time));
    const float half = FieldAt(kFieldHalfLength), up = std::abs(ball.x), aside = std::abs(ball.z), my_time = race.my_time;
    if (IsPlayer(rival)) {
      if (!At<uint8_t>(memory_ + kMemoryOpponentIsUnsure)) race.rivals_time = float(Call<int>(s_, pes_fn_140A4D340, ball_, Think(rival) + kMeetsLow));
      else if (Call<bool>(s_, pes_fn_1405082D0, AddressOf(he_))) race.rivals_time = float(At<uint32_t>(memory_ + kMemoryOpponentFrames));
    }
    if (!IsSooner(race) && !MustGoAnyhow(race, ball)) return false;
    if ((already_ ? n.out_already_adds : 0) + (race.is_ours ? n.out_ours_adds : 0) + half < up) return false;
    const float goal_area = FieldAt(kFieldGoalAreaHalfWidth), box = FieldAt(kFieldBoxHalfWidth);
    const float width = race.style == Style::kDefensive ? goal_area : race.style == Style::kOffensive ? box : (box + goal_area) * 0.5f;
    if (width < aside && (!race.is_first || race.lead * n.wide_lead + race.rivals_time < FpsAsFloat() * n.wide_seconds + my_time)) return false;
    if (!already_ && (IsAboutToShoot(rival) || RollsPastHim(race.think))) return false;
    if (!race.is_first) {
      if (race.is_ours && IsStrike(At<int32_t>(race.event)) && PlayerOf(At<uint64_t>(race.event + kEventReceiver)) != me_) return false;
      if (FpsAsFloat() * n.first_of_two_seconds + race.lead <= my_time) return false;
    }
    return SettlesItWithAMate(race, up, aside);
  }

  // The opponent comes later, by a good part.
  bool IsSooner(const Race& race) {
    const auto& n = kPes.at_the_ball;
    return FpsAsFloat() * float(already_) * n.already_seconds_sooner + race.rivals_time > Sooner(race.style) * race.my_time;
  }
  // He is late, but the ball is too near to the goal, or it is he.
  bool MustGoAnyhow(const Race& race, const Vec3& ball) {
    const auto& n = kPes.at_the_ball;
    const float fps = FpsAsFloat(), aside = std::abs(ball.z), later = fps * float(already_) * n.already_seconds_near + race.rivals_time;
    if (FieldAt(kFieldGoalAreaLine) - n.goal_area_adds < std::abs(ball.x) && aside < FieldAt(kFieldGoalAreaHalfWidth) && fps * n.must_come_seconds < later) return true;
    if (!At<uint8_t>(TeamOf(side_) + kTeamMayComeOut)) return false;
    if (aside < FieldAt(kFieldGoalAreaHalfWidth) + n.goal_area_adds && fps * n.must_come_seconds_goal_area < later &&
        FieldAt(kFieldHalfLength) + n.on_target_adds < std::abs(BallIn(int(race.rivals_time)).x))
      return true;
    if (race.my_time * n.must_come_factor < fps * float(already_) * n.already_seconds_sooner + race.rivals_time) return true;
    return later > race.my_time && IsSweeperKeeper();
  }
  // PES has it for one man, by his number.
  bool IsSweeperKeeper() {
    constexpr int kNeuer = 33185;
    return Call<int>(s_, pes_fn_140A62D90, teams_, me_, 0) == kNeuer || pes::player_skills::HasOnThePitch(s_, me_, pes::player_skills::Skill::kSweeperKeeper);
  }

  bool IsAboutToShoot(uint32_t rival) {
    const Running& his = MotionOf(rival);
    return his.motion == kShoots && his.frame < his.contact_frame;
  }
  // Where he meets the ball is where it is now, another one is sent to it, and it does not roll at him.
  bool RollsPastHim(uint64_t think) {
    const auto& n = kPes.at_the_ball;
    const Vec3& meets = At<Vec3>(think + kMeetsAnyhow);
    const uint32_t other = At<uint32_t>(analysis_ + kAnalysisOwnerToCome);
    if (SquaredBetween(meets, BallToMeet()) >= n.place_same_squared || !IsPlayer(other) || other == me_) return false;
    const float time = Times().Squared(other);
    if (time < kNever && std::abs(BallIn(int(time)).x) >= FieldAt(kFieldHalfLength)) return false;
    const float heading = Wrapped(BallHeading());
    return AngleBetween(heading, Wrapped(FromTheBall())) > n.straight_at_him || AngleBetween(heading, Wrapped(PlainBearing(meets, PositionOf(body_)))) > n.straight_at_him;
  }

  // One of ours could take it too.
  bool SettlesItWithAMate(const Race& race, float up, float aside) {
    constexpr float kNobodyComes = 10000;
    const auto& n = kPes.at_the_ball;
    const Nearest* ours = FirstOf(side_);
    const uint32_t mate = ours[race.is_first ? 1 : 0].player;
    if (!IsPlayer(mate) || !(TimeOf(ours[1]) < kNobodyComes)) return true;
    const float time = Times().Squared(mate), my_time = race.my_time, fps = FpsAsFloat();
    const Vec3 there = time < kNever ? BallIn(int(time)) : At<Vec3>(Think(mate) + kMeetsLow);
    if (race.is_ours && time < kNever && (std::abs(there.x) > FieldAt(kFieldHalfLength) || std::abs(there.z) > FieldAt(kFieldHalfAcross))) return true;
    const float line = FieldAt(kFieldBoxLine);
    const WithAMate with = SharesWithAMate(race.style, BallIsInTheBox(), race.style == Style::kOffensive ? line + n.box_line_adds < up : line + n.box_line_adds <= up, fps);
    if (with.ahead + time + race.lead <= race.rivals_time && (already_ ? time + race.lead : time) <= with.later + my_time) return false;
    if (float(already_) * with.later + time <= with.later + my_time && (up < LeavesItFrom(line, race.style) || FieldAt(kFieldGoalAreaHalfWidth) < aside)) return false;
    if (fps * n.sure_seconds + my_time < race.rivals_time || (my_time < race.rivals_time && time < my_time)) {
      const Running& motion = MotionOf(me_);
      if (!IsAKeepersSave(motion.motion) || (motion.contact_frame != 0 && (motion.frame == 0 || motion.frame <= motion.contact_frame))) {
        if (At<int32_t>(body_ + kMotionActionBefore) != kKeeperPress && fps * n.sprints_from_seconds < my_time) RunHard();
        At<uint8_t>(memory_ + kMemoryIsAfterTheBall) = 1;
      }
    }
    return true;
  }

  Answer& answer_;
  const Thinks& he_;
  const uint32_t me_;
  const uint64_t command_, memory_;
  const int8_t forward_;
  uint64_t body_ = 0;
  uint32_t touch_ = kNobody;
  uint8_t already_ = 0;
};

// (his answer, what he knows, the command to his body, his memory)
void ComeOutOrStay(PesState& s) { KeepersRush(s, At<Answer>(s.gpr[RCX]), At<Thinks>(s.gpr[RDX]), s.gpr[R8], s.gpr[R9]).Decide(); }

}  // namespace

PES_REPLACE(142115100, ComeOutOrStay, {s.gpr[RCX] + offsetof(Answer, order), sizeof(int32_t)}, {s.gpr[RCX] + offsetof(Answer, rival), sizeof(uint32_t)},
            {s.gpr[R8] + kCommandRun, sizeof(int32_t)}, {s.gpr[R9] + kMemoryIsAfterTheBall, 1}, {s.gpr[R9] + kMemoryIsOut, 1})
