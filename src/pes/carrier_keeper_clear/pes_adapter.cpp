// Between PES's match and keeper_clear.hpp: the goalkeeper's thought of getting rid of the ball (0x142132B40).
#include <cstdint>
#include <cstring>

#include <cmath>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "keeper_clear.hpp"

#define PES_FUNCTIONS(X) X(141E5D4C0) X(140A48A30) X(140A48A10) X(140A489F0) X(140A4EE40) X(140A62780) X(140A8F890) X(141F9C3B0) X(140A3E840) X(141E532E0) X(140A3BFC0) X(142108630) X(140439F50) X(141E532D0) X(140458740) X(14043A0A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
using pes::carrier_keeper_clear::Numbers;

constexpr uint64_t kFrame = 0x98;               // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kBall = 0x20, kGoal = 0x30;  // where on it PES keeps what it lends to its callees
constexpr uint64_t kMainUnknown400 = 0x400, kTeamHeading = 0x250, kAnalysisShield = 0x251FC, kInfoHeadsFor = 0x12B0;
constexpr uint32_t kNote = 0x22;
constexpr int kClearance = 5, kShielding = 6;

class Keeper {
 public:
  Keeper(PesState& s, Answer& answer, const Thought& t, uint64_t entry)
      : s_(s), answer_(answer), t_(t), entry_(entry), me_(uint32_t(t.he->player)), side_(me_ >= kTeamSize && me_ < kPlayers) {}

  void NoteTheThought() { Do(pes_fn_141E5D4C0, t_.unknown_10, kNote); }  // OPEN what it notes
  bool FindTheOpponentNearestTheBall() {
    match_ = At<uint64_t>(Main() + kMainMatch);
    events_ = At<uint64_t>(t_.teams + kTeamsBallEvents);
    team_ = Ask<uint64_t>(pes_fn_140A48A30, Main(), side_);
    At<Vec3>(Stack() + kBall) = t_.senses->ball;
    opponent_ = Ask<uint32_t>(pes_fn_140A4EE40, t_.teams, Other(), Stack() + kBall, 0);
    return IsPlayer(opponent_);
  }
  bool IsPressed(const Numbers& n) {
    const Vec3& him = At<Vec3>(Ask<uint64_t>(pes_fn_140A48A10, Main(), opponent_) + kMotionPosition);
    const Vec3& ball = At<Vec3>(Stack() + kBall);
    squared_ = Squared(ball.x - him.x, ball.z - him.z);
    const uint64_t goal = Ask<uint64_t>(pes_fn_140A62780, Stack() + kGoal, t_.teams, side_);
    const float from_goal = Ask<float>(pes_fn_140A8F890, goal, Stack() + kBall);
    const float within = n.near_his_goal_m * n.near_his_goal_m > from_goal ? n.pressed_within_near_m : n.pressed_within_m;
    return within * within > squared_;
  }
  // An object of the match's (+0x400 of PES's main) allows it, with the ball at his feet.
  bool MayTakeHisTime() {
    const uint64_t caller = At<uint64_t>(Main() + kMainUnknown400);
    return caller && Ask<bool>(pes_fn_141F9C3B0, caller) && t_.senses->has_the_ball != 0;
  }
  bool HasHeldItAWhile() {  // a second since the last event
    const uint32_t ticks = Ask<uint32_t>(pes_fn_140A3E840, events_, 0);
    return ticks > Ask<uint32_t>(pes_fn_141E532E0);
  }
  int MenOfHisSideOnThePitch() { return Ask<uint8_t>(pes_fn_140A3BFC0, match_, side_); }
  void ClearUpTheField() {
    answer_.act = kClearance;
    std::memcpy(&answer_.receiver, &At<float>(team_ + kTeamHeading), sizeof(float));  // a clearance keeps its direction where a pass keeps the mate
  }
  void Clear() {
    answer_.act = kClearance;
    const float direction = Ask<float>(pes_fn_142108630, t_.teams, me_, 0);
    std::memcpy(&answer_.receiver, &direction, sizeof(direction));
  }
  bool HasTheBall() const { return t_.senses->has_the_ball != 0; }
  bool AnalysisAllowsShielding() const {  // INF
    return At<uint8_t>(At<uint64_t>(t_.teams + kTeamsAnalysis) + kAnalysisShield + side_) != 0;
  }
  bool MustShield(const Numbers& n) {
    const uint64_t info = Ask<uint64_t>(pes_fn_140A489F0, Main(), opponent_), motion = Ask<uint64_t>(pes_fn_140A48A10, Main(), opponent_);
    if (!(n.shielding_within_m * n.shielding_within_m > squared_)) return false;
    const Vec3 &to = At<Vec3>(info + kInfoHeadsFor), &at = At<Vec3>(motion + kMotionPosition);
    constexpr float kMoving_m = 1;
    if (!(Squared(to.x - at.x, to.z - at.z) > kMoving_m)) return false;
    const float line = Ask<float>(pes_fn_140439F50, At<uint64_t>(t_.teams + kTeamsAnalysis), opponent_);
    constexpr float kSlowest_mPerS = 0.6944444179534912f;  // 2.5 km/h, as PES has it (2.5f / 3.6f is one step off)
    const float runs = Ask<float>(pes_fn_140458740, motion, kSlowest_mPerS / Ask<float>(pes_fn_141E532D0));
    return std::abs(Ask<float>(pes_fn_14043A0A0, runs, line)) > n.shield_clear_of_deg;
  }
  void Shield() { answer_.act = kShielding; }  // INF

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  template <typename... Arguments>
  void Do(void (*function)(PesState&), Arguments... arguments) {
    CallFromPesFrame(s_, function, arguments...);
  }
  uint64_t Stack() const { return entry_ - kFrame; }
  uint32_t Other() const { return side_ < 2 ? side_ ^ 1 : 0; }

  PesState& s_;
  Answer& answer_;
  const Thought& t_;
  const uint64_t entry_;
  const uint32_t me_, side_;
  uint64_t match_ = 0, events_ = 0, team_ = 0;
  uint32_t opponent_ = 0;
  float squared_ = 0;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfGettingRid(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Keeper he(s, At<Answer>(s.gpr[RDX]), At<Thought>(s.gpr[R8]), entry);
  s.gpr[RSP] = entry - kFrame;
  pes::carrier_keeper_clear::ThinkOfClearing(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(142132B40, ThinkOfGettingRid, {s.gpr[RDX], sizeof(Answer)})
