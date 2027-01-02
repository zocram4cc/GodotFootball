// What the defending adapters ask of PES's match, by PES's own functions.
#pragma once
#include <cmath>

#include "defence_memory.hpp"

#define PES_FUNCTIONS(X)                                                                                                                         \
  X(140A48A30) X(140A48A10) X(140A48910) X(140A489F0) X(140A627E0) X(140A62EA0) X(140A62690) X(140A63950) X(140A62180) X(140A53F90) X(140479470) \
  X(140A3E190) X(140A6CF70) X(140A57800) X(140A57450) X(14046F230) X(140439E50) X(140439EF0) X(140458740) X(140477130) X(14124DAD0) X(141E532E0) \
  X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::defence {

inline float SquaredBetween(const Vec3& a, const Vec3& b) {  // over the ground
  const float x = a.x - b.x, z = a.z - b.z;
  return z * z + x * x;
}
inline float Between(const Vec3& a, const Vec3& b) { return std::sqrt(SquaredBetween(a, b)); }

// The match as a team sees it: `side` defends.
class Match {
 public:
  Match(PesState& s, uint64_t teams, int side)
      : s_(s), teams_(teams), side_(side), analysis_(At<uint64_t>(teams + kTeamsAnalysis)), match_(At<uint64_t>(Main() + kMainMatch)), ball_(At<uint64_t>(Main() + kMainBall)) {}

 protected:
  static constexpr uint32_t kAnybody = 255;
  static constexpr uint64_t kEventBy = 0x04, kEventFrame = 0x10, kEventRestart = 0x1C;

  uint64_t TeamOf(int side) { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side); }
  uint64_t Body(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  uint64_t Think(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A489F0, Main(), player); }
  uint64_t Gifts(uint32_t player) { return Call<uint64_t>(s_, pes_fn_14124DAD0, Think(player)); }  // abilities, skills, playing styles
  const Running& MotionOf(uint32_t player) { return At<Running>(Call<uint64_t>(s_, pes_fn_140A48910, Main(), player)); }
  static const Vec3& PositionOf(uint64_t body) { return At<Vec3>(body + kMotionPosition); }
  const Vec3& Position(uint32_t player) { return PositionOf(Body(player)); }
  static float Facing(uint64_t body) { return At<float>(body + kMotionFacing); }
  float Course(uint64_t body) {  // where he runs, or looks if he is slower than this
    constexpr float kMetresPerSecond = 0.6944444f;
    return Call<float>(s_, pes_fn_140458740, body, kMetresPerSecond / FpsAsFloat());
  }
  float Speed(uint64_t body) { return Call<float>(s_, pes_fn_140477130, body); }  // km/h

  uint32_t LastTouch() { return Call<uint32_t>(s_, pes_fn_140A627E0, teams_, 0); }  // who has the ball, or 255
  uint64_t Events() const { return At<uint64_t>(teams_ + kTeamsBallEvents); }
  uint64_t Event(int nth) { return Call<uint64_t>(s_, pes_fn_140A3E190, Events(), nth); }  // of the ball, 0 the last
  uint32_t EventBy(uint64_t event) { return PlayerOf(At<uint64_t>(event + kEventBy)); }
  uint32_t PlayerOf(uint64_t name) { return Call<uint32_t>(s_, pes_fn_140A62EA0, teams_, name); }
  static bool IsStrike(int event) {  // a pass or a shot
    constexpr int kFirst = 1, kLast = 3, kEvent16 = 16;
    return (event >= kFirst && event <= kLast) || event == kEvent16;
  }
  int Now() const { return At<int32_t>(match_ + kMatchFrame); }
  int Since(uint64_t event) const { return Now() - At<int32_t>(event + kEventFrame); }
  int Play() const { return At<int32_t>(match_ + kMatchPlay); }

  Vec3 BallIn(int frames) { return At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6CF70, ball_, frames)); }
  Vec3 BallNow() { return At<Vec3>(Call<uint64_t>(s_, pes_fn_140A57800, ball_)); }
  Vec3 BallMoves(int from_frame) {  // in one frame
    Vec3 step;
    return At<Vec3>(Call<uint64_t>(s_, pes_fn_140A57450, ball_, AddressOf(step), from_frame));
  }
  float BallHeading() {
    const Vec3 step = BallMoves(0);
    float heading;
    return At<float>(Call<uint64_t>(s_, pes_fn_14046F230, AddressOf(step), AddressOf(heading)));
  }
  const Vec3& BallToMeet() const { return At<Vec3>(analysis_ + kAnalysisBall); }

  int Fps() { return Call<int>(s_, pes_fn_141E532E0); }
  float FpsAsFloat() { return Call<float>(s_, pes_fn_141E532D0); }
  float Bearing(const Vec3& from, const Vec3& to) {
    float bearing;
    Call(s_, pes_fn_140439E50, AddressOf(bearing), AddressOf(from), AddressOf(to));
    return bearing;
  }
  float PlainBearing(const Vec3& from, const Vec3& to) { return Call<float>(s_, pes_fn_140439EF0, AddressOf(from), AddressOf(to)); }

  bool IsOrdered(Instruction what, uint32_t whom = kAnybody) { return Call<bool>(s_, pes_fn_140A63950, teams_, side_, int(what), whom); }
  int Tactic(int which) { return Call<int>(s_, pes_fn_140A62180, teams_, side_, which); }  // a toggle of the team's tactics
  uint32_t Keeper() { return Call<uint32_t>(s_, pes_fn_140A62690, teams_, side_); }
  bool KeeperHasTheBall() {
    const uint32_t anybody = kAnybody;
    return Call<bool>(s_, pes_fn_140A53F90, teams_, AddressOf(anybody));
  }
  uint64_t Pads() const { return At<uint64_t>(Main() + kMainPads); }
  bool IsSteeredByHand(uint32_t player) { return Call<bool>(s_, pes_fn_140479470, Pads(), player); }
  const Distances& NearestTo(uint32_t player) const { return At<Distances>(analysis_ + kAnalysisNearest + (int32_t(player) < 22 ? int64_t(int32_t(player)) * int64_t(kNearestBytes) : 0)); }

  PesState& s_;
  const uint64_t teams_;
  const int side_;
  const uint64_t analysis_, match_, ball_;
};

inline float OwnGoalwards(uint64_t team) { return At<int8_t>(team + kTeamForward) == -1 ? 90.0f : 270.0f; }

}  // namespace pes::defence
