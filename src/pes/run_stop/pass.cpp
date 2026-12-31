// A ball that is on its way to him, or that the man on the ball is about to play.
#include <cmath>

#include "numbers.hpp"
#include "parts.hpp"

namespace pes::run_stop {

// The ball's last event was a pass or a shot to him. A ball into space waits a third of a second; any other ends the run at once.
std::optional<bool> OnAPassToHim(Runner& r) {
  constexpr int kPass = 1, kThrough = 2, kCrossed = 3, kKind16 = 16;  // PES's kinds 1 to 3 and 16
  constexpr int kSubThrough = 3;                                      // and 4: a kind 3 that waits too
  Match& match = r.match;
  const Touch touch = match.LastTouch();
  if (!((touch.kind >= kPass && touch.kind <= kCrossed) || touch.kind == kKind16) || match.TouchFor() != r.man) return std::nullopt;
  if (touch.kind != kThrough && !(touch.kind == kCrossed && uint32_t(touch.sub - kSubThrough) <= 1)) return true;
  return int(std::fabs(float(touch.ticks_ago))) >= int(uint32_t(match.Fps()) / 3);
}

std::optional<bool> WhileTheManOnTheBallPlays(Runner& r) {
  Match& match = r.match;
  if (match.Says(Reason::kAboutToPlayHim) || match.Says(Reason::kLongBallToHim)) return false;
  Kick kick = match.KickOf(r.on_ball);
  // Past the first moments of a kick, or struck: a ball going his way ends the run, for he takes it.
  if (match.IsAKick(kick.motion) && (kick.contact < kick.frame || kick.frame > Frames(match, kKickJustBegun_s)) && match.Says(Reason::kPassGoesToHim))
    return true;
  if (match.PassTargetOf(r.on_ball) != r.man) return std::nullopt;
  kick = match.KickOf(r.on_ball);
  if (!match.IsAKick(kick.motion)) return std::nullopt;
  if (kick.contact < kick.frame || int(std::fabs(float(kick.contact - kick.frame))) < Frames(match, kKickJustBegun_s)) return false;
  return std::nullopt;
}

// The man on the ball is in a passing motion at or near its strike and asks to play it to him.
bool IsAboutToBePlayedTo(Runner& r) {
  Match& match = r.match;
  if (match.TheRun() == runs::kCounter || r.on_ball >= kPlayers) return false;
  const Kick kick = match.KickOf(r.on_ball);
  if (!IsAPlayingMotion(kick.motion)) return false;
  if (!(kick.contact < kick.frame) && !(kick.contact - kick.frame < Frames(match, kPassAboutToLeave_s))) return false;
  return IsAPlayingMotion(match.AskedMotion(r.on_ball)) && match.AskedTarget(r.on_ball) == r.man;
}

}  // namespace pes::run_stop
