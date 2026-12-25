// Where PES draws the lines of both teams: reads what lines.hpp asks for out of PES's match and writes the lines back. Everything here knows PES's
// calling convention and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-defensive-shape.md 6, 14, 15.16.
#include <algorithm>
#include <array>
#include <cmath>

#include "../angles.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "lines.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(1408C5900) X(14063FBC0) X(140510A70) X(140510B50) X(140A3E190) X(140A48A10) X(140A48A30) X(140A533A0) X(140A57720) X(140A62180) X(140A627E0)  \
  X(140A63880) X(140A63950) X(140A71240) X(140A74EC0) X(140A8F7C0) X(14046F230) X(141E532D0) X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::team_lines;
using pes::At;
using pes::Call;

enum { RCX = 1, RDX = 2, R8 = 8 };

struct Vec3 {
  float x = 0, y = 0, z = 0;
};

constexpr uint64_t kMatchMain = 0x1436F3DC8;
constexpr int kTeamSize = 11, kPlayers = 2 * kTeamSize;

constexpr uint64_t kPitchGoalLine = 0x00, kPitchGoalArea = 0x10, kPitchBox = 0x18, kPitchPenaltySpot = 0x20, kPitchCircle = 0x44;
constexpr uint64_t kMatchPlay = 0x116C, kMatchFrame = 0x1198, kMatchRestartStep = 0x11D4, kMatchGoalKickKind = 0x14C4, kMatchRestart = 0x1554,
                   kMatchSpot = 0x155C, kMatchOnPitch = 0x1748;
constexpr int kInPlay = 1, kShort = 1;

// Of the analysis of both teams.
constexpr uint64_t kOffsideLines = 0x44, kRearmostMen = 0x38, kLinesBytes = 0x14;  // INF, the second
constexpr uint64_t kSeenBall = 0x2482C, kNextMan = 0x2483C;

constexpr uint64_t kTeamChaser = 0x78, kTeamTrapLine = 0x13C, kTeamTrap = 0x140, kTeamDirection = 0x254, kTeamPlaces = 0x4B4C, kTeamBackLine = 0x875C,
                   kTeamBackLineWithTheBall = 0x8798, kTeamLineOfMan = 0x87D0, kTeamSheet = 0x8E08, kTeamActions = 0xA2A0, kTeamComLevel = 0xA294,
                   kTeamRaisesLine = 0xA298, kTeamNoComLevel = 0xA29C, kTeamChases = 0xA53C, kTeamChasesSince = 0xA540, kTeamPresser = 0xA56C,
                   kTeamEverybodyBack = 0xB8A3, kTeamAttackLevel = 0xB8A4, kTeamFreeKickPlan = 0xB8B4;
constexpr int kRaisesLine = 3, kTrapSprung = 1, kComLevelSteps = 100;
constexpr int kDefensiveLine = 2, kCompactness = 3, kDefensiveStyle = 4;  // on the team sheet
constexpr int kGegenpress = 13, kSwarmTheBox = 11, kWholeTeam = 0xFF;     // instructions
constexpr int kTakesPartInTheRestart = 35, kCovers = 50;                  // what a man is sent to do; INF, the first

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

// The shape PES is drawing: one team, for one of the two phases.
struct Shape {
  uint64_t pitch, ball, team, unknown_18, analysis, match, men[kPlayers], squad, ball_events, tuning, teams;
  float ball_x, ball_from_middle, ball_z;
  uint8_t with_the_ball, unknown_10D[3];
  int32_t side;
  uint8_t unknown_114[0xC];
  const struct Drawn* drawn;
  uint64_t place_kinds;
  float opponents_line, hand;
  uint8_t by_hand, unknown_139[7];
};
static_assert(offsetof(Shape, squad) == 0xE0 && offsetof(Shape, teams) == 0xF8 && offsetof(Shape, with_the_ball) == 0x10C && offsetof(Shape, side) == 0x110 &&
              offsetof(Shape, drawn) == 0x120 && offsetof(Shape, opponents_line) == 0x130 && offsetof(Shape, by_hand) == 0x138);

// The formation as drawn: how far its lines reach (0x1405FA7C0).
struct Drawn {
  struct Reach {
    Line along;
    float left, right, to_the_forwards;
  } defenders, midfielders, forwards, whole_team;
};
static_assert(sizeof(Drawn) == 0x50);

// The lines as PES keeps them, for each phase.
struct Band {
  Line along;
  float unknown_08[3];
};
struct Bands {
  Band defenders, midfielders, forwards;
};
static_assert(sizeof(Bands) == 0x3C);
constexpr uint64_t kTeamBands = 0x7B10, kTeamWantedBackLine = 0x7C38, kTeamBackLineBefore = 0x7C3C, kTeamMidfieldersBack = 0x7C50;
constexpr uint64_t kKeptDefenders = 0x5C, kKeptMidfielders = 0xC4, kKeptForwards = 0x12C;  // in the table of the men by lines

uint64_t AddressOf(const auto& v) { return reinterpret_cast<uint64_t>(&v); }
bool IsPlayer(uint32_t number) { return number < kPlayers; }
int Other(int side) { return side == 0; }

// basePosition.o as it lies in memory.
Tuning TuningAt(uint64_t at) {
  const auto number = [at](uint64_t offset) { return At<float>(at + offset); };
  return {
      .highest_line_ball_shift = number(0x14C),
      .deepest_line_ball_shift = number(0x150),
      .frontline_pressure_shift = number(0x18),
      .all_out_defence_shift = number(0x1C),
      .attacking_level_shift = number(0x20),
      .raised_line_shift = number(0x24),
      .distance_to_ball = number(0x248),
      .distance_to_ball_varies = At<int32_t>(at + 0x210),
      .length_frontline_pressure = number(0x21C),
      .length_all_out_defence = number(0x220),
      .length_all_back = number(0x224),
      .shorter_per_compactness = number(0x6C),
      .midfield_percent = number(0xD4),
      .midfield_percent_deep = number(0xD8),
      .midfield_drops_behind_ball = number(0xDC),
      .midfield_percent_cautious = number(0x10),
      .midfield_drops_cautious = number(0xE0),
      .midfield_depth = number(0xAC),
      .midfield_rear_drops = number(0x260),
      .gap_to_midfield = number(0x278),
      .gap_to_midfield_cautious = number(0x27C),
      .mirrors_the_opponents = At<uint8_t>(at + 0x109) != 0,
      .cover_drop_divisor = number(0xFC),
      .few_are_back = number(0x26C),
      .step_up_divisor = number(0x30),
      .length = number(0x228),
      .shorter_by = number(0x158),
      .shorter_by_short_goal_kick = number(0x15C),
      .forwards_deepest_ball = number(0x0C),
      .forwards_highest_ball = number(0x38),
      .forwards_go_up_late = At<uint8_t>(at + 0x364) != 0,
      .kick_off_line = number(0x214),
      .midfield_share_throw_in = number(0x194),
      .gap_midfield_to_forwards = number(0x280),
      .defenders_depth = number(0x138),
      .midfielders_depth = number(0x264),
      .forwards_depth = number(0x1B0),
  };
}

class Reader {
 public:
  Reader(PesState& s, const Shape& shape) : s_(s), shape_(shape), direction_(At<int8_t>(shape.team + kTeamDirection)), opponents_(TeamOf(Other(shape.side))) {}

  Team ReadTeam() {
    const uint64_t team = shape_.team;
    const Drawn& drawn = *shape_.drawn;
    const int chased_for = At<int32_t>(shape_.match + kMatchFrame) - At<int32_t>(team + kTeamChasesSince);
    return {
        .direction = direction_,
        .coach = {.attack_level = At<int32_t>(team + kTeamAttackLevel),
                  .defensive_line = Setting(kDefensiveLine),
                  .compactness = Setting(kCompactness),
                  .defensive_style = DefensiveStyle(Call<int32_t>(s_, pes_fn_140A62180, shape_.teams, shape_.side, kDefensiveStyle)),
                  .swarms_the_box = Told(kSwarmTheBox),
                  .gegenpress = Told(kGegenpress),
                  .fluid_formation = Call<bool>(s_, pes_fn_1408C5900, team + kTeamSheet)},
        .pitch = {.goal_line = OfPitch(kPitchGoalLine), .goal_area = OfPitch(kPitchGoalArea), .box = OfPitch(kPitchBox),
                  .penalty_spot = OfPitch(kPitchPenaltySpot), .circle_radius = OfPitch(kPitchCircle)},
        .drawn = {drawn.defenders.along, drawn.midfielders.along, drawn.forwards.along},
        .whole_team = drawn.whole_team.along,
        .com_level = At<uint8_t>(team + kTeamNoComLevel) ? 0 : At<int32_t>(team + kTeamComLevel) / kComLevelSteps,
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
        .in_play = At<int32_t>(match + kMatchPlay) == kInPlay,
        .restart = Restart(At<int32_t>(match + kMatchRestart)),
        .spot = direction_ * At<float>(match + kMatchSpot),
        .is_corner = Call<bool>(s_, pes_fn_140A533A0, shape_.teams, 0),
        .restart_running = At<int32_t>(match + kMatchRestartStep) != 0,
        .restart_step_two = At<int32_t>(match + kMatchRestartStep) == 2,
        .short_goal_kick = At<int32_t>(match + kMatchGoalKickKind) == kShort,
        .short_free_kick = Call<bool>(s_, pes_fn_140A63880),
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
      if (!IsOnThePitch(i) || (!covers && orders.next_action != kCovers)) continue;
      covering_[n++] = {LineOf(i), Along(i), direction_ * (covers ? orders.covers : orders.covers_next).x};
    }
    return {covering_.data(), size_t(n)};
  }

  std::span<const float> ReadMidfielders() {
    int n = 0;
    for (int i = 0; i < kTeamSize; ++i)
      if (IsOnThePitch(i) && LineOf(i) == CoveringMan::kMidfielder) midfielders_[n++] = Along(i);
    return {midfielders_.data(), size_t(n)};
  }

  int SecondsInFrames(int seconds) { return Call<int32_t>(s_, pes_fn_141E532E0) * seconds; }

 private:
  uint64_t TeamOf(int side) { return Call<uint64_t>(s_, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side); }
  float OfPitch(uint64_t what) const { return At<float>(shape_.pitch + what); }
  bool Told(int instruction) { return Call<bool>(s_, pes_fn_140A63950, shape_.teams, shape_.side, instruction, kWholeTeam); }

  // One of the five numbers on the team sheet, of the plan that is on.
  int Setting(int which) const {
    constexpr uint64_t kNumbers = 4;
    constexpr uint32_t kPlans = 3, kSettings = 5;
    const uint64_t sheet = shape_.team + kTeamSheet;
    const uint32_t plan = At<uint32_t>(sheet);
    return plan < kPlans ? At<uint8_t>(sheet + kNumbers + kSettings * plan + which) : 0;
  }

  int Player(int place) const { return shape_.side * kTeamSize + place; }
  bool IsOnThePitch(int place) const { return At<uint8_t>(shape_.match + kMatchOnPitch + Player(place)) != 0; }
  float Along(int place) const { return direction_ * At<float>(shape_.men[Player(place)] + kManPosition); }
  int Action(int place) const { return At<int32_t>(shape_.team + kTeamActions + 4 * place); }
  CoveringMan::Of LineOf(int place) const { return CoveringMan::Of(At<int32_t>(shape_.team + kTeamLineOfMan + 8 * place)); }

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
        rearmost = rearmost ? std::min(*rearmost, x) : x;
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
  const uint64_t to = s.gpr[RDX], men = s.gpr[R8];
  Reader reader(s, shape);
  const Team team = reader.ReadTeam();
  const Moment now = reader.ReadMoment();
  const Tuning tuning = TuningAt(shape.tuning);

  Bands& bands = At<Bands[2]>(to + kTeamBands)[shape.with_the_ball];
  Lines lines{bands.defenders.along, bands.midfielders.along, bands.forwards.along};
  DepthKept kept{At<float>(men + kKeptDefenders), At<float>(men + kKeptMidfielders), At<float>(men + kKeptForwards)};
  const auto write_back = [&] {
    bands.defenders.along = lines.defenders, bands.midfielders.along = lines.midfielders, bands.forwards.along = lines.forwards;
    At<float>(to + kTeamBackLineBefore) = At<Bands>(to + kTeamBands).defenders.along.rear;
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
    bands.defenders.along = lines.defenders, bands.midfielders.along = lines.midfielders;
  }
  At<float>(men + kKeptDefenders) = kept.defenders, At<float>(men + kKeptMidfielders) = kept.midfielders, At<float>(men + kKeptForwards) = kept.forwards;
}

}  // namespace

PES_REPLACE(1405FBCB0, DrawLines, {s.gpr[RDX] + kTeamBands, 2 * sizeof(Bands)}, {s.gpr[RDX] + kTeamWantedBackLine, 2 * sizeof(float)},
            {s.gpr[RDX] + kTeamMidfieldersBack, sizeof(float)}, {s.gpr[R8] + kKeptDefenders, sizeof(float)}, {s.gpr[R8] + kKeptMidfielders, sizeof(float)},
            {s.gpr[R8] + kKeptForwards, sizeof(float)})
