// Between PES's match and forward.hpp: the thought of a pass forward (0x14212A700 with 0x142125C80, 0x142127FF0, 0x142124CC0).
#include <algorithm>
#include <cmath>
#include <cstdint>

#include "../angles.hpp"
#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "forward.hpp"

#define PES_FUNCTIONS(X)                                                                                                                          \
  X(140A48A10) X(140A489F0) X(140A48910) X(14124DAD0) X(140A714C0) X(140587E70) X(140A63950) X(140A8F890) X(140474C40) X(140A8F7C0) X(14063E010) \
  X(14063E270) X(14063E140) X(14063DAB0) X(14063E960) X(14063E890) X(140A4C8E0) X(140A4E250) X(140439FE0) X(140439EF0) X(140477130) X(140A58320)  \
  X(140A3E190) X(140A62FE0) X(140A60300) X(142128C10) X(142124950) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::carrier_forward;
using pes::AngleBetween;
using pes::At;
using pes::CallFromPesFrame;
using pes::StackRoom;
using pes::Signed;

enum { RCX = 1, RDX = 2, R8 = 8 };

constexpr uint32_t kNobody = 255;
constexpr uint64_t kFieldHalfLength = 0x00, kFieldGoalAreaHalfWidth = 0x14, kFieldBoxLine = 0x18;
constexpr uint64_t kMotionPosition = 0x55C, kMotionFacing = 0x554, kMotionAction = 0x5D0;
constexpr uint64_t kGiftLowPass = 0x1B;
constexpr int kOneTouchPass = 12;
constexpr uint64_t kViewInDanger = 0x31C1;

struct Answer {
  int32_t act, unknown_04, receiver, how;
  uint8_t one_two, unknown_11, into_space, unknown_13[9];
};
static_assert(sizeof(Answer) == 28);
constexpr int kPass = 2;
enum How { kToFeet = 0, kHigh = 1, kThrough = 3 };

class Forward {
 public:
  Forward(PesState& s, const Thought& t, uint8_t lane_is_looked_at)
      : s_(s), thought_(t), he_(*t.he), senses_(*t.senses), plans_(*t.plans), teams_(t.teams), view_(t.view), analysis_(At<uint64_t>(teams_ + kTeamsAnalysis)),
        passes_(At<Passes>(view_ + kViewPasses)), motion_(Motion(he_.player)), stage_(At<int32_t>(t.attack + 0x08)), lane_is_looked_at_(lane_is_looked_at) {
    const uint64_t gifts = CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), he_.player));
    const bool one_touch = CallFromPesFrame<bool>(s, pes_fn_14063E960, teams_, he_.player, kOneTouchPass);
    passer_ = {.has_the_ball = senses_.has_the_ball != 0,
               .has_one_touch_pass = (At<uint32_t>(gifts + 0x40) >> kOneTouchPass & 1) != 0,
               .has_time = PressureOnTheCarrier(view_).room > 1,
               .low_pass = uint8_t(At<uint8_t>(gifts + kGiftLowPass) + (one_touch ? n_.one_touch_pass_adds : 0))};
  }

  void Think(Answer& answer) {
    if ((!senses_.has_the_ball && PressureOnTheCarrier(view_).room >= 2) || GoalOf(view_).IsClose()) return;
    if (const uint32_t mate = ToFeet(); mate != kNobody) {
      answer.act = kPass, answer.receiver = int32_t(mate), answer.how = kToFeet;
      const uint64_t thought = AddressOf(thought_);
      if (CallFromPesFrame<bool>(s_, pes_fn_142128C10, thought) && CallFromPesFrame<bool>(s_, pes_fn_142124950, thought, mate)) answer.one_two = 1;
      return;
    }
    if (!IsPlayer(he_.player) || !(OwnGoalSquared(he_.player) > n_.from_own_goal)) return;
    if (const uint32_t mate = IntoSpace(); mate != kNobody) {
      answer.act = kPass, answer.receiver = int32_t(mate), answer.how = kThrough, answer.into_space = 1;
      return;
    }
    if (stage_ != 1 && stage_ != 2) return;
    if (const uint32_t mate = ByAHighBall(); mate != kNobody) answer.act = kPass, answer.receiver = int32_t(mate), answer.how = kHigh;
  }

 private:
  static constexpr const Numbers& n_ = kPes;

  uint64_t Motion(uint32_t player) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  uint64_t Gifted(uint32_t player) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), player); }
  const Vec3& Place(uint32_t player) { return At<Vec3>(Motion(player) + kMotionPosition); }
  uint32_t Mate(int nth) const { return uint32_t(he_.side * kTeamSize + nth); }
  int Others() const { return he_.side == 0; }
  int Way() const { return int(he_.forward); }
  float Kmh(uint64_t motion) { return CallFromPesFrame<float>(s_, pes_fn_140477130, motion); }
  float OwnGoalSquared(uint32_t player) { return CallFromPesFrame<float>(s_, pes_fn_140587E70, analysis_, Way(), player); }
  float Bearing(const Vec3& from, const Vec3& to) {
    float bearing;
    CallFromPesFrame(s_, pes_fn_140474C40, AddressOf(from), AddressOf(bearing), AddressOf(to));
    return bearing;
  }
  bool IsFarther(uint32_t mate, uint32_t than) { return he_.forward * Place(than).x < he_.forward * Place(mate).x; }

  bool IsWorthIt(uint32_t mate, const PassTo& pass, bool into_space) {
    if (mate == uint32_t(he_.player)) return false;
    constexpr int kAnyValue = 255;
    const bool plays_short = CallFromPesFrame<bool>(s_, pes_fn_140A63950, teams_, he_.side, n_.worth.team_instruction, kAnyValue);
    return IsWorthALook(CallFromPesFrame<float>(s_, pes_fn_140A8F890, AddressOf(senses_.ball), AddressOf(pass.to)),
                        {.to_mate = Bearing(senses_.ball, pass.to), .attack = he_.heading, .his = into_space ? he_.heading : plans_.course}, plays_short);
  }

  // --- To his feet

  uint32_t ToFeet() {
    uint32_t best = kNobody;
    for (int nth = 0; nth < kTeamSize; ++nth) {
      const uint32_t mate = Mate(nth);
      const PassTo& pass = passes_.to_feet[nth];
      if (passes_.mate[nth] != kCanGetIt || !IsWorthIt(mate, pass, false) || !IsGoodToFeet(mate, pass)) continue;
      if (CallFromPesFrame<bool>(s_, pes_fn_14063E890, teams_, mate, n_.to_feet.style_at_once)) return mate;
      if (best == kNobody || IsFarther(mate, best)) best = mate;
    }
    return best;
  }

  bool IsGoodToFeet(uint32_t mate, const PassTo& pass) {
    const auto& n = n_.to_feet;
    const Vec3& at = Place(mate);
    if (std::abs(Signed(pass.direction - plans_.course)) > n.off_course) {
      if (HasOpponents() && NearestOpponentSquared() > n.opponent_nearer_than * n.opponent_nearer_than) return false;
      if (!senses_.has_the_ball && pass.distance > n.off_course_distance) return false;
    }
    if (!At<uint8_t>(view_ + kViewInDanger) && pass.difficulty > n.difficulty) return false;
    int needed = OpennessNeeded(stage_, pass.from_attack, CallFromPesFrame<bool>(s_, pes_fn_140A4C8E0, teams_, mate));
    const Vec3 own_goal = {int8_t(Way()) != -1 ? -FieldAt(kFieldHalfLength) : FieldAt(kFieldHalfLength), 0, 0};
    if (CallFromPesFrame<float>(s_, pes_fn_140A8F890, AddressOf(pass.to), AddressOf(own_goal)) < n.near_own_goal * n.near_own_goal) needed = n.open_near_own_goal;
    if (pass.openness < needed) return false;
    if (NeedsAStrip(mate, at) && !IsStripFree(pass)) return false;
    const bool in_front_of_goal = CallFromPesFrame<bool>(s_, pes_fn_14063E010, teams_, mate, 0) && CallFromPesFrame<bool>(s_, pes_fn_14063E270, teams_, mate, 0);
    if (!in_front_of_goal && IsMarked(mate)) return false;
    if (std::abs(senses_.ball.x - pass.to.x) > n.along_the_pitch) return false;
    constexpr float kRound = 0.5f;
    const int crowd = CallFromPesFrame<uint8_t>(s_, pes_fn_140A4E250, teams_, mate, in_front_of_goal ? n.crowd_within_in_front_of_goal : n.crowd_within,
                                    int64_t(CallFromPesFrame<float>(s_, pes_fn_141E532D0) * n.crowd_ahead_s + kRound));
    if (crowd >= (he_.forward * at.x < 0 ? n.crowd_in_own_half : n.crowd)) return false;
    if (pass.distance < n.near && !CanTakeIt(ReceiverAt(mate, pass))) return false;
    if (!senses_.has_the_ball && ComesFrom(mate)) return false;
    return !(pass.from_his_facing >= TurnAllowed(passer_, pass.distance));
  }

  uint64_t OpponentsByDistance() const { return view_ + 0x2128 + 0x58 * Others(); }
  bool HasOpponents() const { return At<uint8_t>(view_ + 0x21D8 + Others()) != 0; }
  float NearestOpponentSquared() const { return At<float>(OpponentsByDistance() + 4); }

  bool NeedsAStrip(uint32_t mate, const Vec3& at) {
    const auto& n = n_.to_feet;
    if (stage_ == 0 || stage_ == 1 || OwnGoalSquared(mate) < n.strip_always_within * n.strip_always_within) return true;
    constexpr uint64_t kLastLine = 0x40, kOfASide = 0x14;  // of each side
    return std::abs(At<float>(analysis_ + kLastLine + he_.side * kOfASide) - at.x) < n.strip_near_last_line;
  }
  // Seen from the mate back to the ball.
  bool IsStripFree(const PassTo& pass) {
    const auto& n = n_.to_feet;
    constexpr uint32_t kNobodyLeftOut = 0xFFFFFFFF;
    constexpr float kRound = 0.5f;
    Vec3 end = senses_.ball;
    CallFromPesFrame(s_, pes_fn_140A8F7C0, AddressOf(end), AddressOf(pass.direction), pass.distance);
    const float back = Bearing(end, senses_.ball);
    return CallFromPesFrame<bool>(s_, pes_fn_14063DAB0, teams_, he_.player, AddressOf(end), AddressOf(back), std::clamp(pass.distance * n.strip_part, n.strip_least, n.strip_most),
                      n.strip_angle, 0, uint32_t(int64_t(CallFromPesFrame<float>(s_, pes_fn_141E532D0) * n.strip_ahead_s + kRound)), lane_is_looked_at_, kNobodyLeftOut);
  }

  bool IsMarked(uint32_t mate) {
    const auto& n = n_.to_feet;
    constexpr uint64_t kDistances = 0x22E4C, kOfAMan = 200, kOfASide = 0x58;  // for every man all others, squared, nearest first
    const uint64_t list = int32_t(mate) < 22 ? kOfAMan * uint64_t(int64_t(int32_t(mate))) : 0;  // from 22 on man 0's, as PES
    const uint64_t nearest = analysis_ + kDistances + list + kOfASide * Others();
    const uint32_t opponent = At<uint32_t>(nearest);
    if (!IsPlayer(opponent)) return false;
    float room = n.room_else;
    if (CallFromPesFrame<bool>(s_, pes_fn_14063E140, teams_, opponent, 0)) room = n.room_near_own_goal;
    else if (stage_ == 0 || (stage_ == 1 && OwnGoalSquared(mate) < n.at_the_back_within * n.at_the_back_within)) room = n.room_at_the_back;
    return At<float>(nearest + 4) < room * room;
  }

  Receiver ReceiverAt(uint32_t mate, const PassTo& pass) {
    const uint64_t motion = Motion(mate);
    constexpr int kStuck[] = {29, 31};  // INF: PES's actions of these numbers
    const int action = At<int32_t>(motion + kMotionAction);
    return {.distance = pass.distance,
            .turned_from_ball = AngleBetween(CallFromPesFrame<float>(s_, pes_fn_140439FE0, analysis_, mate, he_.player), At<float>(motion + kMotionFacing)),
            .speed = Kmh(motion),
            .marked_by = CallFromPesFrame<int>(s_, pes_fn_140A58320, Gifted(mate)),
            .is_stuck = action >= kStuck[0] && action <= kStuck[1]};
  }

  // The mate has just passed it to him.
  bool ComesFrom(uint32_t mate) {
    const uint64_t event = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(teams_ + kTeamsBallEvents), 0);
    const uint32_t kind = At<uint32_t>(event);
    constexpr uint32_t kLastPass = 3, kEvent16 = 16;
    if ((kind < 1 || kind > kLastPass) && kind != kEvent16) return false;
    const uint64_t man = CallFromPesFrame<uint64_t>(s_, pes_fn_140A62FE0, teams_, mate);
    return CallFromPesFrame<bool>(s_, pes_fn_140A60300, event + 4, AddressOf(man));
  }

  // --- Into the space ahead of him

  uint32_t IntoSpace() {
    uint32_t best = kNobody;
    for (int nth = 0; nth < kTeamSize; ++nth) {
      const uint32_t mate = Mate(nth);
      const PassTo& pass = passes_.into_space[nth];
      if (passes_.mate[nth] != kCanGetIt || !IsWorthIt(mate, pass, true) || !IsGoodIntoSpace(mate, pass)) continue;
      // PES weighs who is nearer to the middle, but takes the later one either way
      if (best == kNobody) {
        best = mate;
      } else if (const float z = std::abs(Place(mate).z), other = std::abs(Place(best).z); z > other || z < other) {
        best = mate;
      }
    }
    return best;
  }

  bool IsGoodIntoSpace(uint32_t mate, const PassTo& pass) {
    const auto& n = n_.into_space;
    if (pass.distance < n.nearest) return false;
    if (pass.distance > (pass.from_his_facing > n.behind && pass.openness < n.open_enough ? n.farthest_behind : n.farthest)) return false;
    const float up = he_.forward * pass.to.x;
    if (up > he_.forward * passes_.offside_line || up > FieldAt(kFieldBoxLine)) return false;
    const Vec3& at = At<Vec3>(motion_ + kMotionPosition);
    const float x = at.x - pass.to.x, z = at.z - pass.to.z;
    const float bearing = CallFromPesFrame<float>(s_, pes_fn_140439EF0, AddressOf(at), AddressOf(pass.to));
    if (AngleBetween(bearing, senses_.facing) >= TurnAllowedIntoSpace(passer_, std::sqrt(z * z + x * x), Kmh(motion_))) return false;
    return MateGetsThere(mate, pass);
  }
  bool MateGetsThere(uint32_t mate, const PassTo& pass) {
    const auto& n = n_.into_space;
    const auto& opponents = pass.men[Others()];
    if (!IsPlayer(uint32_t(opponents[0].player))) return true;
    const auto distance = [&](uint32_t player) { return At<float>(AddressOf(pass.men) + 8 * (SideOf(player) * kTeamSize + pass.place[player]) + 4); };
    const float nearest = distance(uint32_t(opponents[0].player));
    if (nearest < n.nobody_within || distance(mate) > nearest - n.nearer_by) return false;
    int near = 0;
    while (near < pass.men_count[Others()] && IsPlayer(uint32_t(opponents[near].player)) && !(opponents[near].distance > n.crowd_within)) ++near;
    return near < n.crowd;
  }

  // --- By a high ball

  uint32_t ByAHighBall() {
    const auto& n = n_.high;
    constexpr int kAhead = 3, kBack = 1, kAttackFromWide = 3;  // INF, the last
    uint32_t best = kNobody;
    for (int nth = 0; nth < kTeamSize; ++nth) {
      const uint32_t mate = Mate(nth);
      const PassTo& pass = passes_.to_feet[nth];
      if (passes_.mate[nth] != kCanGetIt || !IsWorthIt(mate, pass, false)) continue;
      if (pass.distance < n.distance.from || pass.distance > n.distance.to || pass.side != kAhead || pass.way == kBack) continue;
      const float z = Place(mate).z;
      if (plans_.unknown_C4 == kAttackFromWide && std::abs(z) > FieldAt(kFieldGoalAreaHalfWidth) && !(0 > At<Vec3>(motion_ + kMotionPosition).z) != !(0 > z)) continue;
      const Pressed& pressed = PressureOn(view_, nth);
      if (pass.openness != 0 || !pressed.opponent[0].counts) continue;
      if (!(RoomForAHighBall(pass.distance) < pressed.opponent[0].distance) || pressed.room <= n.room) continue;
      if (best == kNobody || IsFarther(mate, best)) best = mate;
    }
    return best;
  }

  PesState& s_;
  const Thought& thought_;
  const Himself& he_;
  const Senses& senses_;
  const Plans& plans_;
  uint64_t teams_, view_, analysis_;
  const Passes& passes_;
  uint64_t motion_;
  int stage_;
  uint8_t lane_is_looked_at_;
  Passer passer_;
};

// (PES's thought of a pass forward, room for the answer, what he knows)
void ThinkOfAPassForward(PesState& s) {
  const StackRoom room(s, 0xE8);
  constexpr uint64_t kLaneIsLookedAt = 0x3D;
  Answer& answer = At<Answer>(s.gpr[RDX]);
  const Thought& thought = At<Thought>(s.gpr[R8]);
  Forward(s, thought, At<uint8_t>(s.gpr[RCX] + kLaneIsLookedAt)).Think(answer);
}

}  // namespace

PES_REPLACE(14212A700, ThinkOfAPassForward, {s.gpr[RDX], sizeof(Answer)})
