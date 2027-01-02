// Between PES's match and dribble.hpp: the thought of carrying the ball on (0x14212FE70).
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "dribble.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A10) X(140A489F0) X(140A48910) X(140A3E5D0) X(140A3E190) X(140A6E1C0) X(140A6E300) X(140A638C0) X(140A6CF70) X(14212DC80)        \
  X(142131810) X(14212EC20) X(14212F1C0) X(142130EE0) X(140699710) X(140699820) X(1405BB170) X(1404583B0) X(140474C40)        \
  X(14046F230) X(140470D60) X(140A76240) X(140A4DDC0) X(14069A3E0) X(14063E960) X(14063E830) X(141052E30) X(140A8F860) X(1421085B0)        \
  X(141587AA0) X(14063CD90) X(1421B7D40) X(14124DAD0) X(140477130) X(14211CB00) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::carrier_dribble;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x208;  // PES's stack below its caller's: what it calls runs there
// What PES lends to its callees lies on its stack, at these places: a callee keeps such a pointer, and a later one may read it where it does not
// set all of what it writes. So do we.
constexpr int kFirstPreserved = 6;  // xmm6 to xmm15 are a callee's to preserve
constexpr uint64_t kTemporary = 0x50, kVector = 0x68, kOrigin = 0x80, kLane = 0xA0, kFound = 0xC0;

constexpr uint64_t kInfoMotion = 0x14, kInfoFlags = 0x40, kInfoMoreFlags = 0x4C;
constexpr uint64_t kClipMotion = 0x01, kClipFrame = 0x1A, kClipContact = 0x1C;
constexpr uint64_t kMotionFacing = 0x554, kMotionVelocity = 0x574;
constexpr uint64_t kMotionMovesTo = 0x558;  // an angle beside the facing (+0x554); INF
constexpr uint64_t kFieldGoalAreaHalfWidth = 0x14, kFieldBoxLine = 0x18, kFieldSpotLine = 0x20;
constexpr uint64_t kMatchFrame = 0x1198;
constexpr uint64_t kViewNearest = 0x2128, kViewUnknownB48 = 0xB48;
constexpr uint64_t kPlansCourse = 0xC0, kPlansTarget = 0xB4;
constexpr int kLongPlan = 6, kCrossPlan = 5, kEventToRemember = 0x37;
constexpr uint32_t kScissorsFeint = 0, kTrickster = 0;  // skill and COM style numbers

enum Act : int32_t { kNoAnswer = 0, kCarrying = 3, kMoveOnTheSpot = 4 };

struct DribbleAnswer {
  int32_t act, unknown_04, move;
  float direction;
  uint8_t unknown_10, flag_11, takes_them_on, unknown_13[9];
};
static_assert(sizeof(DribbleAnswer) == 28);

// PES's object for this thought.
struct Dribbling {
  uint8_t unknown_000[0x40];
  uint8_t opponents[0x224];  // the opponents where they will be (made by 0x14212DC80)
  uint32_t player;           // whose list it is
  uint8_t unknown_268[0x34];
  uint8_t unknown_29C;
  float way;  // degrees; below 0: none
  uint32_t thought_at_frame_of_clip;
  int32_t thought_at;
  uint8_t takes_them_on;
  uint32_t unknown_2B0, trick_pause, unknown_pause;
  DribbleAnswer answer;
};
static_assert(offsetof(Dribbling, player) == 0x264 && offsetof(Dribbling, unknown_29C) == 0x29C && offsetof(Dribbling, way) == 0x2A0 &&
              offsetof(Dribbling, takes_them_on) == 0x2AC && offsetof(Dribbling, trick_pause) == 0x2B4 && offsetof(Dribbling, answer) == 0x2BC);

struct Nearest {
  uint32_t player;
  float squared_distance;
  bool Exists() const { return player <= kPlayers - 1; }
};

struct Query {  // a lane for 0x14063CD90
  Vec3 from;
  float bearing, length, angle, width;
};
struct Blockers {
  uint32_t nearest;
  uint8_t unknown_04[0x5C];
};

class Man {
 public:
  Man(PesState& s, Dribbling& self, DribbleAnswer& out, const Thought& t, uint64_t t_at, uint64_t stack)
      : s_(s), self_(self), out_(out), t_(t_at), stack_(stack), from_(At<Vec3>(stack + kOrigin)), thought_(t), he_(*t.he), senses_(*t.senses), plans_(*t.plans),
        events_(At<uint64_t>(t.teams + kTeamsBallEvents)), match_(At<uint64_t>(Main() + kMainMatch)), field_(At<uint64_t>(Main() + kMainField)),
        ball_(At<uint64_t>(Main() + kMainBall)), motion_(Ask<uint64_t>(pes_fn_140A48A10, Main(), uint32_t(he_.player))),
        info_(Ask<uint64_t>(pes_fn_140A489F0, Main(), uint32_t(he_.player))), clip_(Ask<uint64_t>(pes_fn_140A48910, Main(), uint32_t(he_.player))) {}

  // --- the pauses, the opponents, the answer of before

  void CountThePauses(const Numbers& n) {
    if (self_.unknown_29C != 0 && LastEventOfKind7() != kEventToRemember) self_.unknown_29C = 0;
    if (IsInAMove()) self_.trick_pause = n.trick_pause;
    else if (self_.trick_pause > 0 && LastEventOfKind7() != kEventToRemember) --self_.trick_pause;
    if (self_.unknown_pause == 0) {
      const uint64_t event = Ask<uint64_t>(pes_fn_140A3E190, events_, 0);
      if (At<int32_t>(event) == 6 && At<int32_t>(event + 0x38) == 6 && At<int32_t>(event + 0x40) == 0x11) self_.unknown_pause = n.unknown_pause;
    } else if (LastEventOfKind7() != kEventToRemember) {
      --self_.unknown_pause;
    }
  }

  void ListTheOpponents(const Numbers& n) {
    const uint16_t contact = At<uint16_t>(clip_ + kClipContact), frame = At<uint16_t>(clip_ + kClipFrame);
    uint32_t ahead = Ticks(n.opponents_ahead_s);
    if (contact != 0 && contact >= frame) ahead = uint32_t(contact - frame);
    if (senses_.has_the_ball) {
      std::memcpy(&from_, &At<Vec3>(Ask<uint64_t>(pes_fn_140A6CF70, ball_, 0)), sizeof(from_));
    } else {
      const Vec3 &at = At<Vec3>(motion_ + kMotionPosition), &v = At<Vec3>(motion_ + kMotionVelocity);
      constexpr float kNoTicks = 0;
      from_ = {v.x * kNoTicks + at.x, v.y * kNoTicks + at.y, v.z * kNoTicks + at.z};
    }
    Do(pes_fn_14212DC80, AddressOf(self_) + offsetof(Dribbling, opponents), t_, AddressOf(from_), ahead);
  }

  bool KeepsHisAnswer(const Numbers& n) {
    const uint32_t since = uint32_t(At<int32_t>(match_ + kMatchFrame) - self_.thought_at);
    if (self_.answer.act == kNoAnswer || since >= Ticks(n.keeps_an_answer_s) || IsInAMoveClip()) return false;
    const uint16_t contact = At<uint16_t>(clip_ + kClipContact), frame = At<uint16_t>(clip_ + kClipFrame);
    if (contact == 0) return false;
    if (contact <= frame) return !(Ticks(n.around_the_touch_s) + contact < frame);
    if (self_.thought_at_frame_of_clip != 0 && frame <= self_.thought_at_frame_of_clip) return false;
    return uint32_t(contact - frame) <= Ticks(n.around_the_touch_s);
  }

  void NoteThatHeThinks() {
    self_.thought_at_frame_of_clip = At<uint16_t>(clip_ + kClipFrame);
    self_.thought_at = At<int32_t>(match_ + kMatchFrame);
  }

  void GiveTheAnswer() { std::memmove(&out_, &self_.answer, sizeof(out_)); }

  // --- the way

  bool LetsItRun() { return Ask<bool>(pes_fn_142131810, AddressOf(self_), AddressOf(self_.answer), t_); }

  float Weight(const Numbers& n) {
    if (senses_.meets_the_ball) return n.weight_at_rest;
    const int stage = Stage();
    float weight = 0;
    if (stage == 0) weight = n.weight_at_rest;
    else if (stage == 1) weight = senses_.has_the_ball ? n.weight_on_the_ball : n.weight_to_the_ball;
    else if (stage >= 2 && stage <= 4) weight = n.weight_in_the_attack;
    if (plans_.chosen >= 1 && plans_.chosen <= 3) weight = n.weight_in_the_attack;
    return weight;
  }

  void LookForTheWay(float weight) {
    Hold(8, 0), Hold(12, weight);
    Do(pes_fn_14212EC20, AddressOf(self_), t_, plans_.course, weight);
    Hold(13, kPes.spot_is_off_deg), Hold(14, kPes.looks_for_room_beyond_deg), Hold(15, kPes.room_to_turn);  // PES holds these from here on
  }

  bool IsGoalInFrontAndClose() {
    const uint64_t goal = thought_.view + kViewGoal;
    return Ask<bool>(pes_fn_140699710, goal) && Ask<bool>(pes_fn_140699820, goal);
  }

  float Way() const { return self_.way; }
  bool HasAWay() const { return self_.way >= 0; }
  float WayWrapped() const {
    constexpr float kTurn = 360;
    if (self_.way < 0) return self_.way + kTurn;
    return self_.way >= kTurn ? self_.way - kTurn : self_.way;
  }

  // How far, and to which side (below 0 the one, above the other), he must turn to get to a bearing: from the way he moves, or from where he faces.
  float TurnFromHisRun(float bearing) { return Ask<float>(pes_fn_1405BB170, motion_ + kMotionMovesTo, bearing); }
  float TurnFromHisFacing(float bearing) { return Ask<float>(pes_fn_1405BB170, motion_ + kMotionFacing, bearing); }

  Nearest NearestOpponent() {
    const int side = he_.side;
    const uint64_t other = side <= 1 ? uint64_t(side == 0) : 0;
    constexpr uint64_t kEachSide = 0x58;
    return At<Nearest>(thought_.view + kViewNearest + other * kEachSide);
  }

  float SpaceScale() {
    const int stage = Stage();
    if (stage >= 1 && stage <= 3) {
      const float box = At<float>(field_ + kFieldBoxLine);
      float up = float(he_.player) * At<float>(motion_ + kMotionPosition);  // PES takes the man's number here, not his team's direction
      if (0 >= up) return 1;
      if (up >= box) return 0;
      return (up - box) / (0 - box);  // a NaN comes here, as in PES
    }
    return stage == 4 ? 0 : 1;
  }

  float BearingToOpponent(const Nearest& man) {
    const uint64_t him = Ask<uint64_t>(pes_fn_140A48A10, Main(), man.player);
    return BearingTo(At<Vec3>(him + kMotionPosition));
  }

  bool HeadsMoreThanOffHisFacing(float degrees) {
    const Vec3& point = At<Vec3>(Ask<uint64_t>(pes_fn_140A76240, motion_));
    const Vec3& at = At<Vec3>(motion_ + kMotionPosition);
    const Vec3 to = {point.x - at.x, point.y - at.y, point.z - at.z};
    if (!(to.z * to.z + to.x * to.x > 1)) return false;
    At<Vec3>(stack_ + kVector) = to;
    Ask<uint64_t>(pes_fn_14046F230, stack_ + kVector, stack_ + kTemporary);
    return Ask<float>(pes_fn_1404583B0, motion_ + kMotionFacing, stack_ + kTemporary) > degrees;
  }

  bool IsOutsideTheGoalArea() { return std::fabs(At<Vec3>(motion_ + kMotionPosition).z) > At<float>(field_ + kFieldGoalAreaHalfWidth); }

  float BearingToTheirSpot() {
    At<Vec3>(stack_ + kVector) = {At<float>(field_ + kFieldSpotLine), 0, 0};
    return BearingTo(At<Vec3>(stack_ + kVector));
  }

  void TryTheWay(float turn) {
    const float way = At<float>(Ask<uint64_t>(pes_fn_140470D60, motion_ + kMotionFacing, stack_ + kTemporary, turn));
    if (Ask<float>(pes_fn_140A4DDC0, thought_.teams, AddressOf(self_) + offsetof(Dribbling, opponents), way) > kPes.room_to_turn) self_.way = way;
  }

  // --- a move on the spot

  uint32_t TrickPause() const { return self_.trick_pause; }
  bool IsSomebodys() const { return self_.player <= kPlayers - 1; }
  bool ShotIsBlocked() const { return senses_.shot_is_blocked != 0; }
  bool MayTrick() const { return senses_.unknown_6D != 0; }
  int Stage() { return Ask<int>(pes_fn_141052E30, thought_.attack); }
  bool FacesWithinOfHisCourse(float degrees) { return degrees > Ask<float>(pes_fn_1404583B0, AddressOf(senses_.facing), AddressOf(plans_.course)); }
  bool OpponentsInTheSecondRing() { return Around().within[1] != 0; }
  bool OpponentsInTheThirdRing() { return Around().within[2] != 0; }
  bool HasAFeint() {
    const uint32_t me = uint32_t(he_.player);
    return Ask<bool>(pes_fn_14063E960, thought_.teams, me, kScissorsFeint) || Ask<bool>(pes_fn_14063E830, thought_.teams, me, kTrickster);
  }
  float Moment() const { return senses_.moment; }
  void Trick(int move, bool flag, float direction) {
    Set(kMoveOnTheSpot, move, direction);
    self_.answer.flag_11 = flag;
  }
  void StartTheTrickPause(const Numbers& n) { self_.trick_pause = n.trick_pause; }

  // --- going past a man

  bool IsTakingThemOn() const { return self_.takes_them_on != 0; }
  void StopTakingThemOn() { self_.takes_them_on = 0; }
  float OffHisCourse() { return Ask<float>(pes_fn_1404583B0, AddressOf(plans_.course), motion_ + kMotionFacing); }
  bool IsInAMoveClip() { return Ask<bool>(pes_fn_140A6E1C0, int(At<int8_t>(clip_ + kClipMotion))); }  // INF: table bit 4, a trick's motion
  bool IsInAMove() { return IsInAMoveClip() || Ask<bool>(pes_fn_140A6E1C0, At<int32_t>(info_ + kInfoMotion)); }
  bool IsJostled() { return Ask<bool>(pes_fn_140A6E300, int(At<int8_t>(clip_ + kClipMotion))); }
  bool HoldsHisTarget() const { return plans_.holds_target != 0; }
  bool IsGoalkeeper() { return Ask<bool>(pes_fn_140A638C0, thought_.teams, self_.player); }
  int UnknownB48() const { return At<int32_t>(thought_.view + kViewUnknownB48); }
  bool PlansACross() const { return plans_.chosen == kCrossPlan; }

  int BlockersAhead(const Numbers& n) {
    Blockers& found = At<Blockers>(stack_ + kFound);
    Do(pes_fn_1421085B0, AddressOf(found.unknown_04));
    found.nearest = 255;
    Do(pes_fn_141587AA0, AddressOf(found.unknown_04));
    const Vec3& to = At<Vec3>(AddressOf(plans_) + kPlansTarget);
    float length = Ask<float>(pes_fn_140A8F860, AddressOf(from_), AddressOf(to));
    if (!(length > n.lane_most_m)) length = n.lane_least_m > length ? n.lane_least_m : length;
    else length = n.lane_most_m;
    Query& lane = At<Query>(stack_ + kLane);
    lane = {from_, 0, length, n.lane_angle_deg, n.lane_width_m};
    lane.bearing = BearingFrom(from_, to);
    const int side = he_.side, other = side <= 1 ? int(side == 0) : 0;
    Do(pes_fn_14063CD90, AddressOf(found), thought_.teams, uint32_t(he_.player), other, AddressOf(lane), 0, 0, 0, uint32_t(0xFFFFFFFF));
    return int(Ask<uint32_t>(pes_fn_1421B7D40, AddressOf(found.unknown_04)));
  }

  bool IsOneToTakeThemOn() {
    if (plans_.unknown_C4 == 1) {
      constexpr uint64_t kUnknownFlag37 = uint64_t{1} << 37;
      if (At<uint64_t>(Ask<uint64_t>(pes_fn_14124DAD0, info_) + kInfoFlags) & kUnknownFlag37) return true;
      if (he_.dribbling_grade >= 1) return true;
      if (At<uint32_t>(Ask<uint64_t>(pes_fn_14124DAD0, info_) + kInfoMoreFlags) & 2) return true;
    }
    return plans_.chosen >= 1 && plans_.chosen <= 3;
  }

  bool TakesThemOn() {
    if (!Ask<bool>(pes_fn_142130EE0, AddressOf(self_), AddressOf(self_.answer), t_, AddressOf(plans_.course))) return false;
    self_.answer.takes_them_on = 1;
    self_.takes_them_on = 1;
    return true;
  }

  // --- carrying it on

  // A cross planned and he is near the box: a chop towards the plan's place, if he is fast and the plan allows it.
  bool ChopsBeforeACross(const Numbers& n) {
    if (!IsNearTheBoxWithACross(n) || !PlanAllows() || !(Kmh() > n.fast_kmh)) return false;
    Set(kMoveOnTheSpot, kTrickBeforeACross, BearingFrom(from_, At<Vec3>(AddressOf(plans_) + kPlansTarget)));
    self_.answer.flag_11 = 1;
    return true;
  }

  // With a long ball planned, or a cross and he near the box, one way; else PES picks (it answers 4, 5 or 6).
  int HowToCarry(float weight, const Numbers& n) {
    if (plans_.chosen == kLongPlan || IsNearTheBoxWithACross(n)) return kCarry4;
    constexpr uint32_t kNoOption = 0xFF;
    return Ask<int>(pes_fn_14212F1C0, AddressOf(self_), t_, plans_.course, self_.way, weight, kNoOption);
  }

  void Carry(int move, float direction) { Set(kCarrying, move, direction); }

 private:
  // PES's own function keeps numbers in vector registers its callees must preserve: they save them on the stack, where a later callee reads what
  // it did not set itself (a byte of the answer's padding, 0x142130EE0). So they hold what PES has there.
  void Hold(int which, float value) { s_.xmm[which][0] = std::bit_cast<uint32_t>(value), s_.xmm[which][1] = 0; }
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  template <typename... Arguments>
  void Do(void (*function)(PesState&), Arguments... arguments) {
    CallFromPesFrame(s_, function, arguments...);
  }
  uint32_t Ticks(float seconds) {
    constexpr float kRound = 0.5f;
    return uint32_t(int64_t(Ask<float>(pes_fn_141E532D0) * seconds + kRound));
  }
  int LastEventOfKind7() { return At<int32_t>(Ask<uint64_t>(pes_fn_140A3E5D0, events_, 7, 0)); }
  float BearingFrom(const Vec3& from, const Vec3& to) { return At<float>(Ask<uint64_t>(pes_fn_140474C40, AddressOf(from), stack_ + kTemporary, AddressOf(to))); }
  float BearingTo(const Vec3& to) { return BearingFrom(At<Vec3>(motion_ + kMotionPosition), to); }
  float Kmh() { return Ask<float>(pes_fn_140477130, motion_); }
  const Pressed& Around() { return At<Pressed>(Ask<uint64_t>(pes_fn_14069A3E0, thought_.view + kViewPressure, uint32_t(0xFF))); }
  bool IsNearTheBoxWithACross(const Numbers& n) {
    return plans_.chosen == kCrossPlan && senses_.ball.x * he_.forward > At<float>(field_ + kFieldBoxLine) - n.near_the_box_m;
  }
  bool PlanAllows() {
    constexpr int kTheChosen = 10;
    return At<uint8_t>(Ask<uint64_t>(pes_fn_14211CB00, AddressOf(plans_), kTheChosen)) == 0;
  }
  // An answer PES's way: everything after the direction cleared.
  void Set(Act act, int move, float direction) {
    DribbleAnswer& a = self_.answer;
    a.act = act, a.move = move, a.direction = direction;
    a.unknown_10 = 0, a.flag_11 = 0, a.takes_them_on = 0;
  }

  PesState& s_;
  Dribbling& self_;
  DribbleAnswer& out_;
  const uint64_t t_, stack_;  // PES's stack pointer here
  Vec3& from_;                // where he stands, or the ball at his feet
  const Thought& thought_;
  const Himself& he_;
  const Senses& senses_;
  const Plans& plans_;
  uint64_t events_, match_, field_, ball_, motion_, info_, clip_;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfCarryingItOn(PesState& s) {
  Dribbling& self = At<Dribbling>(s.gpr[RCX]);
  DribbleAnswer& out = At<DribbleAnswer>(s.gpr[RDX]);
  const uint64_t t = s.gpr[R8];
  const uint64_t entry = s.gpr[RSP];
  uint64_t preserved[16 - kFirstPreserved][2];
  std::memcpy(preserved, &s.xmm[kFirstPreserved], sizeof(preserved));
  s.gpr[RSP] = entry - kFrame;
  Man he(s, self, out, At<Thought>(t), t, entry - kFrame);
  Dribble(he);
  s.gpr[RSP] = entry;
  std::memcpy(&s.xmm[kFirstPreserved], preserved, sizeof(preserved));
}

}  // namespace

PES_REPLACE(14212FE70, ThinkOfCarryingItOn, {s.gpr[RCX] + offsetof(Dribbling, unknown_29C), sizeof(Dribbling) - offsetof(Dribbling, unknown_29C)},
            {s.gpr[RDX], sizeof(DribbleAnswer)})
