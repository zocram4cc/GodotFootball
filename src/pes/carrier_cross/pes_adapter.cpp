// Between PES's match and cross.hpp: the thought of a cross (0x142129590).
#include <cstdint>
#include <cstring>

#include <bit>
#include <cmath>

#include "../angles.hpp"

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "cross.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30) X(140A489F0) X(140A4C930) X(140A57800) X(140474C40) X(140A8F7C0) X(1421085B0) X(141587AA0) X(14063CD90) \
  X(1421B7D40) X(140A4EE40) X(140A8F890) X(142125AB0) X(140507740) X(141E532E0) X(142118D40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

using pes::carrier_cross::Numbers;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x188;  // PES's stack below its caller's: what it calls runs there
// What PES lends to its callees lies on its stack, at these places below its caller's stack pointer.
constexpr uint64_t kPoint = 0x138, kBearing = 0x128, kFrom = 0x108, kLane = 0xF8, kFound = 0xC8;
constexpr uint64_t kFieldUnknown10 = 0x10;  // metres; INF how far up the goal is aimed at
constexpr uint64_t kTeamMarks = 0x558, kInfoUnknown12A7 = 0x12A7, kMatchOnThePitch = 0x1748;
constexpr uint64_t kThoughtLaneIsLookedAt = 0x3D;
constexpr uint32_t kNoMate = 0xFF;
constexpr int kHowCross = 2;

struct Lane {
  Vec3 from;
  float bearing, length, angle, width;
};
struct Near {
  uint32_t player;
  float squared_distance;
};

class Crosser {
 public:
  Crosser(PesState& s, uint64_t thought, Answer& answer, const Thought& t, uint64_t t_at, uint64_t entry)
      : s_(s), answer_(answer), t_(t), t_at_(t_at), entry_(entry), me_(uint32_t(t.he->player)), side_(me_ >= kTeamSize && me_ < kPlayers),
        lane_is_looked_at_(At<uint8_t>(thought + kThoughtLaneIsLookedAt)), motion_(Ask<uint64_t>(pes_fn_140A48A10, Main(), me_)) {
    ball_x_ = At<Vec3>(Ask<uint64_t>(pes_fn_140A57800, At<uint64_t>(Main() + kMainBall))).x;
  }

  bool IsTheBallInHisOwnHalf() { return Ask<bool>(pes_fn_140A4C930, t_.teams, me_, ball_x_); }
  bool IsWhereToCrossFrom() const { return t_.senses->may_cross_early != 0; }  // INF
  bool HasTheBall() const { return t_.senses->has_the_ball != 0; }
  bool MeetsTheBall() const { return t_.senses->meets_the_ball != 0; }

  bool IsTurnedFromTheMiddle(float degrees) {
    At<Vec3>(entry_ - kPoint) = {At<Vec3>(motion_ + kMotionPosition).x, 0, 0};
    float to_the_middle;
    {
      const Held held(s_, 7, 0);  // PES holds these in registers its callees save, here and below
      to_the_middle = At<float>(Ask<uint64_t>(pes_fn_140474C40, motion_ + kMotionPosition, entry_ - kBearing, entry_ - kPoint));
    }
    return std::abs(pes::Signed(to_the_middle - t_.senses->facing)) > degrees;
  }

  // In a lane from a metre before the ball towards their goal.
  bool IsSomebodyRightInTheWay(const Numbers& n) {
    const Held held(s_, 6, 1);
    constexpr float kAhead_m = 1;
    Vec3& from = At<Vec3>(entry_ - kFrom);
    from = t_.senses->ball;
    At<Vec3>(entry_ - kPoint) = {t_.he->forward * At<float>(At<uint64_t>(Main() + kMainField) + kFieldUnknown10), 0, 0};
    Ask<uint64_t>(pes_fn_140474C40, entry_ - kFrom, entry_ - kBearing, entry_ - kPoint);
    Do(pes_fn_140A8F7C0, entry_ - kFrom, entry_ - kBearing, kAhead_m);
    const uint64_t found = entry_ - kFound;
    Do(pes_fn_1421085B0, found + 4);
    At<uint32_t>(found) = 0xFF;
    Do(pes_fn_141587AA0, found + 4);
    At<Lane>(entry_ - kLane) = {from, At<float>(entry_ - kBearing), n.lane_length_m, n.lane_angle_deg, n.lane_width_m};
    Do(pes_fn_14063CD90, found, t_.teams, me_, Other(), entry_ - kLane, 0, 0, 0, uint32_t(0xFFFFFFFF));
    return Ask<uint32_t>(pes_fn_1421B7D40, found + 4) != 0;
  }

  bool IsAnOpponentAtTheBall(const Numbers& n) {
    const Held held(s_, 6, 1);
    const uint32_t opponent = Ask<uint32_t>(pes_fn_140A4EE40, t_.teams, Other(), AddressOf(t_.senses->ball), 0);
    if (!IsPlayer(opponent)) return false;
    PlaceIn(Ask<uint64_t>(pes_fn_140A48A10, Main(), opponent), At<uint32_t>(t_.view + kViewPasses + offsetof(Passes, kick_frames)));
    return !(Ask<float>(pes_fn_140A8F890, AddressOf(t_.senses->ball), entry_ - kPoint) >= n.opponent_within_m * n.opponent_within_m);
  }

  bool FindsAManForTheCross() {
    const Held held(s_, 6, 1);
    mate_ = Ask<uint32_t>(pes_fn_142125AB0, t_at_, lane_is_looked_at_);
    return mate_ != kNoMate;
  }
  void Cross() {
    const Held held(s_, 6, 1);
    answer_.act = kPass, answer_.receiver = int32_t(mate_), answer_.how = kHowCross;
    mate_info_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), mate_);
    mate_motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), mate_);
  }

  // Whether the man of theirs who marks him, near him, is shorter by much. PES takes the marker by his place in the distance list.
  bool IsTallerThanHisMarker(const Numbers& n) {
    const float near_enough = n.marker_within_m * n.marker_within_m;
    const Held held(s_, 6, near_enough);
    const uint64_t near = Ask<uint64_t>(pes_fn_140507740, At<uint64_t>(t_.teams + kTeamsAnalysis), mate_);  // the other side by distance to him
    const uint32_t other = Other();
    for (int i = 0; i < kTeamSize; ++i) {
      const Near& entry = At<Near>(near + (other < 2 ? uint64_t(other * kTeamSize + i) * sizeof(Near) : 0));
      if (!IsPlayer(entry.player) || entry.squared_distance > near_enough) break;
      if (At<uint8_t>(At<uint64_t>(Main() + kMainMatch) + kMatchOnThePitch + entry.player) == 0) continue;
      const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), other);
      if (mate_ != At<uint32_t>(team + kTeamMarks + 4 * i)) continue;
      const uint64_t marker = Ask<uint64_t>(pes_fn_140A489F0, Main(), entry.player);
      if (At<uint8_t>(mate_info_ + kInfoUnknown12A7) >= At<uint8_t>(marker + kInfoUnknown12A7) + n.taller_by) return true;
    }
    return false;
  }
  void AimAtHisHead() { answer_.unknown_11 = 1; }
  bool IsAimedAtHisHead() const { return answer_.unknown_11 != 0; }

  bool WillTheManBeNear(float metres) {
    const Held held(s_, 6, 100);
    PlaceIn(mate_motion_, Ask<uint32_t>(pes_fn_141E532E0) >> 1);  // half a second on
    return !(Ask<float>(pes_fn_140A8F890, AddressOf(t_.senses->ball), entry_ - kPoint) > metres * metres);
  }
  bool IsTheManFartherUp(float metres) const {
    const float way = t_.he->forward;
    return way * At<Vec3>(mate_motion_ + kMotionPosition).x - way * At<Vec3>(motion_ + kMotionPosition).x > metres;
  }
  bool HasAPassIntoSpaceOfHisOwn() {
    const Held held(s_, 6, 100);
    const uint32_t number = IsPlayer(me_) ? me_ % kTeamSize : 0;
    return At<PassTo>(Ask<uint64_t>(pes_fn_142118D40, t_.view + kViewPasses, number)).openness != 0;
  }
  void SendHimIntoSpace() { answer_.into_space = 1; }

 private:
  class Held {
   public:
    Held(PesState& s, int which, float value) : s_(s), which_(which) {
      std::memcpy(saved_, &s.xmm[which], sizeof(saved_));
      s.xmm[which][0] = std::bit_cast<uint32_t>(value), s.xmm[which][1] = 0;
    }
    ~Held() { std::memcpy(&s_.xmm[which_], saved_, sizeof(saved_)); }

   private:
    PesState& s_;
    const int which_;
    uint64_t saved_[2];
  };

  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  template <typename... Arguments>
  void Do(void (*function)(PesState&), Arguments... arguments) {
    CallFromPesFrame(s_, function, arguments...);
  }
  uint32_t Other() const { return side_ <= 1 ? uint32_t(side_ == 0) : 0; }
  void PlaceIn(uint64_t motion, uint32_t ticks) {
    const Vec3 &at = At<Vec3>(motion + kMotionPosition), &v = At<Vec3>(motion + kMotionVelocity);
    const float t = float(ticks);
    At<Vec3>(entry_ - kPoint) = {t * v.x + at.x, t * v.y + at.y, t * v.z + at.z};
  }

  PesState& s_;
  Answer& answer_;
  const Thought& t_;
  const uint64_t t_at_, entry_;
  const uint32_t me_, side_;
  const uint8_t lane_is_looked_at_;
  const uint64_t motion_;
  float ball_x_ = 0;
  uint64_t mate_info_ = 0, mate_motion_ = 0;
  uint32_t mate_ = kNoMate;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfCrossing(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  Crosser he(s, s.gpr[RCX], At<Answer>(s.gpr[RDX]), At<Thought>(s.gpr[R8]), s.gpr[R8], entry);
  pes::carrier_cross::ThinkOfACross(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(142129590, ThinkOfCrossing, {s.gpr[RDX], sizeof(Answer)})
