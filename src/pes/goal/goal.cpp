// Every number is PES's (0x14050CDA0, 0x14050D8C0, 0x140A3CED0).
#include "goal.hpp"

#include <cmath>

namespace pes::goal {
namespace {

constexpr int kLookedAt = 7;
constexpr float kBallRadius_m = 0.1086859330534935f;
constexpr float kLastMoment_s = 0.1f, kRounding = 0.5f;
constexpr float kWideOfThePost_m = 2;
constexpr uint32_t kSameBounce_frames = 6;
constexpr int kMostTouches = 5;
constexpr uint32_t kLongestRun_s = 4;

bool IsOnPurpose(Kind kind) { return kind >= Kind::kPass && kind <= Kind::kLastOnPurpose; }

// A shot that struck another man on its way is the shooter's goal. The shooter is of the scorer's side (`of_that_side`), or, when the man struck
// is an opponent of whoever had it last, not of that man's side.
bool WasAMatesShot(std::span<const Touch> touches, int deflection, int side, bool of_that_side) {
  const Touch &at = touches[deflection], &before = touches[deflection + 1];
  return at.kind == Kind::kBody && before.by_a_man && (before.man.side == side) == of_that_side && before.man != at.man && before.kind == Kind::kShot;
}

// Whether the ball, going on from one touch as it reached the next, would have missed the goal the attackers shoot at.
bool WasGoingWide(const Touch& from, const Touch& to, float forward, const Situation& at) {
  const float run = (to.x - from.x) * forward;
  if (!(run > 0)) return true;
  const float z = (at.half_length - from.x * forward) / run * (to.z - from.z) + from.z;
  return std::abs(z) > at.goal_half_width + kWideOfThePost_m;
}

// The ball went into his own side's goal: is it his, or did he only get in the way of what an opponent sent there?
bool IsOwnGoal(const Situation& at, Man man, int side) {
  const auto& touches = at.touches;
  const int count = int(touches.size());
  int his = 0;
  while (his < count && touches[his].man != man) ++his;
  int opponents = his;
  for (;; ++opponents) {  // the last opponent who did more than get hit by it
    if (opponents >= count) return true;
    const Touch& touch = touches[opponents];
    if (touch.kind == Kind::kNoMan || !touch.by_a_man) continue;
    if (touch.man.side == side) {
      if (touch.kind <= Kind::kLastOnPurpose || touch.kind > Kind::kBody) return true;
    } else if (touch.kind != Kind::kHands && touch.kind != Kind::kBody) {
      break;
    }
  }
  if (IsOnPurpose(touches[his].kind)) return true;  // one PES takes for no man's: else the search above has said so
  if (touches[his].kind < Kind::kHands || touches[his].kind > Kind::kBody) return false;
  for (int from = opponents; from > his; --from) {
    const Touch &a = touches[from], &b = touches[from - 1];
    const bool is_certain = from == opponents ? a.is_marked : b.frame - a.frame < kSameBounce_frames;
    if (!is_certain && WasGoingWide(a, b, at.Forward(side ^ 1), at)) return true;
  }
  return false;
}

}  // namespace

int WhoScored(const Situation& at, const Touch& last) {
  int goal = kLastTouch;
  const auto touch = [&]() -> const Touch& { return goal == kLastTouch ? last : at.touches[goal]; };
  const auto go_back_to = [&](auto counts) {
    for (int i = 0; i < kLookedAt; ++i)
      if (at.touches[i].by_a_man && counts(at.touches[i])) return void(goal = i);
  };
  // Whoever touches it behind the line comes too late, and so does a defender in the last moment.
  const auto is_over_the_line = [&](const Touch& t) { return std::abs(t.x) - kBallRadius_m > at.half_length; };
  const auto is_short_of_it = [&](const Touch& t) { return at.half_length >= std::abs(t.x) - kBallRadius_m; };  // not the negation for a NaN
  if (is_over_the_line(last)) go_back_to(is_short_of_it);
  const auto is_too_late = [&](const Touch& t) { return at.now - t.frame < uint32_t(int64_t(at.frames_per_second * kLastMoment_s + kRounding)); };
  if (is_too_late(touch()) && at.Forward(touch().man.side) * at.ball_x < 0) go_back_to([&](const Touch& t) { return !is_too_late(t); });

  const Man man = touch().man;
  if (at.Forward(man.side) * at.ball_x > 0) {
    for (int i = 0; i < kLookedAt; ++i)
      if (at.touches[i].man == man) return WasAMatesShot(at.touches, i, man.side, true) ? i + 1 : goal;
    return goal;
  }
  if (IsOwnGoal(at, touch().listed, touch().listed_side)) return goal;
  for (int i = 1; i < kLookedAt; ++i)
    if (at.touches[i].by_a_man && at.touches[i].man.side != man.side) return WasAMatesShot(at.touches, i, man.side, false) ? i + 1 : i;
  return goal;
}

int WhoAssisted(std::span<const Touch> touches, Man scorer, uint32_t frames_per_second) {
  bool has_played = false;
  uint32_t goal_frame = 0;
  int his_touches = 0;
  for (int i = 0; i < int(touches.size()); ++i) {
    const Touch& touch = touches[i];
    if (touch.kind == Kind::kNothing || touch.kind == Kind::kPlaced) return kNoAssist;
    if (touch.man == scorer) {
      if (!has_played && touch.kind >= Kind::kPass && touch.kind <= Kind::kShot) has_played = true, goal_frame = touch.frame;
      if (touch.kind == Kind::kBody) continue;
      if (++his_touches > kMostTouches) return kNoAssist;
      if (touch.frame < goal_frame && goal_frame - touch.frame > kLongestRun_s * frames_per_second) return kNoAssist;
    } else if (has_played) {
      if (touch.kind == Kind::kNoMan) return kNoAssist;
      if (touch.by_a_man) return touch.man.side == scorer.side ? i : kNoAssist;
    }
  }
  return kNoAssist;
}

}  // namespace pes::goal
