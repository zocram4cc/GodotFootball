// 0x1421139A0: what this man does with the ball, or with the ball on its way to him. It asks PES's rules one after another, in PES's order, and
// writes the first that holds: the kind, the frames until it, and what goes with it.
#include <cmath>

#include "match.hpp"
#include "numbers.hpp"

namespace pes::touch_choice {
namespace {

constexpr int kOrder62 = 62, kOrder77 = 77;

struct Turn {
  Match& match;
  Choice& choice;
  Detail& detail;
  Mind& mind;
  Locals& locals;
  int side;
  int action;  // of his body when the choice began
  bool fresh = false;  // the big record was not written this tick

  void Give(Kind kind) {
    choice.kind = kind;
    detail.frames = uint8_t(locals.frames);
  }
  void Give67() {
    Give(kKind67);
    detail.b1996 = locals.a;
    detail.b1998 = mind.b1312;
  }
  // The frames an earlier rule kept are put back over what a later one left.
  void Restore() {
    if (locals.kind_80 != 0) locals.frames = locals.kind_80;
  }

  void Run();
  void Kicking();
  void Choose(bool first);
  void Second(bool first);
  void AfterFirst(int first_kind, bool first);
  void Gate();
  void Finish();
};

// A man whose motion is timed and not yet at its contact, on a side the ball is going to.
void Turn::Kicking() {
  const uint32_t man = match.Man();
  {
    const uint32_t to = match.PassedTo();
    if (to >= kPlayers || to == man) return;
    if (int(to >= kTeamSize && to < kPlayers) == side) return;
    const uint16_t contact = match.ContactFrame(man), frame = match.Frame(man);
    const uint16_t mine = contact > frame ? uint16_t(contact - frame) : 0;
    const int theirs_action = match.Action(to);
    if (!match.IsReceiving(theirs_action)) return;
    const uint16_t their_contact = match.ContactFrame(to), their_frame = match.Frame(to);
    if (!(their_contact <= their_frame) && mine < uint16_t(their_contact - their_frame)) return;
    choice.kind = kKind21;
    detail.reached_first = 1;
  }
}

void Turn::Run() {
  const uint32_t man = match.Man();
  const uint32_t number = man < kPlayers ? man % kTeamSize : 0;
  const int delay = match.Delay(number);
  fresh = mind.tick != match.Tick();
  bool past_contact = false;
  if (match.IsTimed(action)) {
    const uint16_t contact = match.ContactFrame(man);
    if (!(match.Frame(man) <= contact)) {
      past_contact = true;
    } else if (contact == 0) {
      if (!match.ContactNow()) past_contact = true;
    }
  }
  locals.b = past_contact;  // PES keeps it in this byte
  const bool kicking = uint32_t(action - 2) <= 1 || action == 55;
  locals.order = match.Order();
  const bool order_67_to_75 = uint32_t(locals.order - 67) <= 8;
  bool earlier = (kicking && !order_67_to_75) || uint32_t(action - 71) <= 1;
  if (!earlier && action == 7) earlier = !match.Check863350();
  if (!earlier) earlier = choice.kind == kKind77 || past_contact;
  if (!earlier) {
    const int own = match.Action(man);
    if (choice.kind == kNone && (own == 8 || own == 11)) return Kicking();
    if (!match.IsTimed(action)) return;
    locals.delay = match.Argument5();
    locals.order = 0;
    locals.a = locals.b = 0;
    match.Rule58BCF0Kicking();
    return;
  }

  // Record 251FC of the analysis: a side's flag, OPEN.
  if (!match.Flag9() && match.AnalysisFlag(0x251FC, side) && kNumbers.ball_high_m > match.BallHeight()) {
    const float bound = kNumbers.closing_m / (match.FpsAsFloat() * kNumbers.seconds_an_hour);
    if (bound > match.BallMeasure()) {
      const uint32_t first = match.FirstOfOtherList(side ^ 1);
      if ((first >= kPlayers || !match.IsKind320(match.Action(first))) && match.Rule6B4580()) {
        choice.kind = kKind87;
        return;
      }
    }
  }

  const bool was_71 = action == 71;
  locals.frames = 0;
  locals.delay = delay;
  locals.v68 = match.Argument5();
  locals.kind_80 = 0;
  locals.a = locals.b = 0;
  const bool first = match.Rule58BCF0Answers(was_71);
  detail.b199B = locals.b;
  detail.b199C = mind.b132C;
  if (first && match.Rule58F220(uint8_t(locals.frames))) {
    Give67();
    mind.b1390 = 1;
    return;
  }
  locals.waited_58 = 0;
  const int kind = match.Rule586A10();
  AfterFirst(kind, first);
}

void Turn::AfterFirst(int first_kind, bool first) {
  const uint32_t man = match.Man();
  if (first_kind == 68) return Second(first);
  if (first_kind != 67) return Choose(first);
  if (first) {
    locals.kind_80 = locals.frames;
    if (match.Rule58F430(uint8_t(locals.frames))) {
      Give67();
      mind.b139B = 1;
      Restore();
      return Gate();
    }
    if (match.SixthFlag() && locals.order != kOrder62) {
      Restore();
      return Gate();
    }
    if (match.Rule58EB90() && mind.w133A <= 1) {
      Give(kKind75);
      Restore();
      return Gate();
    }
    if (match.Rule58E680()) {
      Give(kKind68);
      Restore();
      return Gate();
    }
    if (locals.frames <= 0) {
      Give67();
      detail.frames = uint8_t(locals.kind_80);
      mind.b139B = 1;
      Restore();
      return Gate();
    }
  } else if (locals.frames <= 0) {
    return Second(first);
  }
  // A later frame: look at where he aims.
  match.Aim();
  locals.b74 = 0;
  const float margin = kNumbers.pressed > match.Measure477130() ? kNumbers.near_box_pressed_m : kNumbers.near_box_m;
  if (!match.Rule58F430(uint8_t(locals.v68))) {
    locals.kind_80 = locals.frames;
    if (match.Rule58E680()) Give(kKind68);
    Restore();
    return Gate();
  }
  if (!match.Flag9()) {
    const Vec3 aim = match.AimPoint();
    if ((margin + match.BoxLine() > std::abs(aim.x) || std::abs(aim.z) > match.BoxHalfWidth() - margin) &&
        match.Rule585020(&Locals::b74)) {
      choice.kind = kKind21;
      detail.b1996 = locals.b74;
      Restore();
      return Gate();
    }
  }
  bool further = locals.order == kOrder62;
  if (locals.order == kOrder77) further = match.FirstOfOtherList(side) == man;
  if (further && match.IsTimed(action)) {
    const float soonest = match.SoonestOf();
    further = match.ListValue(side ^ 1) > match.FpsAsFloat() + soonest;
  }
  if (further) {
    if ((match.Fps() * 3) >> 1 < locals.frames && locals.frames - (((match.Fps() * 3) >> 1) + 2) < 0 &&
        kNumbers.cue_pressed > match.Measure477130())
      detail.cue = 25;
    mind.b139B = 1;
  }
  Restore();
  Gate();
}

void Turn::Second(bool first) {
  if (match.Rule58EB90()) {
    Give(kKind75);
    mind.b139B = 1;
    return Gate();
  }
  if (locals.frames > 0) return Gate();
  if (match.Rule58E680()) {
    Give(kKind68);
    return Gate();
  }
  Choose(first);
}

void Turn::Choose(bool first) {
  if (locals.waited_58 != 0 && locals.delay == 0) {
    locals.b78 = 0;
    const float frames = float(int64_t(uint32_t(locals.waited_58)));
    const Vec3 at = match.Where(), moves = match.MovePerTick();
    locals.ahead = {frames * moves.x + at.x, frames * moves.y + at.y, frames * moves.z + at.z};
    locals.kind_80 = match.KindOfCarrier();
    locals.v50 = locals.waited_58;
    const float facing = match.Facing();
    match.Velocity();
    if (match.Rule58BD90(facing)) return Gate();
    if (first && mind.age > int(uint32_t(match.Fps()) >> 1)) return Gate();
  }
  if (match.Rule58EB90()) {
    Give(kKind75);
    return Gate();
  }
  if (locals.b != 0) return Gate();
  locals.b76 = 0;
  if (match.SixthFlag() && mind.b1322 == 0 && locals.order != kOrder62) return Gate();
  if (match.Rule58C870(action == 71) && action != 7) {
    if (locals.b76) {
      Give(kKind74);
      detail.b1999 = 0;
    } else {
      Give(kKind70);
    }
  }
  Gate();
}

// The frames a choice left, with the side's delay on top: too long and nothing is waited for.
void Turn::Gate() {
  if (locals.frames <= 0) return Finish();
  if (locals.delay != 0) {
    const int32_t later = locals.frames + locals.delay;
    if (uint32_t(later) >= uint32_t(kNumbers.wait_most_frames)) {
      locals.b75 = 0;
      locals.frames = -1;
    } else {
      const Vec3 ball = match.BallAhead(later);
      if (std::abs(ball.x) > match.HalfLength() - kNumbers.ball_radius_m) locals.frames = -1;
      const int32_t left = locals.frames - locals.delay;
      if (left <= int32_t(int64_t(match.FpsAsFloat() * kNumbers.wait_least_s + 0.5f))) locals.frames = -1;
    }
  }
  Finish();
}

void Turn::Finish() {
  locals.b75 = 0;
  if (locals.frames <= 0) {
    locals.point = {};
    locals.b78 = locals.b77 = locals.b76 = locals.b74 = 0;
    const bool try_73 = locals.b == 0 || (match.Order() == kOrder62 && kNumbers.ball_high_m > match.BallHeight());
    if (try_73 && detail.held == 0 && match.Rule587EC0()) {
      Give(kKind73);
      if (mind.b1329 == 0 && mind.age > int(uint32_t(match.Fps()) >> 1)) mind.b139B = 1;
      return;
    }
    if (match.Rule58F600()) {
      choice.kind = kKind71;
      return;
    }
    if (fresh && match.Rule588B60(locals.b)) {
      Give(kKind72);
      detail.b1996 = locals.b76;
      detail.b1997 = locals.b74;
      detail.b199A = locals.b77;
      detail.point = locals.point;
      if (match.Rule506BA0(1, uint8_t(locals.frames))) choice.kind = kKind80;
      return;
    }
    if (locals.b == 0 && match.Rule506BA0(0, uint8_t(locals.frames))) {
      choice.kind = kKind80;
      return;
    }
    if (match.Flag9()) return;
    if (match.Rule585020(&Locals::b78)) {
      choice.kind = kKind21;
      detail.b1996 = locals.b78;
      return;
    }
    if (match.Flag9()) return;
    if (match.Rule5863D0()) choice.kind = kKind76;
    return;
  }

  if (match.PassedTo() < kPlayers) {
    const float margin = kNumbers.pressed > match.Measure477130() ? kNumbers.near_box_pressed_m : kNumbers.pass_box_m;
    const Vec3 at = match.Where();
    const bool near_box = margin + match.BoxLine() > std::abs(at.x) ||
                          std::abs(at.z) > match.BoxHalfWidth() - margin - kNumbers.pass_box_side_m;
    if (near_box && match.AnalysisFlag(0x251FA, side)) {
      const uint32_t n = uint32_t(locals.frames) + uint32_t(match.Fps()) * 3;
      if (float(int64_t(n)) > match.ListValue(side ^ 1) && match.Rule585020(&Locals::b75)) {
        choice.kind = kKind21;
        detail.b1996 = locals.b75;
        return;
      }
    }
    if (match.Rule58F600()) choice.kind = kKind71;
    return;
  }
  const Vec3 ball = match.BallAhead(locals.frames);
  if (!(match.BoxLine() + kNumbers.behind_box_m > std::abs(ball.x))) return;
  if (match.Rule585020(&Locals::b75)) {
    choice.kind = kKind21;
    detail.b1996 = locals.b75;
  }
}

}  // namespace

void ChooseTouch(Match& match, Choice& choice, Detail& detail, Mind& mind, Locals& locals, int side) {
  Turn turn{match, choice, detail, mind, locals, side, match.Action(match.Man())};
  turn.Run();
}

}  // namespace pes::touch_choice
