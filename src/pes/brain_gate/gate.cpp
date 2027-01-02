#include "gate.hpp"

namespace pes::brain_gate {
namespace {

constexpr int kSetPhase = 9, kInPlay = 1, kKind2 = 2, kKind3 = 3;

// The goalkeeper: not while his motion holds him; with the ball in his side's strip, only by his motion.
bool KeeperThinks(Match& m, uint32_t player, uint32_t carrier, const Numbers& n) {
  if (m.MotionHoldsKeeper()) return false;
  if (carrier != player && m.AnalysisFlagsHisSide()) {
    const float margin = m.BallWord() > n.slow ? 0.0f : n.slow_ball_margin;
    if (m.PitchBoxHalfWidth() - margin > m.BallAcross()) {
      if (-(margin + m.PitchBoxLine()) > m.BallUp()) return false;
    }
  }
  return m.MotionWakesKeeper();
}

bool ThinksInPlay(Match& m, uint32_t player, const Numbers& n) {
  if (m.SideIsUsers() && !m.UserLetsHim()) return false;
  const uint32_t carrier = m.Carrier();
  if (carrier != player) {
    bool receiving = false;
    if (carrier < kPlayers) receiving = m.MotionReceives();
    if (m.MotionReceives()) receiving = true;
    const uint32_t teams = m.TeamsManForTheBall();
    if (!(teams < kPlayers && player == teams) && !receiving) return false;
  }
  if (m.Role() != 0) return true;
  return KeeperThinks(m, player, carrier, n);
}

}  // namespace

bool Thinks(Match& m, uint32_t player, bool report, const Numbers& n) {
  if (player >= kPlayers || !m.IsOnThePitch() || m.IsHeldWithoutLeave()) return false;
  if (m.Phase() == kSetPhase && m.Play() != kKind3) return false;
  if (m.TeamBars() || m.IsLateInAKick()) return false;
  int play = m.Play();
  if (play == kKind3 && uint32_t(m.Stoppage() - 2) <= 1 && m.EventLetsPlay()) play = kInPlay;
  if (report) m.Report(play);
  if (play == kInPlay) return ThinksInPlay(m, player, n);
  if (play == kKind2) return m.SetPieceState() == 2 && m.SetPieceMan() == player;
  if (play != kKind3 || !m.MatchFlag()) return false;
  if (m.Stoppage() == 5) return m.IsCalledForStoppage();
  return m.NamedTaker() == player;
}

}  // namespace pes::brain_gate
