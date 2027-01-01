#include "choose.hpp"

namespace pes::ball_action {

namespace {

void Take(Tries& t, Action action) {
  *t.action = action;
  t.Wrote(action);
}
bool Open(const Tries& t, bool or_77) { return *t.action == kNone || *t.action == k62 || (or_77 && *t.action == k77); }

void InRecord(Tries& t) {
  if (t.Try58BCF0(true)) return Take(t, k67);
  if (t.First() > 0) return;
  if (t.HisMotionIs62() && t.Try587EC0()) return Take(t, k73);
  if (t.First() > 0) return;
  if (t.Try585020(false)) return Take(t, k21);
  if (!Open(t, true)) return;
  if (!t.OtherBodyIs4()) return;
  if (t.Try58F600()) *t.action = k71;
}

// With the ball on its way and no record of him.
void Free(Tries& t, const Numbers& n) {
  if (t.Try58BCF0(false)) {
    Take(t, k67);
    bool second = false;
    if (!t.Refused58F430() && !t.ByteOf6th() && t.Try58C870(second)) Take(t, second ? k74 : k70);
  } else if (t.First() <= 0) {
    if (t.BallHeight() > n.ball_up_m) {
      if (t.Try58E680()) Take(t, k68);
    } else if (t.First() <= 0 && t.Try5879E0()) {
      *t.action = k74;
      t.Wrote74Other();
    }
  }
  if (!Open(t, false)) return;
  if (t.First() > 0) return;
  if (!t.ByteOf4th() && t.Try585020(true)) return Take(t, k21);
  if (t.First() <= 0 && !t.ByteOf4th() && t.Try5863D0()) *t.action = k76;
}

void Tail(Tries& t) {
  if (!Open(t, true)) return;
  if (t.Try58F600())
    *t.action = k71;
  else if (t.Try588B60())
    Take(t, k72);
}

// Nothing chosen and he is turning while the other man is in one of those motions: 21 if there is time.
void LastWord(Tries& t) {
  const bool turning = t.MotionIsTurning();
  if (*t.action != kNone || !turning) return;
  const uint16_t mine = t.MotionLeft();
  uint16_t theirs = 0;
  if (t.OtherMotionCounts(theirs) && mine >= theirs) {
    *t.action = k21;
    t.WroteTurn();
  }
}

}  // namespace

void Choose(Tries& t, const Numbers& n) {
  if (t.InARecord()) return InRecord(t);
  if (t.Try587EC0())
    Take(t, k73);
  else
    Free(t, n);
  Tail(t);
  LastWord(t);
}

}  // namespace pes::ball_action
