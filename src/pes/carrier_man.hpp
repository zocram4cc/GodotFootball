// What several thoughts of the man on the ball ask of PES's match in the same way: where the men are and will be, and what is in the way. Base of the adapters of
// carrier_space, carrier_in_front and carrier_one_two.
#pragma once
#include <cmath>
#include <cstdint>

#include "angles.hpp"
#include "carrier_memory.hpp"
#include "pes_call.hpp"
#include "pes_names.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48A10) X(140A48A30) X(140A8F890) X(14063DE20) X(140477130) X(140458740) X(14063C560) X(140698CC0) X(140698D10) X(142139650) X(141E532D0) X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::carrier {

inline constexpr uint32_t kNobody = 255;
inline constexpr uint64_t kMotionFacing = 0x554, kMotionVelocity = 0x574, kMotionAction = 0x5D0;  // the velocity in metres a tick
inline constexpr uint64_t kFieldHalfLength = 0x00, kFieldGoalAreaHalfWidth = 0x14, kFieldBoxLine = 0x18, kFieldSpotLine = 0x20;  // 52.56, 9.16, 36.14 and 41.56 m
using pes::defence::kSpaceRunChance, pes::defence::kOneTwoRun;

// His answer: what to do, with whom and how.
struct Answer {
  int32_t act, unknown_04, receiver, how;
  uint8_t one_two, unknown_11, into_space, unknown_13[9];
};
static_assert(sizeof(Answer) == 28);
inline constexpr int kPass = 2;
enum How { kToFeet = 0, kHigh = 1, kThrough = 3 };

inline float Squared(float x, float z) { return z * z + x * x; }

class Man {
 protected:
  struct NoTickRate {};  // for a function of PES's that does not ask for the rate at its start
  Man(PesState& s, const Thought& t, NoTickRate)
      : s_(s), he_(*t.he), senses_(*t.senses), plans_(*t.plans), teams_(t.teams), view_(t.view), analysis_(At<uint64_t>(teams_ + kTeamsAnalysis)),
        passes_(At<Passes>(view_ + kViewPasses)), goal_(GoalOf(view_)), ticks_(0), ticks_s_(0) {}
  Man(PesState& s, const Thought& t) : Man(s, t, NoTickRate{}) {
    ticks_ = Call<uint32_t>(s, pes_fn_141E532E0);
    ticks_s_ = Call<float>(s, pes_fn_141E532D0);
  }

  uint32_t Me() const { return uint32_t(he_.player); }
  uint32_t Mate(int nth) const { return uint32_t(SideOf(Me()) * kTeamSize + nth); }
  static int Nth(uint32_t player) { return IsPlayer(player) ? int(player % kTeamSize) : 0; }
  int Others() const { return he_.side == 0; }
  int Way() const { return int(he_.forward); }

  uint64_t Motion(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  uint64_t Team(int side) { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side); }
  const Vec3& Place(uint32_t player) { return At<Vec3>(Motion(player) + kMotionPosition); }
  Vec3 PlaceIn(uint32_t player, uint32_t ticks) { return PlaceFrom(Motion(player), ticks); }
  static Vec3 PlaceFrom(uint64_t motion, uint32_t ticks) {
    const Vec3 &at = At<Vec3>(motion + kMotionPosition), &v = At<Vec3>(motion + kMotionVelocity);
    const float t = float(ticks);
    return {t * v.x + at.x, t * v.y + at.y, t * v.z + at.z};
  }
  int Action(uint32_t player) { return At<int32_t>(Motion(player) + kMotionAction); }
  float Kmh(uint32_t player) { return Call<float>(s_, pes_fn_140477130, Motion(player)); }
  // Where he runs to; where he looks, when he is slower than that.
  float RunsTo(uint32_t player) {
    constexpr float kSlowest_mPerS = 0.6944444f;  // 2.5 km/h; dividing gives another last bit
    return Call<float>(s_, pes_fn_140458740, Motion(player), kSlowest_mPerS / ticks_s_);
  }
  static float Turned(float from, float to) { return std::abs(Signed(Wrapped(to) - Wrapped(from))); }
  uint32_t TicksIn(float seconds) const {
    constexpr float kRound = 0.5f;
    return uint32_t(int64_t(ticks_s_ * seconds + kRound));
  }
  float SquaredTo(const Vec3& a, const Vec3& b) { return Call<float>(s_, pes_fn_140A8F890, AddressOf(a), AddressOf(b)); }
  // How far a place is beyond the line of the defence, seen from him; negative before it.
  float BeyondTheDefence(const Vec3& at) {
    constexpr uint64_t kViewDefence = 0x2B0;  // a line across the pitch: how far up it is at each z
    return he_.forward * at.x - he_.forward * Call<float>(s_, pes_fn_142139650, view_ + kViewDefence, at.z);
  }
  // Nobody of the other team in the way of so long and wide a lane, so many ticks ahead.
  bool IsFree(uint32_t player, const Vec3& from, float bearing, float length, float angle, float width, uint32_t ticks) {
    constexpr uint32_t kNobodyLeftOut = 0xFFFFFFFF;
    const float direction = Wrapped(bearing);
    return Call<bool>(s_, pes_fn_14063DE20, teams_, player, AddressOf(from), AddressOf(direction), length, angle, width, 0, ticks, 0, kNobodyLeftOut);
  }
  // How a mate will see the goal in so many ticks.
  Goal GoalSeenBy(uint32_t mate, uint32_t ticks) {
    struct alignas(16) {
      uint8_t bytes[0x60];
    } player;
    struct alignas(16) {
      uint8_t unknown_000[0x16C];
      Goal goal;
    } seen;
    constexpr uint64_t kViewOwnGoal = 0x10C;  // INF
    Call(s_, pes_fn_14063C560, AddressOf(player), teams_, mate);
    Call(s_, pes_fn_140698CC0, AddressOf(seen));
    const Vec3 then = PlaceIn(mate, ticks);
    Call(s_, pes_fn_140698D10, AddressOf(seen), teams_, AddressOf(player), AddressOf(then), view_ + kViewOwnGoal, 0);
    return seen.goal;
  }

  PesState& s_;
  const Himself& he_;
  const Senses& senses_;
  const Plans& plans_;
  uint64_t teams_, view_, analysis_;
  const Passes& passes_;
  const Goal& goal_;
  uint32_t ticks_;  // of a second
  float ticks_s_;
};

}  // namespace pes::carrier
