// Where PES decides which team has the ball: reads what owner.hpp asks for out of PES's match. Everything here knows PES's calling convention and
// addresses; nothing else in this directory does.
#include <cmath>
#include <cstddef>

#include "../pes_call.hpp"
#include "../pes_math.hpp"
#include "../pes_replace.hpp"
#include "owner.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                     \
  X(140A48A30) /* (match, side) -> its team */ X(140A48A10) /* (match, player) -> his motion */ X(140A48910) /* (match, player) -> his body */ \
  X(140A489F0) /* (match, player) -> his info */ X(140A3E190) /* (events, how far back) -> the event */                                       \
  X(140A62EA0) /* (teams, side and place) -> the player */ X(140A3C950) /* (match) -> play goes on */                                         \
  X(140A6E5E0) /* (action) -> a first touch */ X(140A6E340) /* (action) -> a pass or shot */ X(141E532E0) /* -> ticks a second */             \
  X(1404F4AE0) /* (match, settings, side) -> the way it attacks, 1 or -1 */
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::ball_owner;
using pes::At;
using pes::Call;
using pes::ball_flight::Vec3;

enum { RAX = 0, RCX = 1 };

constexpr uint64_t kMatchMain = 0x1436F3DC8;
constexpr uint64_t kMainBall = 0x40, kMainMatch = 0x270, kMainSettings = 0x2C0;
constexpr uint64_t kMatchPlay = 0x116C, kMatchTick = 0x1198, kMatchTicksPlayed = 0x119C, kMatchRestarts = 0x1558, kMatchOnPitch = 0x1748;
enum Play : int32_t { kGoesOn = 1, kRestarts = 2, kUnknown3 = 3 };
constexpr uint64_t kBallHeightNow = 0x04, kBallUnknown80 = 0x80, kBallTrack = 0x88, kBallMovement = 0x2948;
constexpr uint64_t kTeamManForTheBall = 0x78, kTeamHeading = 0x250, kTeamForward = 0x254, kTeamHasTheBall = 0x255, kTeamPlaceKinds = 0x4C00;
constexpr int kGoalkeeper = 0;
constexpr uint64_t kMotionPosition = 0x55C;
constexpr uint64_t kInfoUnknown1470 = 0x1470;

// PES's "team tick": what one side's thinking begins with.
constexpr uint64_t kTickSide = 0x08, kTickTeams = 0x6D48, kTickTeam = 0x6D50;
constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsEvents = 0xE0;
constexpr uint64_t kAnalysisHeadings = 0x228D4;    // of an attack towards -x, then towards +x
constexpr uint64_t kAnalysisDistances = 0x22E4C, kDistancesBytes = 200;  // squared, from each man to all
constexpr uint64_t kAnalysisNearest = 0x2470C;     // squared distances to the ball
constexpr uint64_t kAnalysisWayToHim = 0x247D4;    // INF: the direction of each man from the ball
constexpr uint64_t kAnalysisBall = 0x2482C, kAnalysisPassedTo = 0x2483C, kAnalysisSoonest = 0x24840;
constexpr uint64_t kAnalysisManOnTheBall = 0x2601C;

constexpr uint32_t kTeamSize = 11, kPlayers = 2 * kTeamSize;
bool IsPlayer(uint32_t number) { return number < kPlayers; }
int SideOf(uint32_t player) { return player >= kTeamSize; }

// Both sides' men, the first at the ball first.
struct Ranking {
  struct Man {
    uint32_t number;
    float value;
  };
  Man men[2][kTeamSize];
  uint8_t unknown_B0[2];
  uint8_t place[kPlayers];  // where a player stands in his side's

  uint32_t First(int side) const { return men[side][0].number; }
  float Of(uint32_t player) const { return men[SideOf(player)][place[player]].value; }
};
static_assert(offsetof(Ranking, place) == 0xB2);

struct Event {
  enum Kind : int32_t { kPass1 = 1, kPass2 = 2, kPass3 = 3, kShot = 5, kPass16 = 16 };
  Kind kind;
  uint64_t who;  // side and place in it
  uint32_t unknown_0C, tick;
  uint8_t unknown_14[8];
  int32_t unknown_1C;
  uint8_t unknown_20[0x2D - 0x20], unknown_2D, unknown_2E[0x40 - 0x2E];
  int32_t unknown_40;

  bool IsPass() const { return kind == kPass1 || kind == kPass2 || kind == kPass3 || kind == kPass16; }
} __attribute__((packed));
static_assert(offsetof(Event, who) == 0x04 && offsetof(Event, tick) == 0x10 && offsetof(Event, unknown_1C) == 0x1C && offsetof(Event, unknown_40) == 0x40);

struct Body {
  uint8_t unknown_00;
  int8_t action;
  uint8_t unknown_02[6];
  uint32_t flags;
};
constexpr int kTouchIsDone = 22, kKickIsDone = 9;  // INF: bits of the flags

float DistanceOnTheGround(const Vec3& a, const Vec3& b) { return pes::LengthOnTheGround({a.x - b.x, 0, a.z - b.z}); }

class Asked {
 public:
  Asked(PesState& s, uint64_t tick)
      : s_(s), main_(At<uint64_t>(kMatchMain)), match_(At<uint64_t>(main_ + kMainMatch)), ball_(At<uint64_t>(main_ + kMainBall)), side_(At<int32_t>(tick + kTickSide)),
        teams_(At<uint64_t>(tick + kTickTeams)), team_(At<uint64_t>(tick + kTickTeam)), analysis_(At<uint64_t>(teams_ + kTeamsAnalysis)),
        soonest_(At<Ranking>(analysis_ + kAnalysisSoonest)), last_(At<Event>(Call<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(teams_ + kTeamsEvents), 0))),
        second_(Call<uint32_t>(s, pes_fn_141E532E0)) {}

  // Writes the answer, and with it the way the side attacks. True: the ball has changed sides.
  bool Decide() {
    const bool had = At<uint8_t>(team_ + kTeamHasTheBall) != 0, has = HasTheBall(had);
    At<uint8_t>(team_ + kTeamHasTheBall) = has;
    const int8_t forward = Call<int8_t>(s_, pes_fn_1404F4AE0, match_, At<uint64_t>(main_ + kMainSettings), side_);
    At<int8_t>(team_ + kTeamForward) = forward;
    At<float>(team_ + kTeamHeading) = At<float[2]>(analysis_ + kAnalysisHeadings)[forward == 1];
    return had != has;
  }

 private:
  bool HasTheBall(bool had) {
    if (const std::optional<bool> answer = HasTheBallWithoutARace(SituationOf(had), second_)) return *answer;
    const uint32_t man = At<uint32_t>(analysis_ + kAnalysisPassedTo);
    if (!IsPlayer(man) || IsOpen(RaceOf(man), second_)) return had;
    const bool his_side_has_it = At<uint8_t>(Team(SideOf(man)) + kTeamHasTheBall) != 0;
    if (!his_side_has_it && At<uint8_t>(Call<uint64_t>(s_, pes_fn_140A489F0, main_, soonest_.First(!side_)) + kInfoUnknown1470)) return had;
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
    now.last_is_not_to_be_read = last_.kind == Event::kPass3 && (last_.unknown_40 == 3 || last_.unknown_40 == 4) && !At<uint8_t>(ball_ + kBallUnknown80);
    now.is_early_and_last_counts = is_early && last_.unknown_2D && last_.unknown_1C >= 3 && last_.unknown_1C <= 5;
    return now;
  }

  Race RaceOf(uint32_t man) {
    const int side = SideOf(man);
    const uint64_t his_team = Team(side), body = Call<uint64_t>(s_, pes_fn_140A48910, main_, man);
    const Vec3 ball = At<Vec3>(analysis_ + kAnalysisBall);
    const uint32_t rival = soonest_.First(!side), their_man = At<uint32_t>(Team(!side) + kTeamManForTheBall);
    Race race{
        .his_side_has_the_ball = At<uint8_t>(his_team + kTeamHasTheBall) != 0,
        .he_is_the_keeper = At<int32_t>(his_team + kTeamPlaceKinds + sizeof(int32_t) * (man % kTeamSize)) == kGoalkeeper,
        .his_side = side,
        .he_plays_it = PlaysTheBall(At<Body>(body)),
        .up_the_pitch = float(At<int8_t>(his_team + kTeamForward)) * ball.x,
        .height = At<Vec3>(ball_ + kBallTrack).y,
        .height_now = At<float>(ball_ + kBallHeightNow),
        .last = Last(),
        .his_ticks = soonest_.Of(man),
        .distance_squared = At<Ranking>(analysis_ + kAnalysisNearest).Of(man),
        .runs_past_him = pes::AngleBetween(pes::BearingOf(At<Vec3>(ball_ + kBallMovement)), pes::Wrapped(At<float>(analysis_ + kAnalysisWayToHim + sizeof(float) * man))),
        .distance = DistanceOnTheGround(Position(man), ball),
    };
    if (IsPlayer(rival) && At<uint8_t>(match_ + kMatchOnPitch + rival))
      race.first_of_the_others = {true, soonest_.Of(rival), At<Ranking>(analysis_ + kAnalysisDistances + kDistancesBytes * rival).Of(man)};
    if (IsPlayer(their_man)) race.distance_of_their_man = DistanceOnTheGround(Position(their_man), ball);
    return race;
  }

  LastEvent Last() {
    const uint32_t player = Call<uint32_t>(s_, pes_fn_140A62EA0, teams_, last_.who);
    LastEvent last{.is_pass = last_.IsPass(), .is_shot = last_.kind == Event::kShot, .ticks_ago = At<uint32_t>(match_ + kMatchTick) - last_.tick};
    if (IsPlayer(player)) last.side = SideOf(player);
    return last;
  }

  bool PlaysTheBall(const Body& body) {
    const auto is_done = [&](int bit) { return (body.flags >> bit & 1) != 0; };
    return (Call<bool>(s_, pes_fn_140A6E5E0, int32_t(body.action)) && !is_done(kTouchIsDone)) || (Call<bool>(s_, pes_fn_140A6E340, int32_t(body.action)) && !is_done(kKickIsDone));
  }

  uint64_t Team(int side) { return Call<uint64_t>(s_, pes_fn_140A48A30, main_, side); }
  const Vec3& Position(uint32_t player) { return At<Vec3>(Call<uint64_t>(s_, pes_fn_140A48A10, main_, player) + kMotionPosition); }

  PesState& s_;
  const uint64_t main_, match_, ball_;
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
