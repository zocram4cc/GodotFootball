// Where PES puts the men of the team without the ball to their places: reads what places.hpp asks for out of PES's match and writes the places back.
// Everything here knows PES's calling convention and addresses; nothing else in this directory does.
#include <algorithm>
#include <array>
#include <cmath>

#include "../angles.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "places.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X) X(14063FDC0) X(1406405C0) X(140687A80) X(140A48A30) X(140A627E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

namespace places = pes::line_places;
using namespace pes::shape;
using pes::At;
using pes::Call;

enum { RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kManLooks = 0x554, kManPosition = 0x55C, kTeamHeading = 0x250;
constexpr uint64_t kTeamConcepts = 0xB6E8;  // a byte for each of PES's tactical moves: is it running (docs/re/pes-re-tactics.md 2.1)
constexpr int kLineDown = 0x22, kLineUp = 0x23, kRetreatBlock = 0x25;
constexpr uint64_t kTeamRetreats = 0xC12A;  // INF

// In the copy of the team PES works on. Of the drawn places it keeps two, one a phase of the match: in play and stopped.
constexpr uint64_t kKindsMoved = 0x3F8C, kKindsNow = 0x3FB8;    // what each man is in the formation, by both
constexpr uint64_t kLineAndIndex = 0x7B88, kBackLineAsked = 0x7C40, kMidfieldAsked = 0x7C44, kDefendersAre = 0x7D58, kMidfieldersAre = 0x7D5C;
struct LineAndIndex {
  int32_t line;
  uint8_t index, unknown_05[3];
};
constexpr int kFullBack = 2, kNobody = -1;

places::Tuning TuningOf(const Shape& shape) {
  return {
      .stretches_the_drawing = shape.SwitchedOn(0x108),
      .follows_the_drawing = shape.SwitchedOn(0x109),
      .equal_distances = shape.SwitchedOn(0x136),
      .moves_over = shape.SwitchedOn(0x10A),
      .moves_over_from = shape.OfTuning(0x118),
      .moves_over_to = shape.OfTuning(0x114),
      .moves_over_depth_full = shape.OfTuning(0x110),
      .moves_over_depth_none = shape.OfTuning(0x10C),
      .moves_over_percent = shape.OfTuning(0x11C),
  };
}

class Placing {
 public:
  Placing(PesState& s, const Shape& shape, uint64_t copy, Vec3 (&place)[kTeamSize])
      : s_(s), shape_(shape), copy_(copy), place_(place), direction_(shape.Direction()), bands_(BandsOf(copy, shape)), tuning_(TuningOf(shape)) {}

  void Place() {
    const places::Lines lines = ReadLines();
    const places::Ball ball{.x = direction_ * SeenBall().x, .z = direction_ * SeenBall().z, .reference_x = shape_.ball_x, .reference_z = direction_ * shape_.ball_z};
    ReadDrawnLines();
    const places::Team team = ReadTeam();

    std::array<places::Man, kTeamSize> men;
    std::array<int, kTeamSize> who;
    int n = 0;
    const int leader = LeadingForward();
    for (int i = 0; i < kTeamSize; ++i)
      if (shape_.IsOnThePitch(i) && shape_.kinds[i] != 0 && ReadMan(i, leader, men[n])) who[n++] = i;

    const std::span<const places::Man> all{men.data(), size_t(n)};
    const places::Foremost foremost = follows_the_drawing_ ? places::ForemostOf(all, lines, team, ball) : places::Foremost{};
    for (int k = 0; k < n; ++k) {
      const places::Place to = places::PlaceOf(men[k], lines, foremost, team, ball, tuning_);
      place_[who[k]].x = to.x, place_[who[k]].z = to.z;
      LineAndIndex& entry = At<LineAndIndex[2][kTeamSize]>(copy_ + kLineAndIndex)[shape_.with_the_ball][who[k]];
      entry.line = men[k].line, entry.index = uint8_t(men[k].index);
    }

    const float added = At<uint8_t>(shape_.team + kTeamRetreats) ? places::kRetreats_m : 0;
    const places::Edges& midfield = lines.line[kMidfielders];
    At<float>(copy_ + kBackLineAsked) = lines.line[kDefenders].rear + added;
    At<float>(copy_ + kMidfieldAsked) = (midfield.rear - midfield.front) * places::kMiddlePercent / 100.0f + midfield.front + added;
  }

 private:
  const Vec3& SeenBall() const { return At<Vec3>(shape_.analysis + kSeenBall); }
  bool IsRunning(int concept_number) const { return At<uint8_t>(shape_.team + kTeamConcepts + concept_number) != 0; }
  bool IsOutermost(int place, bool near_the_ball) { return Call<bool>(s_, pes_fn_1406405C0, shape_.teams, copy_, shape_.Player(place), int(near_the_ball)); }

  // --- The lines

  places::Lines ReadLines() {
    places::Lines lines;
    for (int i = 0; i < kLines; ++i) lines.line[i] = {bands_.line[i].front, bands_.line[i].rear};
    const float back_line = lines.line[kDefenders].rear;

    const float defenders_are = direction_ * DefendersAre();
    // PES asks these two of the match's team, "line up" below of the team it works on
    const auto running_in_match = [&](int concept_number) {
      return At<uint8_t>(Call<uint64_t>(s_, pes_fn_140A48A30, Main(), shape_.side) + kTeamConcepts + concept_number) != 0;
    };
    if (shape_.InPlay() && !running_in_match(kRetreatBlock) && !running_in_match(kLineDown)) {
      Vec3 ball_goes_to;
      Call(s_, pes_fn_14063FDC0, AddressOf(ball_goes_to), shape_.teams);
      places::StayWithTheMen(lines, defenders_are, direction_ * ball_goes_to.x, shape_.by_hand != 0);
    }
    if (IsRunning(kLineUp)) places::PushUp(lines, back_line, direction_ * SeenBall().x);
    if (shape_.Told(s_, kDeepDefensiveLine) && (shape_.InPlay() || At<int32_t>(shape_.match + kMatchRestart) == kThrowIn))
      if (const uint32_t man = OpponentOnTheBall(); IsPlayer(man))
        places::Deepen(lines, back_line, direction_ * SeenBall().x, shape_.OfPitch(kPitchBox), shape_.OfPitch(kPitchGoalLine),
                       pes::AngleBetween(pes::Wrapped(At<float>(shape_.men[man] + kManLooks)), pes::Wrapped(At<float>(Opponents() + kTeamHeading))));
    return lines;
  }
  static constexpr int kThrowIn = 2;

  // Along the pitch, not in the team's frame. PES notes it, and the same for the midfielders.
  float DefendersAre() {
    const float back_line = bands_.line[kDefenders].rear;
    const float defenders = MenAre(kDefenders, At<float>(shape_.analysis + kOffsideLines + kLinesBytes * shape_.side));
    At<float>(copy_ + kDefendersAre) = defenders;
    At<float>(copy_ + kMidfieldersAre) = MenAre(kMidfielders, direction_ * std::abs(bands_.line[kMidfielders].front - back_line) + defenders);
    return defenders;
  }

  float MenAre(Line line, float where) {
    std::array<float, kTeamSize> men;
    int n = 0;
    for (int i = 0; i < kTeamSize; ++i)
      if (At<int32_t>(copy_ + kKindsNow + 4 * i) != 0 && At<LineAndIndex>(copy_ + kLineAndIndex + sizeof(LineAndIndex) * i).line == line)
        men[n++] = At<float>(shape_.men[shape_.Player(i)] + kManPosition);
    if (n == 0) return bands_.line[line].rear;  // PES forgets to turn it to the pitch
    return places::WhereTheMenAre({men.data(), size_t(n)}, where);
  }

  uint64_t Opponents() { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), Other(shape_.side)); }
  uint32_t OpponentOnTheBall() {
    const uint32_t owner = Call<uint32_t>(s_, pes_fn_140A627E0, shape_.teams, 0);
    return IsPlayer(owner) ? owner : At<uint32_t>(Opponents() + kTeamChaser);
  }

  // --- The men

  places::Team ReadTeam() {
    const Reach& whole = shape_.drawn->whole_team;
    const float depth = whole.front - whole.rear;
    places::Team team{
        .attack_level = shape_.AttackLevel(),
        .back_line_made_anew = Call<bool>(s_, pes_fn_140687A80, AddressOf(shape_), AddressOf(anew_), AddressOf(men_anew_)),
        .offside_line = direction_ * At<float>(shape_.analysis + kOffsideLines + kLinesBytes * shape_.side),
        .circle_radius = shape_.OfPitch(kPitchCircle),
        .touch_line = shape_.OfPitch(kPitchTouchLine),
        .drawn = {},
        .drawn_rear = whole.rear,
        .stretch = depth > 0 ? (bands_.line[kForwards].front - bands_.line[kDefenders].rear) / depth : 0,
    };
    for (int i = 0; i < kLines; ++i) team.drawn[i] = {shape_.drawn->line[i].front, shape_.drawn->line[i].rear, shape_.drawn->line[i].left, shape_.drawn->line[i].right};
    made_anew_ = team.back_line_made_anew;
    return team;
  }

  // The men of each line of the drawing, from left to right.
  void ReadDrawnLines() {
    follows_the_drawing_ = shape_.HasFluidFormation() && tuning_.follows_the_drawing;
    if (!follows_the_drawing_) return;
    for (int i = 0; i < kTeamSize; ++i)
      if (const int kind = At<int32_t>(copy_ + kKindsMoved + 4 * i); kind != 0) {
        DrawnLine& line = drawn_lines_[LineOf(kind)];
        line.man[line.men++] = i;
      }
    for (DrawnLine& line : drawn_lines_)
      std::stable_sort(line.man.begin(), line.man.begin() + line.men, [&](int a, int b) { return DrawnPlace(a).z < DrawnPlace(b).z; });
  }
  const Vec3& DrawnPlace(int i) const { return At<Vec3[2][kTeamSize]>(copy_ + kTeamPlacesMoved)[!shape_.InPlay()][i]; }

  bool ReadMan(int i, int leader, places::Man& man) {
    const Line which = LineOf(shape_.kinds[i]);
    const MenOfALine& line = (made_anew_ && men_anew_ >> i & 1 ? anew_ : *shape_.by_lines).line[which];
    const auto* end = line.man + line.men;
    const auto* found = std::find_if(line.man, end, [i](const MenOfALine::Man& m) { return m.place == i; });
    if (found == end) return false;
    const int index = int(found - line.man);
    const bool may_be_winger = which == kForwards && line.men >= places::kMenWithWings;
    man = {
        .line = places::LineOf(which),
        .index = index,
        .men = line.men,
        .left = line.left,
        .right = line.right,
        .drawn = {place_[i].x, place_[i].z},
        .drawn_at_his_index = {},
        .counter_target = shape_.Told(s_, kCounterTarget, shape_.Player(i)),
        .leads_the_line = i == leader,
        .is_full_back = At<int32_t>(copy_ + kKindsNow + 4 * i) == kFullBack,
        .is_outermost = may_be_winger && IsOutermost(i, false),
        .is_outermost_near_ball = may_be_winger && IsOutermost(i, true),
    };
    if (const DrawnLine& drawn = drawn_lines_[which]; follows_the_drawing_ && drawn.men == bands_.line[which].men) {
      const Vec3& at = DrawnPlace(index < drawn.men ? drawn.man[index] : 0);
      man.drawn_at_his_index = places::Place{at.x, at.z};
    }
    return true;
  }

  // The man with the instruction Counter Target or the only forward leads. Else PES weighs who stands foremost and most central, but never keeps the best
  // it has found: the last forward of the squad list leads.
  int LeadingForward() {
    int leader = kNobody;
    for (int i = 0; i < kTeamSize; ++i) {
      if (!shape_.IsOnThePitch(i) || shape_.kinds[i] == 0 || LineOf(shape_.kinds[i]) != kForwards) continue;
      leader = i;
      if (shape_.by_lines->line[kForwards].on_the_pitch < 2 || shape_.Told(s_, kCounterTarget, shape_.Player(i))) break;
    }
    return leader;
  }

  struct DrawnLine {
    std::array<int, kTeamSize> man;
    int men = 0;
  };

  PesState& s_;
  const Shape& shape_;
  uint64_t copy_;
  Vec3 (&place_)[kTeamSize];
  float direction_;
  const Bands& bands_;
  places::Tuning tuning_;
  bool follows_the_drawing_ = false, made_anew_ = false;
  std::array<DrawnLine, kLines> drawn_lines_;
  MenByLines anew_{};
  uint32_t men_anew_ = 0;  // a bit for each man of it
};

// (the shape, the copy of the team, the places)
void PlaceTheMen(PesState& s) { Placing(s, At<Shape>(s.gpr[RCX]), s.gpr[RDX], At<Vec3[kTeamSize]>(s.gpr[R8])).Place(); }

}  // namespace

PES_REPLACE(140682770, PlaceTheMen, {s.gpr[R8], kTeamSize * sizeof(Vec3)}, {s.gpr[RDX] + kLineAndIndex, 2 * kTeamSize * sizeof(LineAndIndex)},
            {s.gpr[RDX] + kBackLineAsked, 2 * sizeof(float)}, {s.gpr[RDX] + kDefendersAre, 2 * sizeof(float)})
