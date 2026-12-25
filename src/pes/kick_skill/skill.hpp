// How well a man strikes the ball the way he is about to.
#pragma once
#include "numbers.hpp"

namespace pes::kick_skill {

// How he came to the kick.
struct Swing {
  float seconds;        // since he began
  float turned;         // degrees from where he faced then to the target
};

struct Kick {
  int ability;          // points of the ability the kick asks for
  int fitting_skills;   // how many of his player skills are made for it
  bool counts_the_swing;
  Swing swing;
  bool with_weak_foot, with_the_instep;
  int weak_foot_usage;  // 0 to 3
};

float SettledBonus(const Swing& swing);                          // points
float LostWithWeakFoot(int usage, bool with_the_instep);         // points
float SkillFor(float points);
float SkillOf(const Kick& kick);

}  // namespace pes::kick_skill
