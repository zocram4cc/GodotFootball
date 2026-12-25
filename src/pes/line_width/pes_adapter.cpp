// Where PES reckons how wide its lines stand: reads what width.hpp asks for out of PES's match and writes the widths back. Everything here knows PES's
// calling convention and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-defensive-shape.md 7.
#include <algorithm>
#include <array>
#include <cmath>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "width.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X) X(140A533A0) X(140A74EC0) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::line_width;
using namespace pes::shape;
using pes::At;
using pes::Call;

enum { RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

Tuning TuningOf(const Shape& shape) {
  return {
      .by_compactness = shape.OfTuning(0x7C),
      .of_three = shape.OfTuning(0x160),
      .of_four = shape.OfTuning(0x164),
      .of_five = shape.OfTuning(0x168),
      .at_corner = shape.OfTuning(0x16C),
      .narrower_at_goal_kick = shape.OfTuning(0x28),
      .least_gap = shape.OfTuning(0x284),
      .least_gap_all_back = shape.OfTuning(0x28C),
      .least_gap_goal_kick = shape.OfTuning(0x288),
      .closes_up_near_ball = shape.OfTuning(0x218),
      .width_when_closed = shape.OfTuning(0x154),
      .keeps_the_drawn_width = shape.SwitchedOn(0x108),
      .follows_the_drawing = shape.SwitchedOn(0x109),
  };
}

Pitch PitchOf(const Shape& shape) {
  return {.box = shape.OfPitch(kPitchBox),
          .goal_area_side = shape.OfPitch(kPitchGoalAreaAcross),
          .box_side = shape.OfPitch(kPitchBoxAcross),
          .touch_line = shape.OfPitch(kPitchTouchLine)};
}

Team TeamOf(PesState& s, const Shape& shape) {
  return {.attack_level = shape.AttackLevel(),
          .compactness = shape.Setting(kCompactness),
          .com_level = shape.ComLevel(),
          .swarms_the_box = shape.Told(s, kSwarmTheBox),
          .fluid_formation = shape.HasFluidFormation(),
          .defenders = shape.by_lines->line[kDefenders].men,
          .back_line = shape.Direction() * At<float>(shape.analysis + kDefenceLines + kLinesBytes * shape.side)};
}

Moment MomentOf(PesState& s, const Shape& shape) {
  const auto restart = Restart(At<int32_t>(shape.match + kMatchRestart));
  const uint32_t since_kick_off = Call<uint32_t>(s, pes_fn_140A74EC0, shape.ball_events, shape.match);
  return {.in_play = shape.InPlay(),
          .restart = restart,
          .is_corner = Call<bool>(s, pes_fn_140A533A0, shape.teams, 0),
          .against_a_penalty = restart == Restart::kPenalty && At<int32_t>(shape.match + kMatchRestartSide) != shape.side,
          .just_kicked_off = since_kick_off < uint32_t(int64_t(Call<float>(s, pes_fn_141E532D0) * kAfterKickOff_s + 0.5f)),
          .ball_x = shape.ball_x,
          .ball_from_middle = shape.ball_from_middle};
}

// (the shape, the men by lines, which line)
void WidthWithoutTheBall(PesState& s) {
  const Shape& shape = At<Shape>(s.gpr[RCX]);
  const uint32_t which = uint32_t(s.gpr[R8]);
  MenOfALine& line = At<MenByLines>(s.gpr[RDX]).line[which];
  const Reach& drawn = shape.drawn->line[kForwards];
  const Team team = TeamOf(s, shape);
  const Moment now = MomentOf(s, shape);
  const Pitch pitch = PitchOf(shape);
  const Tuning tuning = TuningOf(shape);
  const Across across = which == kDefenders      ? BackLineWithoutTheBall(line.men, team, now, pitch, tuning)
                        : which == kMidfielders ? MidfieldWithoutTheBall(line.men, team, now, pitch, tuning)
                                                : ForwardsWithoutTheBall(line.men, {drawn.left, drawn.right}, team, now, pitch, tuning);
  line.left = across.left, line.right = across.right;
}

// (the shape, the copy of the team, the men by lines): with the ball, and a first width without it
void WidthAsDrawn(PesState& s) {
  const Shape& shape = At<Shape>(s.gpr[RCX]);
  Bands& bands = BandsOf(s.gpr[RDX], shape);
  MenByLines& men = At<MenByLines>(s.gpr[R8]);
  const Pitch pitch = PitchOf(shape);
  const float wider = WiderByCompactness(shape.Setting(kCompactness), TuningOf(shape));
  for (int i = 0; i < kLines; ++i) {
    const Reach& drawn = shape.drawn->line[i];
    const AsDrawn line{.half = (drawn.right - drawn.left) * 0.5f,
                       .wider = wider,
                       .with_the_ball = shape.with_the_ball != 0,
                       .ball_x = shape.ball_x,
                       .ball_from_middle = shape.ball_from_middle};
    Across across{men.line[i].left, men.line[i].right};
    if (i == kMidfielders) across = MidfieldAsDrawn(line, pitch);
    else if (i == kForwards) across = ForwardsAsDrawn(line, pitch);
    else if (line.with_the_ball) across = BackLineWithTheBall(line, pitch);
    if (0 < shape.Direction() * shape.ball_z) across = TurnedRound(across);
    bands.line[i].left = men.line[i].left = across.left;
    bands.line[i].right = men.line[i].right = across.right;
  }
}

// (the shape, the phase, the copy of the team, to where)
void ReachAsDrawn(PesState& s) {
  const Shape& shape = At<Shape>(s.gpr[RCX]);
  const auto& places = At<Vec3[2][kTeamSize]>(s.gpr[R8] + kTeamDrawnPlaces)[int32_t(s.gpr[RDX])];
  Drawn& drawn = At<Drawn>(s.gpr[R9]);
  const auto widen = [](Reach& reach, const Vec3& to) {
    reach.front = std::max(reach.front, to.x), reach.rear = std::min(reach.rear, to.x);
    reach.left = std::min(reach.left, to.z), reach.right = std::max(reach.right, to.z);
  };
  for (int i = 0; i < kTeamSize; ++i)
    if (shape.kinds[i] != 0) widen(drawn.line[LineOf(shape.kinds[i])], places[i]), widen(drawn.whole_team, places[i]);
  for (Reach& line : drawn.line) {
    if (line.right == line.left) line.right = line.left + kSingleManReaches_m;
    line.to_the_forwards = drawn.line[kForwards].front - line.front;
  }
}

}  // namespace

PES_REPLACE(140688300, WidthWithoutTheBall, {s.gpr[RDX] + sizeof(MenOfALine) * uint32_t(s.gpr[R8]) + offsetof(MenOfALine, left), 2 * sizeof(float)})
PES_REPLACE(1405FBE10, WidthAsDrawn, {s.gpr[RDX] + kTeamBands, 2 * sizeof(Bands)}, {s.gpr[R8], sizeof(MenByLines)})
PES_REPLACE(1405FA7C0, ReachAsDrawn, {s.gpr[R9], sizeof(Drawn)})
