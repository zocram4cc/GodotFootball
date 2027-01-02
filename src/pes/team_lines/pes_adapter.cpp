// Where PES draws the lines of both teams: reads what lines.hpp asks for out of PES's match and writes the lines back. Everything here knows PES's
// calling convention and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-defensive-shape.md 6, 14, 15.16.
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

#include "../angles.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "lines.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(14063FBC0) X(140510A70) X(140510B50) X(140A3E190) X(140A48A10) X(140A48A30) X(140A533A0) X(140A57720) X(140A627E0)  \
  X(140A63880) X(140A71240) X(140A74EC0) X(140A8F7C0) X(14046F230) X(141E532D0) X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::team_lines;
using namespace pes::shape;
using pes::At;
using LineAlong = pes::team_lines::Line;
using pes::Call;

enum { RCX = 1, RDX = 2, R8 = 8 };

constexpr int kRaisesLine = 3, kTrapSprung = 1;
constexpr int kTakesPartInTheRestart = 35, kCovers = 50;  // what a man is sent to do; INF, the first

// What a man does and is queued to do, and the places he covers then.
struct Orders {
  Vec3 covers;
  int32_t next_action;
  Vec3 covers_next;
  uint8_t unknown_1C[0x24];
};
static_assert(sizeof(Orders) == 0x40);
constexpr uint64_t kTeamOrders = 0x26C;

constexpr uint64_t kManPosition = 0x55C, kManLooks = 0x554;
constexpr uint64_t kTeamWantedBackLine = 0x7C38, kTeamBackLineBefore = 0x7C3C, kTeamMidfieldersBack = 0x7C50;

Tuning TuningOf(const Shape& shape) {
  return {
      .highest_line_ball_shift = shape.OfTuning(0x14C),
      .deepest_line_ball_shift = shape.OfTuning(0x150),
      .frontline_pressure_shift = shape.OfTuning(0x18),
      .all_out_defence_shift = shape.OfTuning(0x1C),
      .attacking_level_shift = shape.OfTuning(0x20),
      .raised_line_shift = shape.OfTuning(0x24),
      .distance_to_ball = shape.OfTuning(0x248),
      .distance_to_ball_varies = At<int32_t>(shape.tuning + 0x210),
      .length_frontline_pressure = shape.OfTuning(0x21C),
      .length_all_out_defence = shape.OfTuning(0x220),
      .length_all_back = shape.OfTuning(0x224),
      .shorter_per_compactness = shape.OfTuning(0x6C),
      .midfield_percent = shape.OfTuning(0xD4),
      .midfield_percent_deep = shape.OfTuning(0xD8),
      .midfield_drops_behind_ball = shape.OfTuning(0xDC),
      .midfield_percent_cautious = shape.OfTuning(0x10),
      .midfield_drops_cautious = shape.OfTuning(0xE0),
      .midfield_depth = shape.OfTuning(0xAC),
      .midfield_rear_drops = shape.OfTuning(0x260),
      .gap_to_midfield = shape.OfTuning(0x278),
      .gap_to_midfield_cautious = shape.OfTuning(0x27C),
      .follows_the_drawing = shape.SwitchedOn(0x109),
      .cover_drop_divisor = shape.OfTuning(0xFC),
      .few_are_back = shape.OfTuning(0x26C),
      .step_up_divisor = shape.OfTuning(0x30),
      .length = shape.OfTuning(0x228),
      .shorter_by = shape.OfTuning(0x158),
      .shorter_by_short_goal_kick = shape.OfTuning(0x15C),
      .forwards_deepest_ball = shape.OfTuning(0x0C),
      .forwards_highest_ball = shape.OfTuning(0x38),
      .forwards_go_up_late = shape.SwitchedOn(0x364),
      .kick_off_line = shape.OfTuning(0x214),
      .midfield_share_throw_in = shape.OfTuning(0x194),
      .gap_midfield_to_forwards = shape.OfTuning(0x280),
      .defenders_depth = shape.OfTuning(0x138),
      .midfielders_depth = shape.OfTuning(0x264),
      .forwards_depth = shape.OfTuning(0x1B0),
  };
}

LineAlong Along(const Reach& reach) { return {reach.front, reach.rear}; }
LineAlong Along(const Band& band) { return {band.front, band.rear}; }
void Keep(Band& band, const LineAlong& line) { band.front = line.front, band.rear = line.rear; }

class Reader {
 public:
  Reader(PesState& s, const Shape& shape) : s_(s), shape_(shape), direction_(shape.Direction()), opponents_(TeamOf(Other(shape.side))) {}

  Team ReadTeam() {
    const uint64_t team = shape_.team;
    const Drawn& drawn = *shape_.drawn;
    const int chased_for = At<int32_t>(shape_.match + kMatchFrame) - At<int32_t>(team + kTeamChasesSince);
    return {
        .direction = direction_,
        .coach = {.attack_level = shape_.AttackLevel(),
                  .defensive_line = shape_.Setting(kDefensiveLine),
                  .compactness = shape_.Setting(kCompactness),
                  .defensive_style = DefensiveStyle(shape_.Setting(s_, kDefensiveStyle)),
                  .swarms_the_box = shape_.Told(s_, kSwarmTheBox),
                  .gegenpress = shape_.Told(s_, kGegenpress),
                  .fluid_formation = shape_.HasFluidFormation()},
        .pitch = {.goal_line = OfPitch(kPitchGoalLine), .goal_area = OfPitch(kPitchGoalArea), .box = OfPitch(kPitchBox),
                  .penalty_spot = OfPitch(kPitchPenaltySpot), .circle_radius = OfPitch(kPitchCircle)},
        .drawn = {Along(drawn.line[kDefenders]), Along(drawn.line[kMidfielders]), Along(drawn.line[kForwards])},
        .whole_team = Along(drawn.whole_team),
        .com_level = shape_.ComLevel(),
        .raises_its_line = At<int32_t>(team + kTeamRaisesLine) == kRaisesLine,
        .everybody_back = At<uint8_t>(team + kTeamEverybodyBack) != 0,
        .chases_the_game = At<uint8_t>(team + kTeamChases) && std::abs(chased_for) >= Call<int32_t>(s_, pes_fn_141E532E0),
        .has_a_presser = IsPlayer(At<uint32_t>(team + kTeamPresser)),
        .springs_the_trap = At<uint8_t>(team + kTeamTrap) == kTrapSprung,
        .trap_line = direction_ * At<float>(team + kTeamTrapLine),
        .line_by_hand = shape_.by_hand ? std::optional(shape_.hand) : std::nullopt,
        .offside_line = direction_ * At<float>(shape_.analysis + kOffsideLines + kLinesBytes * shape_.side),
        .back_line_now = At<float>(team + kTeamBackLine),
        .opponents_offside_line = direction_ * At<float>(shape_.analysis + kOffsideLines + kLinesBytes * Other(shape_.side)),
        .opponents_rearmost = direction_ * At<float>(shape_.analysis + kRearmostMen + kLinesBytes * Other(shape_.side)),
        .opponents_back_line = At<float>(opponents_ + kTeamBackLineWithTheBall),
        .opponents_line_on_the_pitch = shape_.opponents_line,
    };
  }

  Moment ReadMoment() {
    const uint64_t match = shape_.match, newest = Call<uint64_t>(s_, pes_fn_140A3E190, shape_.ball_events, 0);
    constexpr uint64_t kEventVariant = 0x1C;
    constexpr int kEventRestart = 3, kVariantGoalKick = 3;  // INF
    Moment now{
        .in_play = shape_.InPlay(),
        .restart = Restart(At<int32_t>(match + kMatchRestart)),
        .spot = direction_ * At<float>(match + kMatchSpot),
        .is_corner = Call<bool>(s_, pes_fn_140A533A0, shape_.teams, 0),
        .restart_running = At<int32_t>(match + kMatchRestartStep) != 0,
        .restart_step_two = At<int32_t>(match + kMatchRestartStep) == 2,
        .short_goal_kick = At<int32_t>(match + kMatchGoalKickKind) == kShort,
        .short_free_kick = Call<bool>(s_, pes_fn_140A63880),
        .long_goal_kick = At<int32_t>(match + kMatchGoalKickKind) == 0,
        .goal_kick_was_last = At<int32_t>(newest) == kEventRestart && At<int32_t>(newest + kEventVariant) == kVariantGoalKick,
        .free_kick = {},
        .rearmost_outfielder = {},
        .rearmost_in_throw_in = {},
        .ball = ReadBall(),
        .frames_per_second = Call<float>(s_, pes_fn_141E532D0),
        .since_kick_off = Call<uint32_t>(s_, pes_fn_140A74EC0, shape_.ball_events, match),
    };
    if (now.Taking(Restart::kFreeKick)) now.free_kick = ReadFreeKick(now.short_free_kick);
    if (now.Taking(Restart::kThrowIn)) now.rearmost_outfielder = RearmostOutfielder(), now.rearmost_in_throw_in = RearmostInTheThrowIn();
    return now;
  }

  // The men sent to cover, now or next.
  std::span<const CoveringMan> ReadCovering() {
    int n = 0;
    for (int i = 0; i < kTeamSize; ++i) {
      const Orders& orders = At<Orders[kTeamSize]>(shape_.team + kTeamOrders)[i];
      const bool covers = Action(i) == kCovers;
      if (!shape_.IsOnThePitch(i) || (!covers && orders.next_action != kCovers)) continue;
      covering_[n++] = {WhichLine(i), PlaceOf(i), direction_ * (covers ? orders.covers : orders.covers_next).x};
    }
    return {covering_.data(), size_t(n)};
  }

  std::span<const float> ReadMidfielders() {
    int n = 0;
    for (int i = 0; i < kTeamSize; ++i)
      if (shape_.IsOnThePitch(i) && WhichLine(i) == CoveringMan::kMidfielder) midfielders_[n++] = PlaceOf(i);
    return {midfielders_.data(), size_t(n)};
  }

  int SecondsInFrames(int seconds) { return Call<int32_t>(s_, pes_fn_141E532E0) * seconds; }

 private:
  uint64_t TeamOf(int side) { return Call<uint64_t>(s_, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side); }
  float OfPitch(uint64_t what) const { return shape_.OfPitch(what); }
  float PlaceOf(int place) const { return direction_ * At<float>(shape_.men[shape_.Player(place)] + kManPosition); }
  int Action(int place) const { return At<int32_t>(shape_.team + kTeamActions + 4 * place); }
  CoveringMan::Of WhichLine(int place) const { return CoveringMan::Of(At<int32_t>(shape_.team + kTeamLineOfMan + 8 * place)); }

  Ball ReadBall() {
    constexpr uint64_t kAcross = 8;
    const Vec3& way = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A57720, shape_.ball));
    float bearing;
    Call(s_, pes_fn_14046F230, AddressOf(way), AddressOf(bearing));
    return {
        .x = shape_.ball_x,
        .seen_x = direction_ * At<float>(shape_.analysis + kSeenBall),
        .from_middle = std::abs(At<float>(shape_.analysis + kSeenBall + kAcross)),
        .speed_mPerS = std::sqrt(way.y * way.y + way.x * way.x + way.z * way.z),
        .turned_from_our_goal = TurnedFromOurGoal(bearing),
        .owner = ReadMan(Call<uint32_t>(s_, pes_fn_140A627E0, shape_.teams, 0)),
        .next_man = ReadMan(At<uint32_t>(shape_.analysis + kNextMan)),
        .chaser = ReadMan(At<uint32_t>(opponents_ + kTeamChaser)),
    };
  }

  std::optional<Man> ReadMan(uint32_t player) const {
    if (!IsPlayer(player)) return {};
    return Man{int(player) / kTeamSize == shape_.side, TurnedFromOurGoal(At<float>(shape_.men[player] + kManLooks))};
  }

  float TurnedFromOurGoal(float bearing) const {
    constexpr float kToMinus = 270, kToPlus = 90;  // PES's bearings along the pitch
    return std::abs(pes::Signed(pes::Wrapped(bearing) - (direction_ == -1 ? kToPlus : kToMinus)));
  }

  std::optional<float> RearmostOutfielder() {
    uint32_t rearmost = 0xFF, next = 0xFF;
    Call(s_, pes_fn_14063FBC0, shape_.teams, shape_.side, AddressOf(rearmost), AddressOf(next));
    if (!IsPlayer(rearmost)) return {};
    return direction_ * At<float>(shape_.men[rearmost] + kManPosition);
  }

  std::optional<float> RearmostInTheThrowIn() const {
    std::optional<float> rearmost;
    for (int i = 0; i < kTeamSize; ++i)
      if (Action(i) == kTakesPartInTheRestart) {
        const float x = direction_ * At<Vec3[kTeamSize]>(shape_.team + kTeamPlaces)[i].x;
        rearmost = std::min(rearmost.value_or(std::numeric_limits<float>::infinity()), x);  // PES's minss: a man with a NaN x does not count
      }
    return rearmost;
  }

  FreeKick ReadFreeKick(bool is_short) {
    constexpr float kOn_m = 10;
    Vec3 on = At<Vec3>(shape_.match + kMatchSpot);
    const float to_our_goal = pes::Wrapped(Call<float>(s_, pes_fn_140A71240, shape_.analysis, int(direction_)));
    Call(s_, pes_fn_140A8F7C0, AddressOf(on), AddressOf(to_our_goal), kOn_m);
    return {.ten_metres_on = direction_ * on.x, .line_falls_to_goal = !shape_.with_the_ball && !is_short && !IsHeldAtTheKick() && IsAboutToBeStruck()};
  }

  // INF: by what the kicking team plans, the line does not fall back for a kick from farther than 30 m before our box.
  bool IsHeldAtTheKick() {
    constexpr uint32_t kPlan1 = 1, kOtherPlansFrom = 4;
    constexpr float kFar_m = 30;
    const uint32_t plan = At<uint32_t>(opponents_ + kTeamFreeKickPlan);
    if (plan == kPlan1) return true;
    if (plan < kOtherPlansFrom) return false;
    if (!Call<bool>(s_, pes_fn_140510B50, shape_.teams)) return true;
    const float spot = float(At<int8_t>(opponents_ + kTeamDirection)) * At<float>(shape_.match + kMatchSpot);
    return std::abs(spot - OfPitch(kPitchBox)) > kFar_m;
  }
  bool IsAboutToBeStruck() {
    constexpr float kAhead_s = 0.8f;
    return Call<bool>(s_, pes_fn_140510A70, shape_.teams, int32_t(int64_t(Call<float>(s_, pes_fn_141E532D0) * kAhead_s + 0.5f)));
  }

  PesState& s_;
  const Shape& shape_;
  float direction_;
  uint64_t opponents_;
  std::array<CoveringMan, kTeamSize> covering_;
  std::array<float, kTeamSize> midfielders_;
};

// (the shape, the team's bands, the men by lines)
void DrawLines(PesState& s) {
  const Shape& shape = At<Shape>(s.gpr[RCX]);
  const uint64_t to = s.gpr[RDX];
  MenOfALine(&men)[kLines] = At<MenByLines>(s.gpr[R8]).line;
  Reader reader(s, shape);
  const Team team = reader.ReadTeam();
  const Moment now = reader.ReadMoment();
  const Tuning tuning = TuningOf(shape);

  Band(&bands)[kLines] = BandsOf(to, shape).line;
  Lines lines{Along(bands[kDefenders]), Along(bands[kMidfielders]), Along(bands[kForwards])};
  DepthKept kept{men[kDefenders].depth_kept, men[kMidfielders].depth_kept, men[kForwards].depth_kept};
  const auto write_back = [&] {
    Keep(bands[kDefenders], lines.defenders), Keep(bands[kMidfielders], lines.midfielders), Keep(bands[kForwards], lines.forwards);
    At<float>(to + kTeamBackLineBefore) = At<Bands>(to + kTeamBands).line[kDefenders].rear;  // without the ball, in both phases
  };

  if (shape.with_the_ball) {
    StandWithTheBall(lines, kept, team, now, tuning);
    write_back();
  } else {
    At<float>(to + kTeamWantedBackLine) = StandWithoutTheBall(lines, kept, team, now, tuning);
    write_back();
    if (now.since_kick_off > uint32_t(reader.SecondsInFrames(kCoverAfterKickOff_s)))
      DropWithTheCoveringMan(lines, reader.ReadCovering(), At<float>(shape.team + kTeamBackLine), team.pitch, tuning);
    if (now.in_play || now.restart_running) {
      const float back = MidfieldersBack(reader.ReadMidfielders(), lines.midfielders.rear);
      At<float>(to + kTeamMidfieldersBack) = back;
      StepUpBehindTheMidfield(lines, back, tuning);
    }
    Keep(bands[kDefenders], lines.defenders), Keep(bands[kMidfielders], lines.midfielders);
  }
  men[kDefenders].depth_kept = kept.defenders, men[kMidfielders].depth_kept = kept.midfielders, men[kForwards].depth_kept = kept.forwards;
}

}  // namespace

PES_REPLACE(1405FBCB0, DrawLines, {s.gpr[RDX] + kTeamBands, 2 * sizeof(Bands)}, {s.gpr[RDX] + kTeamWantedBackLine, 2 * sizeof(float)},
            {s.gpr[RDX] + kTeamMidfieldersBack, sizeof(float)}, {s.gpr[R8], sizeof(MenByLines)})
