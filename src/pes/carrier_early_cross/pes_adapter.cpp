// Between PES's match and early_cross.hpp: the thought of an early cross (0x14212A2D0).
#include <cstdint>
#include <cstring>

#include <bit>
#include <cmath>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "early_cross.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30) X(140A4EE40) X(140A8F890) X(140A8F820) X(141E532E0) X(141E532D0) X(14063DE20) X(140458740) X(14063DAB0) \
  X(140A63950) X(14063E960) X(14063E830) X(142125BB0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

using pes::carrier_early_cross::Numbers;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0xE8;  // PES's stack below its caller's: what it calls runs there
// Where PES keeps what it lends to its callees, from its caller's stack pointer (the two angles lie in the caller's room for it).
constexpr uint64_t kPlaceBelow = 0x68, kTeamBearingAbove = 0x18, kRunBearingAbove = 0x20;
constexpr uint64_t kSensesWhereToCross = 0x72, kTeamHeading = 0x250, kTeamWantsItEarly = 0xB8A2;
constexpr uint64_t kThoughtLaneIsLookedAt = 0x3D;
constexpr uint32_t kCentringTargets = 7, kPinpointCrossingSkill = 14, kEarlyCrossStyle = 3, kNoMate = 0xFF;
constexpr int kShortPassing = 1, kHowEarlyCross = 2;

class Crosser {
 public:
  Crosser(PesState& s, uint64_t thought, Answer& answer, const Thought& t, uint64_t t_at, uint64_t entry)
      : s_(s), answer_(answer), t_(t), t_at_(t_at), entry_(entry), me_(uint32_t(t.he->player)), side_(me_ >= kTeamSize && me_ < kPlayers),
        lane_is_looked_at_(At<uint8_t>(thought + kThoughtLaneIsLookedAt)), field_(At<uint64_t>(Main() + kMainField)),
        team_(Ask<uint64_t>(pes_fn_140A48A30, Main(), side_)), motion_(Ask<uint64_t>(pes_fn_140A48A10, Main(), me_)) {}

  bool IsWhereToCrossFrom() const { return At<uint8_t>(AddressOf(*t_.senses) + kSensesWhereToCross) != 0; }  // INF
  bool HasTheBall() const { return t_.senses->has_the_ball != 0; }

  bool IsAnOpponentNearTheBall(const Numbers& n) {
    const uint32_t other = side_ < 2 ? side_ ^ 1 : 0;
    const uint32_t opponent = Ask<uint32_t>(pes_fn_140A4EE40, t_.teams, other, AddressOf(t_.senses->ball), 0);
    if (!IsPlayer(opponent)) return false;
    const uint64_t his = Ask<uint64_t>(pes_fn_140A48A10, Main(), opponent);
    PlaceIn(his, At<uint32_t>(t_.view + kViewPasses + offsetof(Passes, kick_frames)));  // where he is when the ball can leave
    return !(Ask<float>(pes_fn_140A8F890, AddressOf(t_.senses->ball), entry_ - kPlaceBelow) >= n.opponent_within_m * n.opponent_within_m);
  }

  // From the ball along his team's heading, as far as short of their goal.
  bool IsTheWayUpFree(const Numbers& n) {
    ticks_ = Ask<uint32_t>(pes_fn_141E532E0) >> 2;  // a quarter of a second
    const float half = At<float>(field_ + kFieldHalfLength);
    At<Vec3>(entry_ - kPlaceBelow) = {uint8_t(int(t_.he->forward)) == 1 ? half : -half, 0, 0};
    const float to_the_goal = Ask<float>(pes_fn_140A8F820, AddressOf(t_.senses->ball), entry_ - kPlaceBelow);
    At<float>(entry_ + kTeamBearingAbove) = pes::Wrapped(At<float>(team_ + kTeamHeading));
    At<Vec3>(entry_ - kPlaceBelow) = t_.senses->ball;
    Held held(s_);  // PES holds 360 and 0 in registers its callees save
    constexpr uint32_t kNobodyLeftOut = 0xFFFFFFFF;
    return Ask<bool>(pes_fn_14063DE20, t_.teams, me_, entry_ - kPlaceBelow, entry_ + kTeamBearingAbove, to_the_goal - n.short_of_the_goal_m,
                     n.way_angle_deg, n.way_width_m, 0, ticks_, 0, kNobodyLeftOut);
  }

  bool HasRoomWhereHeRuns(const Numbers& n) {
    constexpr float kSlowest_mPerS = 0.6944444179534912f;  // 2.5 km/h, as PES has it (2.5f / 3.6f is one step off)
    Held held(s_);
    const float bearing = Ask<float>(pes_fn_140458740, motion_, kSlowest_mPerS / Ask<float>(pes_fn_141E532D0));
    held.Release(7);  // PES has given that one back here
    At<float>(entry_ + kRunBearingAbove) = pes::Wrapped(bearing);
    PlaceIn(motion_, ticks_);
    return Ask<bool>(pes_fn_14063DAB0, t_.teams, me_, entry_ - kPlaceBelow, entry_ + kRunBearingAbove, n.room_m, n.room_angle_deg, 1, ticks_,
                     lane_is_looked_at_, 0xFFFFFFFF);
  }

  bool HisTeamWantsItEarly() const { return At<uint8_t>(team_ + kTeamWantsItEarly) != 0; }  // INF
  bool HasTeamOrderCentringTargets() { return Ask<bool>(pes_fn_140A63950, t_.teams, side_, kCentringTargets, 0xFF); }
  bool BuildsUpWithLongPasses() const { return t_.he->build_up != kShortPassing; }
  bool HasPinpointCrossing() { return Ask<bool>(pes_fn_14063E960, t_.teams, me_, kPinpointCrossingSkill); }
  bool IsAnEarlyCrosser() { return Ask<bool>(pes_fn_14063E830, t_.teams, me_, kEarlyCrossStyle); }

  bool FindsAManForTheCross() {
    mate_ = Ask<uint32_t>(pes_fn_142125BB0, t_at_, lane_is_looked_at_);
    return mate_ != kNoMate;
  }
  bool IsNearerTheBallThan(float metres) const {
    const Vec3 &at = At<Vec3>(motion_ + kMotionPosition), &ball = t_.senses->ball;
    return metres > std::sqrt(Squared(at.x - ball.x, at.z - ball.z));
  }
  void CrossEarly() { answer_.act = kPass, answer_.receiver = int32_t(mate_), answer_.how = kHowEarlyCross; }

 private:
  // PES's xmm6 = 360 and xmm7 = 0 across its calls here; put back as they were when done.
  class Held {
   public:
    explicit Held(PesState& s) : s_(s) {
      std::memcpy(saved_, &s.xmm[6], sizeof(saved_));
      s.xmm[6][0] = std::bit_cast<uint32_t>(360.0f), s.xmm[6][1] = 0;
      s.xmm[7][0] = 0, s.xmm[7][1] = 0;
    }
    void Release(int which) { std::memcpy(&s_.xmm[which], saved_[which - 6], sizeof(saved_[0])); }
    ~Held() { std::memcpy(&s_.xmm[6], saved_, sizeof(saved_)); }

   private:
    PesState& s_;
    uint64_t saved_[2][2];
  };

  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  // Where a man is in so many ticks, left where PES keeps it.
  void PlaceIn(uint64_t motion, uint32_t ticks) {
    const Vec3 &at = At<Vec3>(motion + kMotionPosition), &v = At<Vec3>(motion + kMotionVelocity);
    const float t = float(ticks);
    At<Vec3>(entry_ - kPlaceBelow) = {t * v.x + at.x, t * v.y + at.y, t * v.z + at.z};
  }

  PesState& s_;
  Answer& answer_;
  const Thought& t_;
  const uint64_t t_at_, entry_;
  const uint32_t me_, side_;
  const uint8_t lane_is_looked_at_;
  const uint64_t field_, team_, motion_;
  uint32_t ticks_ = 0, mate_ = kNoMate;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfCrossingEarly(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  Crosser he(s, s.gpr[RCX], At<Answer>(s.gpr[RDX]), At<Thought>(s.gpr[R8]), s.gpr[R8], entry);
  pes::carrier_early_cross::ThinkOfAnEarlyCross(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14212A2D0, ThinkOfCrossingEarly, {s.gpr[RDX], sizeof(Answer)})
