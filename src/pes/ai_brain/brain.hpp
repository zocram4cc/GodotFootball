// A man's brain has three parts: one for the man at the ball, one for his side having it, one for the other side having it. Which of them speaks.
// PES's rules; no address of PES's here.
#pragma once

namespace pes::ai_brain {

// The part without the ball: by whether his side has it. A goalkeeper goes by who played it last.
inline bool ThinksAsAttacker(bool side_has_the_ball, bool is_goalkeeper, bool side_played_it_last) {
  return is_goalkeeper ? side_played_it_last : side_has_the_ball;
}

// Whose answer counts: the man at the ball, when he gave one; else the part without it that spoke.
inline int Answer(bool at_the_ball_answered, int at_the_ball, bool as_attacker, int attacking, int defending) {
  if (at_the_ball_answered) return at_the_ball;
  return as_attacker ? attacking : defending;
}

}  // namespace pes::ai_brain
