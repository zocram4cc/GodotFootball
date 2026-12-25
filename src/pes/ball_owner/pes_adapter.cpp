// Where PES decides which team has the ball: reads what owner.hpp asks for out of PES's match. Everything here knows PES's calling convention and
// addresses; nothing else in this directory does.
#include "../pes_call.hpp"
#include "../pes_math.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "owner.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                      \
  X(140A3C950) /* (match) -> play goes on */ X(140A6E5E0) /* (action) -> a first touch */ X(140A6E340) /* (action) -> a pass or shot */ \
  X(141E532E0) /* -> ticks a second */ X(1404F4AE0) /* (match, settings, side) -> the way it attacks, 1 or -1 */
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::ball_owner;
using namespace pes::touch;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1 };

constexpr uint64_t kInfoUnknown1470 = 0x1470;
// PES's "team tick": what one side's thinking begins with.
constexpr uint64_t kTickSide = 0x08, kTickTeams = 0x6D48, kTickTeam = 0x6D50;

float DistanceOnTheGround(const Vec3& a, const Vec3& b) { return pes::LengthOnTheGround({a.x - b.x, 0, a.z - b.z}); }

class Asked {
 public:
  Asked(PesState& s, uint64_t tick)
      : s_(s), match_(Match()), ball_(TheBall()), side_(At<int32_t>(tick + kTickSide)),
        teams_(At<uint64_t>(tick + kTickTeams)), team_(At<uint64_t>(tick + kTickTeam)), analysis_(At<uint64_t>(teams_ + kTeamsAnalysis)),
        soonest_(At<Ranking>(analysis_ + kAnalysisSoonest)), last_(EventBack(s, teams_, 0)),
        second_(Call<uint32_t>(s, pes_fn_141E532E0)) {}

  // Writes the answer, and with it the way the side attacks. True: the ball has changed sides.
  bool Decide() {
    const bool had = At<uint8_t>(team_ + kTeamHasTheBall) != 0, has = HasTheBall(had);
    At<uint8_t>(team_ + kTeamHasTheBall) = has;
    const int8_t forward = Call<int8_t>(s_, pes_fn_1404F4AE0, match_, At<uint64_t>(Main() + kMainSettings), side_);
    At<int8_t>(team_ + kTeamForward) = forward;
    At<float>(team_ + kTeamHeading) = At<float[2]>(analysis_ + kAnalysisHeadings)[forward == 1];
    return had != has;
  }

 private:
  bool HasTheBall(bool had) {
    if (const std::optional<bool> answer = HasTheBallWithoutARace(SituationOf(had), second_)) return *answer;
    const uint32_t man = At<uint32_t>(analysis_ + kAnalysisPassedTo);
    if (!IsPlayer(man) || IsOpen(RaceOf(man), second_)) return had;
    const bool his_side_has_it = At<uint8_t>(TeamOf(s_, SideOf(man)) + kTeamHasTheBall) != 0;
    if (!his_side_has_it && At<uint8_t>(InfoOf(s_, soonest_.First(!side_)) + kInfoUnknown1470)) return had;
    return SideOf(man) == side_;
  }

  Situation SituationOf(bool had) {
    const int32_t play = At<int32_t>(match_ + kMatchPlay);
    const bool is_dead = play == kUnknown3 || (play == kRestarts && !Call<bool>(s_, pes_fn_140A3C950, match_));
    const uint32_t man = At<uint32_t>(analysis_ + kAnalysisManOnTheBall);
    const bool is_early = At<uint32_t>(match_ + kMatchTicksPlayed) < kPes.early_s * second_;
    Situation now{.side = side_, .has_the_ball = had, .last = Last()};
    if (is_dead) now.restarts = At<int32_t>(match_ + kMatchRestarts);
    now.both_reach_it = IsPlayer(soonest_.First(0)) && IsPlayer(soonest_.First(1));
    if (IsPlayer(man)) now.side_of_the_man_on_the_ball = SideOf(man);
    now.last_is_not_to_be_read = last_.kind == Event::kPass3 && (last_.unknown_40 == 3 || last_.unknown_40 == 4) && !ball_.unknown_0080;
    now.is_early_and_last_counts = is_early && last_.unknown_2D && last_.unknown_1C >= 3 && last_.unknown_1C <= 5;
    return now;
  }

  Race RaceOf(uint32_t man) {
    const int side = SideOf(man);
    const uint64_t his_team = TeamOf(s_, side);
    const Vec3 ball = At<Vec3>(analysis_ + kAnalysisBall);
    const uint32_t rival = soonest_.First(!side), their_man = At<uint32_t>(TeamOf(s_, !side) + kTeamManForTheBall);
    Race race{
        .his_side_has_the_ball = At<uint8_t>(his_team + kTeamHasTheBall) != 0,
        .he_is_the_keeper = At<int32_t>(his_team + kTeamPlaceKinds + sizeof(int32_t) * (man % kTeamSize)) == kGoalkeeper,
        .his_side = side,
        .he_plays_it = PlaysTheBall(DoingOf(s_, man)),
        .up_the_pitch = float(At<int8_t>(his_team + kTeamForward)) * ball.x,
        .height = ball_.In(0).y,
        .height_now = ball_.unknown_0004,
        .last = Last(),
        .his_ticks = soonest_.Of(man),
        .distance_squared = At<Ranking>(analysis_ + kAnalysisNearest).Of(man),
        .runs_past_him = pes::AngleBetween(pes::BearingOf(ball_.moves), pes::Wrapped(At<float>(analysis_ + kAnalysisWayToHim + sizeof(float) * man))),
        .distance = DistanceOnTheGround(MotionOf(s_, man).at, ball),
    };
    if (IsPlayer(rival) && At<uint8_t>(match_ + kMatchOnPitch + rival))
      race.first_of_the_others = {true, soonest_.Of(rival), At<Ranking>(analysis_ + kAnalysisDistances + kDistancesBytes * rival).Of(man)};
    if (IsPlayer(their_man)) race.distance_of_their_man = DistanceOnTheGround(MotionOf(s_, their_man).at, ball);
    return race;
  }

  LastEvent Last() {
    const uint32_t player = PlayerOf(s_, teams_, last_);
    LastEvent last{.is_pass = last_.IsPass(), .is_shot = last_.kind == Event::kShot, .ticks_ago = At<uint32_t>(match_ + kMatchTick) - last_.tick};
    if (IsPlayer(player)) last.side = SideOf(player);
    return last;
  }

  bool PlaysTheBall(const Doing& he) {
    return (Call<bool>(s_, pes_fn_140A6E5E0, int32_t(he.action)) && !he.TouchIsDone()) || (Call<bool>(s_, pes_fn_140A6E340, int32_t(he.action)) && !he.KickIsDone());
  }

  PesState& s_;
  const uint64_t match_;
  const pes::touch::Ball& ball_;
  const int32_t side_;
  const uint64_t teams_, team_, analysis_;
  const Ranking& soonest_;
  const Event& last_;
  const uint32_t second_;
};

// (team tick) -> the ball has changed sides
void DecideWhoHasTheBall(PesState& s) {
  const bool changed = Asked(s, s.gpr[RCX]).Decide();
  s.gpr[RAX] = changed;
}

}  // namespace

PES_REPLACE_ANSWERS(1404FE9C0, DecideWhoHasTheBall, 1, {pes::At<uint64_t>(s.gpr[RCX] + kTickTeam) + kTeamHeading, 6})
