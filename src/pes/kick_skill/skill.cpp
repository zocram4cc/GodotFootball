#include "skill.hpp"

#include <algorithm>

namespace pes::kick_skill {
namespace {

constexpr const Numbers& n = kPes;

float On(const Numbers::Curve::Piece& piece, float points) {
  return (points - piece.from_points) * piece.gain / piece.over_points + piece.from_skill;
}

}  // namespace

float SettledBonus(const Swing& swing) {
  return Rise(swing.seconds, n.settled.seconds) * (Fall(swing.turned, n.settled.turned) * n.settled.facing_bonus + n.settled.least_bonus);
}

// PES counts whole points here.
float LostWithWeakFoot(int usage, bool with_the_instep) {
  const float at_worst = with_the_instep ? n.weak_foot.lost_with_the_instep : n.weak_foot.lost;
  return float(int(Fall(float(usage), n.weak_foot.usage) * at_worst + n.weak_foot.always_lost));
}

float SkillFor(float points) {
  const auto& piece = points < n.curve.good.from_points ? n.curve.poor : points < n.curve.best.from_points ? n.curve.good : n.curve.best;
  return std::max(On(piece, points), 0.0f);  // PES's maxss: NaN points give 0
}

float SkillOf(const Kick& kick) {
  float points = float(kick.ability) + float(kick.fitting_skills) * n.skill_bonus;
  if (kick.counts_the_swing) points = points + SettledBonus(kick.swing);
  if (kick.with_weak_foot) points = points - LostWithWeakFoot(kick.weak_foot_usage, kick.with_the_instep);
  return SkillFor(points);
}

}  // namespace pes::kick_skill
