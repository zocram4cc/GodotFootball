// The parts of the rule (stop.hpp), in the order it asks them. Each that can settle the matter answers; no answer: ask the next.
#pragma once
#include <cmath>
#include <optional>

#include "../pes_names.hpp"
#include "stop.hpp"

namespace pes::run_stop {

// What the rule finds out once and every later part asks.
struct Runner {
  Match& match;
  const uint32_t man, side;
  uint32_t on_ball;      // the man with the ball, or whom it is passed to
  int think = 0;         // of his think
  float from_ball2 = 0;  // metres squared, on the ground
  bool held = false;     // his order holds him to the run: most later reasons are not asked
  bool cut_off = false;  // an opponent can cut a ball to his place

  float Forward() const { return match.Forward(); }
  // Whether `b` is more than `margin` farther than `a` the way his side attacks.
  bool Ahead(float a, float b, float margin) const { return Forward() * b > (Forward() * margin + a) * Forward(); }
};

inline bool IsAPlayingMotion(int motion) {
  // INF: the motions of a ball played to somebody (short pass and three more).
  constexpr uint64_t kPlaying = 1ULL << defence::kShortPass | 1ULL << 31 | 1ULL << 37 | 1ULL << 41;
  return uint32_t(motion) <= 41 && (kPlaying >> motion & 1);
}

// Whole frames of `seconds` as PES rounds them.
inline int Frames(Match& match, float seconds) { return runs::Frames(match.FpsAsFloat(), seconds); }

// pass.cpp: a ball that is coming, or is with his side's man.
std::optional<bool> OnAPassToHim(Runner& r);
std::optional<bool> WhileTheManOnTheBallPlays(Runner& r);
bool IsAboutToBePlayedTo(Runner& r);

// away.cpp: how far from the ball he is and how the man on it stands to him.
std::optional<bool> FarFromTheBall(Runner& r);
bool ACutBallToHisPlace(Runner& r);
bool TooLongAwayFromATurnedMan(Runner& r);
bool TurnedFrom(Runner& r);
bool PastWhereTheBallWillBe(Runner& r);
bool TooLongWithAManTurnedAway(Runner& r);
bool ShortOfHisOrder(Runner& r);

}  // namespace pes::run_stop
