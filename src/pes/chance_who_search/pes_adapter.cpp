// The searches the chance run asks about one man: may he make one? Three take him whatever the ordinary tests would say (the wide man outside,
// 0x1406087A0; the one the last touch was for, 0x140608AC0; the man behind the one on the ball, 0x140609350), two are part of the last look
// (0x1406046B0, 0x140609E60), and two turn a man to a chance run from something else (0x140604490, 0x140606860). See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../role.hpp"
#include "../runs/memory.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                              \
  X(140A48A30) X(140A489D0) X(140A48A10) X(140A48910) X(140A489F0) X(140A41B30) X(140A64030) X(140A63950) X(140A4C9A0) X(1405969B0) X(140A4C720)     \
  X(140A3E190) X(140A62EA0) X(141E532D0) X(140A3AF90) X(141B59E20) X(1408C75C0) X(140608F40) X(140439EF0) X(14043A0A0) X(1406098A0) X(140607E00)     \
  X(140608180) X(140A50250) X(140A627E0) X(140A57800) X(140458740) X(140A58320) X(140A4E720) X(140599E90) X(14059A1F0) X(1405A3080) X(140A63020)     \
  X(140A8F7C0) X(140A92D40) X(14069CD40) X(140A42170) X(140599D90) X(140A6CBD0) X(140A401C0) X(140439F90) X(1404C8EA0) X(140439FE0) X(140A90D80)     \
  X(1405A1310)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Role;
using pes::runs::Context;
using pes::runs::kTeamStates;
using pes::shape::AddressOf;
using pes::shape::kMatchOnPitch;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using namespace pes::chance_search;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

// The team.
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamPositions = 0x4C00, kTeamStateSince = 0xA2CC, kTeamStateSinceBytes = 0x34,
                   kTeamPlaces = 0x46EC, kTeamPlaceBytes = 12;  // OPEN: a vector a man; only the side of the first number is looked at
constexpr int32_t kPullingAway = 0x2F;                          // the man's state
// The match and what is looked at.
constexpr uint64_t kMainMatch = 0x270, kMainBall = 0x40, kMainPitch = 0x2AA8, kPitchBox = 0x14 /* OPEN: a distance across */,
                   kPitchHalfLength = 0x18, kPitchHalfWidth = 0x1C, kMatchFrame = 0x1198, kAnalysisOfMatchAi = 0x18, kEventsOfMatchAi = 0xE0,
                   kEventMan = 0x04, kEventFrame = 0x10, kEventBallData = 0x50, kAnalysisLines = 0x44, kAnalysisLineBytes = 0x14,
                   kAnalysisBall = 0x2482C, kBodyFacing = 0x554, kBodyPlace = 0x55C, kBodyVelocity = 0x574, kRecordAction = 0x01,
                   kRecordFlags = 0x08, kRecordFacing = 0x124, kBallHeight = 4;
constexpr uint32_t kRecordFlag = 27;      // OPEN
constexpr uint8_t kRecordActionKind = 0x48;  // OPEN
// Playing styles by their bit (docs/re/pes-re-playing-styles.md).
constexpr int kGoalPoacher = 0, kTargetMan = 3, kCreativePlaymaker = 4, kProlificWinger = 5, kOrchestrator = 13, kFullBackFinisher = 18;
constexpr int kCentringTargets = 10;      // team instruction
constexpr int kOutsideConcept = 3, kPoachConcept = 8;  // OPEN: what 0x140A41B30 is asked about
// The kinds 0x140608AC0 answers.
constexpr uint8_t kKindByTheBall = 0x16, kKindSecond = 0x14, kKindThird = 0x15;

// PES's stack below its caller's, for each function: what it calls runs there.
class Frame {
 public:
  Frame(PesState& s, uint64_t bytes) : s_(s), entry_(s.gpr[RSP]) { s.gpr[RSP] = entry_ - bytes; }
  ~Frame() { s_.gpr[RSP] = entry_; }

 private:
  PesState& s_;
  const uint64_t entry_;
};

class Search {
 public:
  explicit Search(PesState& s) : s_(s) {}

  // 0x1406087A0. A prolific winger near the touchline, off the man on the ball who is a goal poacher, with no order to aim crosses at him.
  bool WideManOutside(uint64_t matchAi, uint32_t player) {
    const int side = SideOf(player);
    const uint64_t team = Team(side);
    if (!Ask(pes_fn_140A41B30, team, kOutsideConcept, ManOf(player))) return false;
    const uint64_t sideObject = SideObject(side);
    if (!Ask(pes_fn_140A64030, player, kProlificWinger, sideObject, team)) return false;
    if (Ask(pes_fn_140A63950, matchAi, side, kCentringTargets, player)) return false;
    const uint64_t body = Body(player);
    const Vec3& he = At<Vec3>(body + kBodyPlace);
    if (Pitch(kPitchHalfWidth) - kNumbers.touchline_strip_m > std::fabs(he.z)) return false;
    const float formationSide = Sign(At<float>(team + kTeamPlaces + uint64_t(ManOf(player)) * kTeamPlaceBytes));
    const float forward = Forward(team);
    // Standing on the other flank than his place in the formation, he is taken at once.
    if (formationSide != Sign(forward * he.z)) return true;
    if (Ask(pes_fn_140A4C9A0, matchAi, player, kNumbers.outside_shadow_m)) return false;
    const float halfLength = Pitch(kPitchHalfLength);
    if (forward * he.x > halfLength) return false;
    const uint32_t passer = Run<uint32_t>(pes_fn_1405969B0, matchAi, side);
    if (passer >= kPlayers) return false;
    if (!Ask(pes_fn_140A41B30, team, kOutsideConcept, int(passer % kTeamSize))) return false;
    if (!Ask(pes_fn_140A64030, passer, kGoalPoacher, sideObject, team)) return false;
    const Vec3& ball = Ball(matchAi);
    const float ballDepth = forward * ball.x;
    if (!BallOutWideEnough(halfLength, Pitch(kPitchHalfWidth), ballDepth, ball.z)) return false;
    // Behind the ball he may go; level or ahead only with the ball near their goal line.
    if (forward * he.x > ballDepth) return false;
    return !(halfLength - kNumbers.outside_overtake_m > ballDepth);
  }

  // 0x140608AC0. The man the latest touch was for, within half a second of it, near the ball; three ways, each with its kind.
  bool LastTouchWasForHim(uint64_t matchAi, uint32_t player, uint8_t* kind) {
    const int side = SideOf(player);
    const uint64_t event = Run(pes_fn_140A3E190, At<uint64_t>(matchAi + kEventsOfMatchAi), 0);
    if (At<int32_t>(event) != 1) return false;
    const uint32_t toWhom = Run<uint32_t>(pes_fn_140A62EA0, matchAi, At<uint64_t>(event + kEventMan));
    if (toWhom != player) return false;
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    const int32_t since = int32_t(std::fabs(float(At<int32_t>(match + kMatchFrame) - At<int32_t>(event + kEventFrame))));
    const float rate = FrameRate();
    if (since > int32_t(int64_t(rate * kNumbers.touch_fresh_s + 0.5f))) return false;
    const uint64_t object = SideObject(side);
    const uint64_t entry = Run(pes_fn_140A3AF90, object, toWhom);
    if (Run<int>(pes_fn_1408C75C0, Run(pes_fn_141B59E20, entry), 0) <= 0) return false;

    const uint64_t team = Team(side);
    const int man = ManOf(player);
    const Role role = At<Role>(team + kTeamPositions + (man < kTeamSize ? 4 * man : 0));
    if (int(role) < int(Role::kCentralMidfielder) && role != Role::kFullBack) return false;
    if (role == Role::kFullBack && !HasStyle(player, kFullBackFinisher, side, team)) return false;
    if (int(role) < int(Role::kSecondStriker)) {
      if (HasStyle(player, kCreativePlaymaker, side, team)) return false;
      if (HasStyle(player, kOrchestrator, side, team)) return false;
    }

    const uint8_t forwardByte = At<uint8_t>(team + kTeamForward);
    const uint64_t body = Body(player);
    const Vec3& ball = Ball(matchAi);
    const Vec3& he = At<Vec3>(body + kBodyPlace);
    const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
    const float fromBall = GroundSquared(he, ball);
    if (fromBall > kNumbers.near_ball_squared) return false;
    if (kNumbers.beside_ball_squared > fromBall) return false;
    if (Ask(pes_fn_140608F40, matchAi, player)) return *kind = kKindByTheBall, true;
    if (std::fabs(ball.z) > At<float>(pitch + kPitchHalfWidth)) return false;

    const float halfLength = At<float>(pitch + kPitchHalfLength);
    const float forward = float(int8_t(forwardByte));
    const float ballDepth = forward * ball.x;
    if (halfLength - kNumbers.last_third_m > ballDepth) return false;
    if (halfLength > ballDepth) {
      const int other = uint32_t(side) < 2 ? side ^ 1 : 0;
      if (!Ask(pes_fn_140A4C720, TheirLine(matchAi, other), ball.x, int(int8_t(forwardByte)), kNumbers.wide_line_slack_m)) return false;
    }
    const float depth = forward * he.x;
    if (depth > forward * ball.x && std::fabs(he.x - ball.x) > kNumbers.ahead_of_ball_m) return false;
    if (At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchBox) + kNumbers.box_clear_m > std::fabs(he.z)) return false;
    if (halfLength - kNumbers.deep_from_m > depth) return false;
    if (depth > halfLength + kNumbers.deep_past_m) return false;
    const float bearing = Run<float>(pes_fn_140439EF0, AddressOf(he), AddressOf(ball));
    const float off = Run<float>(pes_fn_14043A0A0, At<float>(team + kTeamHeading), bearing);
    if (kNumbers.ball_off_heading_deg > std::fabs(off)) return false;
    if (!OutsideTheBall(he, ball)) return false;
    if (Ask(pes_fn_1406098A0, matchAi, side, 5)) return false;
    if (Ask(pes_fn_140607E00, matchAi, player)) return *kind = kKindSecond, true;
    if (Ask(pes_fn_140608180, matchAi, player)) return *kind = kKindThird, true;
    return false;
  }

  // 0x140609350. A team mate just behind and beside the one on the ball, who is in the middle, turned away from goal and on the ground.
  bool BehindTheManOnTheBall(uint64_t matchAi, uint32_t player) {
    const int side = SideOf(player);
    const uint64_t team = Team(side);
    if (Run<int>(pes_fn_140A50250, matchAi, side, 0) <= 0) return false;
    const int32_t carrier = Run<int32_t>(pes_fn_140A627E0, matchAi, 0);
    if (uint32_t(carrier) >= kPlayers) return false;
    const uint8_t forwardByte = At<uint8_t>(team + kTeamForward);
    const uint32_t frames = uint32_t(int64_t(FrameRate() * kNumbers.ahead_s + 0.5f));
    const uint64_t carrierBody = Body(uint32_t(carrier));
    const float t = float(frames), forward = float(int8_t(forwardByte));
    const Vec3 at = At<Vec3>(carrierBody + kBodyPlace), speed = At<Vec3>(carrierBody + kBodyVelocity);
    const Vec3 where{t * speed.x + at.x, t * speed.y + at.y, t * speed.z + at.z};
    const float halfLength = Pitch(kPitchHalfLength);
    if (halfLength - kNumbers.deep_line_m > forward * where.x) {
      const int other = uint32_t(side) < 2 ? side ^ 1 : 0;
      if (!Ask(pes_fn_140A4C720, TheirLine(matchAi, other), where.x, forwardByte, kNumbers.deep_line_slack_m)) return false;
    }
    if (std::fabs(where.z) > kNumbers.middle_m) return false;
    const uint64_t body = Body(player);
    const Vec3& he = At<Vec3>(body + kBodyPlace);
    if (std::fabs(he.z - where.z) > kNumbers.beside_across_m) return false;
    const float along = std::fabs(he.x - where.x);
    if (along > kNumbers.beside_along_max_m) return false;
    if (forward * he.x > forward * where.x) return false;
    if (kNumbers.beside_along_min_m > along) return false;
    const uint64_t ballNow = Run(pes_fn_140A57800, At<uint64_t>(Main() + kMainBall));
    if (At<float>(ballNow + kBallHeight) > kNumbers.ball_high_m) return false;
    if (Ask(pes_fn_1406098A0, matchAi, side, 0x19)) return false;

    const uint64_t carrierNow = Body(uint32_t(carrier));
    const float rate = FrameRate();
    const float angle = Run<float>(pes_fn_140458740, carrierNow, kNumbers.slow_step / rate);
    const uint64_t record = Run(pes_fn_140A48910, Main(), carrier);
    const float across = At<float>(body + kBodyPlace + 8) - where.z;
    const float heading = At<float>(team + kTeamHeading);
    const float towardHim = 0.0f > across ? 180.0f : 0.0f;
    if (std::fabs(Run<float>(pes_fn_14043A0A0, towardHim, angle)) > kNumbers.facing_own_deg) return false;
    if (std::fabs(Run<float>(pes_fn_14043A0A0, towardHim, At<float>(record + kRecordFacing))) > kNumbers.facing_own_deg) return false;
    if (Run<int>(pes_fn_140A58320, Run(pes_fn_140A489F0, Main(), carrier)) <= kNumbers.least_level) return false;
    if (!Ask(pes_fn_140A4E720, matchAi, player, heading, kNumbers.way_length_m, kNumbers.way_width_m, 0, 0, 0.0f)) return false;

    const float wall = Run<float>(pes_fn_140599E90, matchAi, side, player, 0);
    Vec3 aim{wall, 0.0f, At<float>(body + kBodyPlace + 8)};
    if (Run<float>(pes_fn_14059A1F0, matchAi, player, AddressOf(where)) > kNumbers.offside_margin_m) return false;
    const float toSide = 0.0f > where.z - At<float>(body + kBodyPlace + 8) ? -1.0f : 1.0f;
    aim.z = toSide * kNumbers.target_across_m + where.z;
    if (Ask(pes_fn_1405A3080, matchAi, player, AddressOf(aim), 0, 1)) return false;

    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    for (int man = 0; man < kTeamSize; ++man) {
      const int other = side * kTeamSize + man;
      if (uint32_t(other) >= kPlayers || !At<uint8_t>(match + kMatchOnPitch + other)) continue;
      if (uint32_t(other) == player || other == carrier) continue;
      const Vec3& mate = At<Vec3>(Body(uint32_t(other)) + kBodyPlace);
      if (std::fabs(mate.x - where.x) > kNumbers.crowd_along_m) continue;
      if (!(std::fabs(mate.z - where.z) > kNumbers.crowd_across_m)) return false;
    }
    return true;
  }

  // 0x140609E60. Is he barred: the man 0x140A63020 names is set to play, but not toward him while the ball is far from where he is going.
  bool BarredByThePlayer(const Context& c, uint32_t player) {
    const uint32_t who = Run<uint32_t>(pes_fn_140A63020, c.match_ai, c.side);
    if (who >= kPlayers) return false;
    const uint64_t record = Run(pes_fn_140A48910, Main(), who);
    if (!(At<uint32_t>(record + kRecordFlags) >> kRecordFlag & 1) && At<uint8_t>(record + kRecordAction) != kRecordActionKind) return false;
    const uint64_t body = Body(player);
    const Vec3& he = At<Vec3>(body + kBodyPlace);
    const Vec3& ball = Ball(c.match_ai);
    if (kNumbers.too_near_ball_squared > GroundSquared(he, ball)) return false;
    const uint64_t other = Body(who);
    const float facing = At<float>(other + kBodyFacing);
    Vec3 ahead[2] = {he};
    float heading = WrappedOnce(At<float>(c.team + kTeamHeading));
    Run<void>(pes_fn_140A8F7C0, AddressOf(ahead), AddressOf(heading), kNumbers.look_ahead_m);
    float bearing = 0.0f;
    if (!(ahead[0].z == ball.z && ahead[0].x == ball.x)) {
      bearing = Run<float>(pes_fn_140A92D40, ahead[0].x - ball.x, ahead[0].z - ball.z);
      if (0.0f > bearing) bearing += 6.2831855f;
      bearing *= 57.295776f;
    }
    if (kNumbers.turned_away_deg > std::fabs(Run<float>(pes_fn_14043A0A0, bearing, facing)) &&
        kNumbers.ball_far_squared > GroundSquared(ball, ahead[0]))
      return false;
    return true;
  }

  // 0x1406046B0. A target man may only go when he has the ball behind him and an opponent stands where he can be played.
  bool TargetManMayGo(const Context& c, uint32_t player) {
    const uint64_t sideObject = SideObject(c.side);
    if (!Ask(pes_fn_140A64030, player, kTargetMan, sideObject, c.team)) return true;
    const uint8_t forwardByte = At<uint8_t>(c.team + kTeamForward);
    const uint64_t body = Body(player);
    const Vec3& he = At<Vec3>(body + kBodyPlace);
    const Vec3& ball = Ball(c.match_ai);
    if (Ask(pes_fn_140A4C720, ball.x, he.x, forwardByte, kNumbers.level_with_ball_m)) return false;
    if (GroundSquared(he, ball) > kNumbers.far_from_ball_squared) return true;
    const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
    if (std::fabs(he.z) > At<float>(pitch + kPitchBox) + kNumbers.box_clear_m) return true;
    const float halfLength = At<float>(pitch + kPitchHalfLength);
    const float forward = float(int8_t(forwardByte));
    if (halfLength > forward * he.x && !Ask(pes_fn_140A4C9A0, c.match_ai, player, kNumbers.shadow_m)) return true;
    if (halfLength - kNumbers.short_of_goal_m > forward * he.x) return true;
    if (!Ask(pes_fn_140A4C720, ball.x, he.x, forwardByte, kNumbers.target_ball_ahead_m)) return true;
    const float bearing = Run<float>(pes_fn_140439EF0, AddressOf(ball), AddressOf(he));
    if (std::fabs(Run<float>(pes_fn_14043A0A0, At<float>(c.team + kTeamHeading), bearing)) > kNumbers.ball_off_target_deg) return true;

    float limit = kNumbers.opponent_limit;
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    for (int man = 0; man < kTeamSize; ++man) {
      const int other = uint32_t(c.side) <= 1 ? c.side == 0 : 0;
      const int opponent = other * kTeamSize + man;
      if (uint32_t(opponent) >= kPlayers || !At<uint8_t>(match + kMatchOnPitch + opponent)) continue;
      const uint64_t theirs = Team(uint32_t(c.side) <= 1 ? c.side == 0 : 0);
      if (At<int32_t>(theirs + kTeamPositions + 4 * man) == int32_t(Role::kGoalkeeper)) continue;
      const uint64_t his = Body(uint32_t(opponent));
      const float answer = Run<float>(pes_fn_14069CD40, AddressOf(ball), AddressOf(he), AddressOf(he), his + kBodyPlace, AddressOf(limit), 1);
      if (answer >= 0.0f) return true;
    }
    return false;
  }

  // 0x140604490. A goal poacher of concept 8, while nobody has the ball and the last touch sent it ahead toward him.
  bool PoacherGoes(const Context& c, uint32_t player) {
    const int side = SideOf(player);
    const uint64_t team = Team(side);
    if (!Ask(pes_fn_140A41B30, team, kPoachConcept, ManOf(player))) return false;
    const uint64_t sideObject = SideObject(side);
    if (!Ask(pes_fn_140A64030, player, kGoalPoacher, sideObject, team)) return false;
    const uint32_t who = Run<uint32_t>(pes_fn_140A63020, c.match_ai, c.side);
    if (who >= kPlayers) return false;
    if (!Ask(pes_fn_140A42170, team, kPoachConcept, player, who)) return false;
    if (Run<uint32_t>(pes_fn_140A627E0, c.match_ai, 0) < kPlayers) return false;
    const uint8_t forwardByte = At<uint8_t>(c.team + kTeamForward);
    const Vec3& ball = Ball(c.match_ai);
    const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
    if (float(int8_t(forwardByte)) * ball.x > At<float>(pitch + kPitchHalfLength)) return false;
    if (std::fabs(ball.z) > At<float>(pitch + kPitchHalfWidth)) return false;
    const float line = Run<float>(pes_fn_140599D90, c.match_ai, side);
    if (!Ask(pes_fn_140A4C720, line, ball.x, forwardByte, kNumbers.poach_ball_line_m)) return false;
    const uint64_t event = Run(pes_fn_140A3E190, At<uint64_t>(c.match_ai + kEventsOfMatchAi), 0);
    const int32_t type = At<int32_t>(event);
    if (type != 1 && type != 3) return false;
    float from[4] = {};
    Run<void>(pes_fn_140A6CBD0, event + kEventBallData, AddressOf(from));
    if (kNumbers.poach_least_ahead_m > std::fabs(ball.x - from[0])) return false;
    const float bearing = Run<float>(pes_fn_140439EF0, AddressOf(from), AddressOf(ball));
    return !(std::fabs(Run<float>(pes_fn_14043A0A0, At<float>(team + kTeamHeading), bearing)) > kNumbers.poach_bearing_deg);
  }

  // 0x140606860. A man pulling away long enough near their goal, on the far side of the man on the ball: his run, and where to.
  bool PullAwayTurnsToRun(uint64_t matchAi, uint32_t player, uint64_t out) {
    const int side = SideOf(player);
    const uint64_t team = Team(side);
    const int man = player < kPlayers ? int(player % kTeamSize) : 0;
    if (At<int32_t>(team + kTeamStates + 4 * man) != kPullingAway) return false;
    const uint64_t since = Run(pes_fn_140A401C0, team + kTeamStateSince + kTeamStateSinceBytes * man, 0);
    const uint32_t began = At<uint32_t>(since + 4), now = At<uint32_t>(since + 8);
    const float rate = FrameRate();
    if (now - began < uint32_t(int64_t(rate * kNumbers.pulled_away_s + 0.5f))) return false;
    if (!Ask(pes_fn_140A4C9A0, matchAi, player, kNumbers.pull_shadow_m)) return false;

    const uint64_t body = Body(player);
    const Vec3& he = At<Vec3>(body + kBodyPlace);
    if (kNumbers.pull_off_middle_m > std::fabs(he.z)) return false;
    const uint8_t forwardByte = At<uint8_t>(team + kTeamForward);
    const float halfLength = Pitch(kPitchHalfLength);
    const float forward = float(int8_t(forwardByte));
    const float depth = forward * he.x;
    if (halfLength - kNumbers.pull_from_m > depth) return false;
    if (depth > halfLength + kNumbers.pull_past_m) return false;
    const Vec3& ball = Ball(matchAi);
    if (kNumbers.pull_ball_across_m > std::fabs(he.z - ball.z)) return false;
    if (forward * ball.x > depth) return false;
    if (!OutsideTheBall(he, ball)) return false;

    const float heading = At<float>(team + kTeamHeading);
    const float bearing = Run<float>(pes_fn_140439EF0, AddressOf(ball), AddressOf(he));
    if (kNumbers.pull_ball_off_deg > std::fabs(Run<float>(pes_fn_14043A0A0, heading, bearing))) return false;
    const float toGoal = Run<float>(pes_fn_140439F90, At<uint64_t>(matchAi + kAnalysisOfMatchAi), forwardByte, player);
    if (kNumbers.pull_goal_off_deg > std::fabs(Run<float>(pes_fn_14043A0A0, heading, toGoal))) return false;
    const uint32_t carrier = Run<uint32_t>(pes_fn_140A627E0, matchAi, 0);
    if (carrier >= kPlayers) return false;
    if (Run<float>(pes_fn_1404C8EA0, At<uint64_t>(matchAi + kAnalysisOfMatchAi), player, carrier) > kNumbers.pull_carrier_squared) return false;
    const uint64_t carrierBody = Body(carrier);
    const float toHim = Run<float>(pes_fn_140439FE0, At<uint64_t>(matchAi + kAnalysisOfMatchAi), carrier, player);
    if (std::fabs(Run<float>(pes_fn_14043A0A0, At<float>(carrierBody + kBodyFacing), toHim)) > kNumbers.pull_carrier_facing_deg) return false;

    Vec3 way[2] = {he};  // room for what 0x140A8F7C0 writes
    float direction = WrappedOnce(toGoal);
    Run<void>(pes_fn_140A8F7C0, AddressOf(way), AddressOf(direction), kNumbers.pull_way_m);
    const float x = Run<float>(pes_fn_140599E90, matchAi, side, player, 0);
    const Vec3 lineFrom{x, 0.0f, kNumbers.line_end_m}, lineTo{x, 0.0f, -kNumbers.line_end_m};
    Vec3 aim{};
    if (!Ask(pes_fn_140A90D80, AddressOf(aim), AddressOf(he), AddressOf(way), AddressOf(lineFrom), AddressOf(lineTo))) return false;
    if (Ask(pes_fn_1405A1310, matchAi, player, AddressOf(aim), 0.0f)) return false;
    if (Ask(pes_fn_1405A3080, matchAi, player, AddressOf(aim), 1, 1)) return false;
    At<Vec3>(out) = aim;
    return true;
  }

 private:
  template <typename Result = uint64_t, typename... Arguments>
  Result Run(void (*function)(PesState&), Arguments... arguments) {
    return pes::CallFromPesFrame<Result>(s_, function, arguments...);
  }
  template <typename... Arguments>
  bool Ask(void (*function)(PesState&), Arguments... arguments) {
    return pes::CallFromPesFrame<bool>(s_, function, arguments...);
  }

  static int SideOf(uint32_t player) { return player >= uint32_t(kTeamSize) && player < kPlayers; }
  static int ManOf(uint32_t player) { return player < kPlayers ? int(player % kTeamSize) : 0; }
  static float Forward(uint64_t team) { return float(At<int8_t>(team + kTeamForward)); }
  static float Pitch(uint64_t which) { return At<float>(At<uint64_t>(Main() + kMainPitch) + which); }
  static const Vec3& Ball(uint64_t matchAi) { return At<Vec3>(At<uint64_t>(matchAi + kAnalysisOfMatchAi) + kAnalysisBall); }
  static float TheirLine(uint64_t matchAi, int other) {
    return At<float>(At<uint64_t>(matchAi + kAnalysisOfMatchAi) + kAnalysisLines + kAnalysisLineBytes * other);
  }
  uint64_t Team(int side) { return Run(pes_fn_140A48A30, Main(), side); }
  uint64_t SideObject(int side) { return Run(pes_fn_140A489D0, Main(), side); }
  uint64_t Body(uint32_t player) { return Run(pes_fn_140A48A10, Main(), player); }
  bool HasStyle(uint32_t player, int style, int side, uint64_t team) { return Ask(pes_fn_140A64030, player, style, SideObject(side), team); }
  float FrameRate() { return Run<float>(pes_fn_141E532D0); }

  PesState& s_;
};

void Outside(PesState& s) {
  const uint64_t matchAi = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const Frame frame(s, 0x78);
  s.gpr[RAX] = Search(s).WideManOutside(matchAi, player);
}
void LastTouch(PesState& s) {
  const uint64_t matchAi = s.gpr[RCX], kind = s.gpr[R8];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const Frame frame(s, 0x88);
  s.gpr[RAX] = Search(s).LastTouchWasForHim(matchAi, player, &At<uint8_t>(kind));
}
void Behind(PesState& s) {
  const uint64_t matchAi = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const Frame frame(s, 0xE8);
  s.gpr[RAX] = Search(s).BehindTheManOnTheBall(matchAi, player);
}
void Barred(PesState& s) {
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const Frame frame(s, 0x78);
  s.gpr[RAX] = Search(s).BarredByThePlayer(c, player);
}
void TargetMan(PesState& s) {
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const Frame frame(s, 0x78);
  s.gpr[RAX] = Search(s).TargetManMayGo(c, player);
}
void Poacher(PesState& s) {
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const Frame frame(s, 0x38);
  s.gpr[RAX] = Search(s).PoacherGoes(c, player);
}
void PullAway(PesState& s) {
  const uint64_t matchAi = s.gpr[RCX], out = s.gpr[R8];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const Frame frame(s, 0xD8);
  s.gpr[RAX] = Search(s).PullAwayTurnsToRun(matchAi, player, out);
}

}  // namespace

PES_REPLACE_ANSWERS(1406087A0, Outside, 1)
PES_REPLACE_ANSWERS(140608AC0, LastTouch, 1, {s.gpr[R8], 1})
PES_REPLACE_ANSWERS(140609350, Behind, 1)
PES_REPLACE_ANSWERS(140609E60, Barred, 1)
PES_REPLACE_ANSWERS(1406046B0, TargetMan, 1)
PES_REPLACE_ANSWERS(140604490, Poacher, 1)
PES_REPLACE_ANSWERS(140606860, PullAway, 1, {s.gpr[R8], sizeof(Vec3)})
