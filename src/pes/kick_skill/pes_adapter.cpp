// Where PES asks how well the kicker strikes the ball: reads what skill.hpp asks for out of PES's match. Everything here knows PES's calling
// convention and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-kick-accuracy.md 2, pes-re-kick-kinds.md.
#include <cmath>

#include "../angles.hpp"
#include "../kick_memory.hpp"
#include "../pes_replace.hpp"
#include "skill.hpp"

namespace {

using namespace pes::kick;
using pes::kick_skill::Kick;

enum { RCX = 1, RDX = 2 };

Ability AbilityFor(const KickerView& kicker, Part part) {
  if (IsHeader(part)) return Ability::kHeading;
  const Action action = kicker->action;
  if (action == Action::kShot) return Ability::kFinishing;
  if (action != Action::kGroundPass && action != Action::kLoftedPass) return Ability::kLoftedPass;
  switch (kicker->style) {
    case Style::kGroundPass:
    case Style::kGroundPass2:
    case Style::kThroughPass:
    case Style::kLowPass: return Ability::kLowPass;
    default: return Ability::kLoftedPass;
  }
}

int FittingSkills(const KickerView& kicker, int kind, Part part) {
  const bool shoots = kicker->action == Action::kShot;
  if (IsHeader(part)) return shoots && kicker.Has(Skill::kHeading);
  const Style style = kicker->style;
  const bool from_outside_the_box = std::abs(kicker->position.x) < FieldAt(kFieldBoxLine);
  const struct {
    bool fits;
    Skill skill;
  } skills[] = {
      {kicker->order == kOrderedCross, Skill::kPinpointCrossing},
      {style == Style::kKnuckleShot, Skill::kKnuckleShot},
      {shoots && IsCurveKind(kind), Skill::kLongRangeCurler},
      {style == Style::kChipShot, Skill::kChipShotControl},
      {shoots && part == Part::kInstep && from_outside_the_box, Skill::kLongRangeShooting},
      {style == Style::kThroughPass || style == Style::kThroughPass2, Skill::kThroughPassing},
      {part == Part::kHeel, Skill::kHeelTrick},
  };
  int fitting = 0;
  for (const auto& each : skills) fitting += each.fits && kicker.Has(each.skill);
  return fitting;
}

float TurnedFromTarget(const Kicker& kicker) {
  return pes::AngleBetween(pes::Wrapped(kicker.facing_at_start), pes::Bearing(kicker.position, kicker.target));
}

// (kicker, whether the time he took counts) -> the skill
void AnswerSkill(PesState& s) {
  const KickerView kicker(s, s.gpr[RCX]);
  const bool counts_the_swing = uint8_t(s.gpr[RDX]) != 0;
  const int kind = kicker.Kind();
  const Part part = TechniqueOf(kind).part;

  Kick kick = {.ability = kicker.Points(AbilityFor(kicker, part)), .fitting_skills = FittingSkills(kicker, kind, part)};
  if (!IsHeader(part)) {
    kick.counts_the_swing = counts_the_swing && Swings(kicker.Memory());
    if (kick.counts_the_swing) kick.swing = {.seconds = kicker->swinging_s, .turned = TurnedFromTarget(kicker.Memory())};
    const bool is_right_footed = kicker.Points(Ability::kStrongFoot) == kRightFooted;
    kick.with_weak_foot = is_right_footed == kicker->with_left;
    kick.with_the_instep = part == Part::kInstep;
    kick.weak_foot_usage = kicker.Points(Ability::kWeakFootUse);
  }
  s.set_x_f32(0, pes::kick_skill::SkillOf(kick));
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(14071D770, AnswerSkill)
