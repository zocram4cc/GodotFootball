// Seven more questions of who may make a chance run: what bars a man (0x140609B40), what lets him be farther ahead (0x14060A100), the first search
// that takes him at once (0x140608570), whether the side runs early (0x1405AAF00) and what is said of one man (0x1405A5400, 0x1405A0D20,
// 0x1405A5B20). UNPROVEN: not built, not compared.
#include <cmath>
#include <cstdint>

#include "../role.hpp"
#include "../runs/memory.hpp"
#include "reading.hpp"

#define PES_FUNCTIONS(X)                                                                                                                           \
  X(140A627E0) X(140A63020) X(140A4C9A0) X(1415A1780) X(14043A0A0) X(140A4E250) X(140A4E720) X(14069CD40) X(140A3E190) X(140A62EA0) X(140A63950)  \
  X(140A50250) X(140A57800) X(140A4C720) X(140507740) X(141E532E0) X(140A4F1E0) X(140A62D90) X(140A401C0)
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

// The match, its analysis and the bodies.
constexpr uint64_t kMainRecords = 0x180, kRecordOfManBytes = 0x74, kRecordsMan = 0x20, kRecordsFlag = 0x0D, kBodyAction = 0x5D0,
                   kMatchState = 0x116C, kMatchSinceChange = 0x11A0 /* OPEN: a count of frames */, kAnalysisTimes = 0x24844,
                   kAnalysisTimeOfMan = 0x248F2, kAnalysisReach = 0x24710, kAnalysisReachOfMan = 0x247BE, kAnalysisLastMan = 0x2483C,
                   kAnalysisDirections = 0x23F7C, kAnalysisOwnLines = 0x38;
constexpr int kRecords = 24, kDefensiveFullBack = 17, kGoalPoacher = 0, kCentringTargets = 10;
constexpr int32_t kChanceRunState = 0x1E;

// The man's side and his place in it, as PES derives them.
int SideOf(uint32_t player) { return player >= uint32_t(kTeamSize) && player < kPlayers; }
int ManOf(uint32_t player) { return player < kPlayers ? int(player % kTeamSize) : 0; }
int OtherSide(int32_t side) { return uint32_t(side) <= 1 ? side == 0 : 0; }

class Bars : Reading {
 public:
  explicit Bars(PesState& s) : Reading(s) {}

  // 0x140609B40. Nobody has the ball, he is well beyond the man it is for, and no opponent able to follow is near where he gets to.
  bool NobodyToGoWithHim(const Context& c, uint32_t player) {
    if (Run<uint32_t>(pes_fn_140A627E0, c.match_ai, 0) < kPlayers) return false;
    const uint32_t who = Run<uint32_t>(pes_fn_140A63020, c.match_ai, c.side);
    if (who >= kPlayers) return false;
    const float forward = Forward(c.team);
    const uint64_t body = Body(player), his = Body(who);
    if (!Ask(pes_fn_140A4C9A0, c.match_ai, player, -6.0f)) {
      const float x = At<float>(body + kBodyPlace), hisX = At<float>(his + kBodyPlace);
      if (forward * hisX > forward * x || 8.0f > std::fabs(x - hisX)) return false;
    }
    const uint64_t analysis = At<uint64_t>(c.match_ai + kAnalysisOfMatchAi);
    float time = 0.0f;
    if (player < kPlayers) {
      const uint32_t first = player < uint32_t(kTeamSize) ? 0 : kTeamSize;
      time = At<float>(analysis + kAnalysisTimes + 8 * uint64_t(At<uint8_t>(analysis + player + kAnalysisTimeOfMan) + first));
    }
    const float frames = float(uint32_t(int64_t(time)));
    const uint64_t now = Body(player);
    const float x = frames * At<float>(now + kBodyVelocity) + At<float>(now + kBodyPlace);
    const float z = frames * At<float>(now + kBodyVelocity + 8) + At<float>(now + kBodyPlace + 8);
    const uint64_t match = At<uint64_t>(Main() + kMainMatch), records = At<uint64_t>(Main() + kMainRecords);
    for (int man = 0; man < kTeamSize; ++man) {
      const int opponent = OtherSide(c.side) * kTeamSize + man;
      if (uint32_t(opponent) >= kPlayers || !At<uint8_t>(match + kMatchOnPitch + opponent)) continue;
      int record = 0;
      while (record < kRecords && At<int32_t>(records + record * kRecordOfManBytes + kRecordsMan) != opponent) ++record;
      if (record >= kRecords || At<uint8_t>(records + record * kRecordOfManBytes + kRecordsFlag)) {
        if (uint32_t(At<int32_t>(Body(uint32_t(opponent)) + kBodyAction) - 0x33) > 2) continue;
      }
      const uint64_t he = Body(uint32_t(opponent));
      const float hisX = frames * At<float>(he + kBodyVelocity) + At<float>(he + kBodyPlace);
      const float hisZ = frames * At<float>(he + kBodyVelocity + 8) + At<float>(he + kBodyPlace + 8);
      const float across = x - hisX, along = z - hisZ;
      if (36.0f > Run<float>(pes_fn_1415A1780, along * along + across * across)) return false;
    }
    return true;
  }

  // 0x14060A100. A wide or attacking man with the man on the ball facing up the pitch, the way between them clear and an opponent placed for the ball.
  bool OpenFromTheManOnTheBall(const Context& c, uint32_t player) {
    const uint32_t carrier = Run<uint32_t>(pes_fn_140A627E0, c.match_ai, 0);
    if (carrier >= kPlayers) return false;
    const int man = ManOf(player);
    const int32_t role = At<int32_t>(c.team + kTeamPositions + (man < kTeamSize ? 4 * man : 0));
    if (role < int(Role::kSideMidfielder) && role != int(Role::kFullBack)) return false;
    const float heading = At<float>(c.team + kTeamHeading);
    const uint64_t carrierBody = Body(carrier);
    if (std::fabs(Run<float>(pes_fn_14043A0A0, heading, At<float>(carrierBody + kBodyFacing))) > 75.0f) return false;
    if (Ask(pes_fn_140A4E250, c.match_ai, carrier, 3.5f, 0)) return false;
    const uint64_t analysis = At<uint64_t>(c.match_ai + kAnalysisOfMatchAi);
    const float toHim = At<float>(analysis + kAnalysisDirections + 4 * (int64_t(int32_t(carrier)) * 22 + int64_t(int32_t(player))));
    if (Ask(pes_fn_140A4E720, c.match_ai, carrier, toHim, 90.0f, 6.0f, 0, 1, 0.0f)) return false;
    const uint64_t body = Body(player), his = Body(carrier);
    const Vec3& he = At<Vec3>(body + kBodyPlace);
    const Vec3& him = At<Vec3>(his + kBodyPlace);
    if (std::fabs(him.z) > 10.0f) return false;
    const uint8_t forwardByte = At<uint8_t>(c.team + kTeamForward);
    if (!Ask(pes_fn_140A4C9A0, c.match_ai, player, -5.5f) && Pitch(kPitchHalfLength) - 8.0f > float(int8_t(forwardByte)) * he.x) return false;
    if (28.0f > std::fabs(Run<float>(pes_fn_14043A0A0, heading, toHim)) && 12.0f > std::fabs(he.z - him.z)) return false;
    if (10.0f > std::fabs(he.z)) return false;

    float limit = 20.833334f;
    for (int place = 0; place < kTeamSize; ++place) {
      const int opponent = OtherSide(c.side) * kTeamSize + place;
      if (uint32_t(opponent) >= kPlayers || !At<uint8_t>(At<uint64_t>(Main() + kMainMatch) + kMatchOnPitch + opponent)) continue;
      const uint64_t theirs = Team(OtherSide(c.side));
      if (At<int32_t>(theirs + kTeamPositions + 4 * place) == int(Role::kGoalkeeper)) continue;
      const uint64_t other = Body(uint32_t(opponent));
      const float answer = Run<float>(pes_fn_14069CD40, AddressOf(him), AddressOf(he), AddressOf(he), other + kBodyPlace, AddressOf(limit), 1);
      if (answer >= 0.0f) return true;
    }
    return false;
  }

  // 0x140608570. The man the latest touch was for, far out wide near their goal line, with the ball inside and behind him.
  bool WideForTheTouch(uint64_t matchAi, uint32_t player) {
    const uint64_t event = Run(pes_fn_140A3E190, At<uint64_t>(matchAi + kEventsOfMatchAi), 0);
    if (uint32_t(At<int32_t>(event) - 1) > 1) return false;
    if (Run<uint32_t>(pes_fn_140A62EA0, matchAi, At<uint64_t>(event + kEventMan)) != player) return false;
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    const int32_t since = int32_t(std::fabs(float(At<int32_t>(match + kMatchFrame) - At<int32_t>(event + kEventFrame))));
    const float rate = FrameRate();
    if (since > int32_t(int64_t(rate * 0.5f + 0.5f))) return false;

    const int side = SideOf(player);
    const uint64_t team = Team(side);
    const uint8_t forwardByte = At<uint8_t>(team + kTeamForward);
    const uint64_t body = Body(player);
    const Vec3& he = At<Vec3>(body + kBodyPlace);
    const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
    const float wide = std::fabs(he.z);
    if (At<float>(pitch + kPitchHalfWidth) + 2.0f > wide) return false;
    const float forward = float(int8_t(forwardByte));
    const float depth = he.x * forward;
    if (At<float>(pitch + kPitchHalfLength) - 2.0f > depth) return false;
    const Vec3& ball = At<Vec3>(At<uint64_t>(matchAi + kAnalysisOfMatchAi) + kAnalysisBall);
    if (std::fabs(ball.z) > wide) return false;
    const float across = std::fabs(he.z - ball.z);
    if (2.0f > across) return false;
    const float along = std::fabs(he.x - ball.x);
    if (along > 15.0f || across > 15.0f) return false;
    if (ball.x * forward > depth) return false;
    if (2.5f > along) return false;
    if (Ask(pes_fn_140A4C9A0, matchAi, player, -0.2f)) return false;
    return !Ask(pes_fn_140A63950, matchAi, side, kCentringTargets, player);
  }

  // 0x1405AAF00. In play, the side has the ball low and settled with its man looking ahead, not yet near their goal line, and nobody runs.
  bool SideMayRunEarly(uint64_t matchAi, int32_t side) {
    if (At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchState) != 1) return false;
    int32_t owner = Run<int32_t>(pes_fn_140A627E0, matchAi, 0);
    if (uint32_t(owner) >= kPlayers) {
      const uint64_t analysis = At<uint64_t>(matchAi + kAnalysisOfMatchAi);
      owner = At<int32_t>(analysis + kAnalysisLastMan);
      if (uint32_t(owner) >= kPlayers) return false;
      const uint32_t first = owner < kTeamSize ? 0 : kTeamSize;
      if (At<float>(analysis + kAnalysisReach + 8 * uint64_t(At<uint8_t>(analysis + owner + kAnalysisReachOfMan) + first)) > 49.0f) return false;
    }
    if (int(owner >= kTeamSize) != side) return false;
    if (Run<int>(pes_fn_140A50250, matchAi, side, 2) <= 0) return false;
    const uint32_t since = At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchSinceChange);
    const float rate = FrameRate();
    if (since < uint32_t(int64_t(rate * 1.2f + 0.5f))) return false;
    const uint64_t ballNow = Run(pes_fn_140A57800, At<uint64_t>(Main() + kMainBall));
    if (At<float>(ballNow + kBallHeight) > 1.0f) return false;
    const uint64_t states = Team(side) + kTeamStates;
    for (int man = 0; man < kTeamSize; ++man)
      if (At<int32_t>(states + 4 * man) == kChanceRunState) return false;
    const float facing = At<float>(Body(uint32_t(owner)) + kBodyFacing);
    const uint64_t team = Team(side);
    if (std::fabs(Run<float>(pes_fn_14043A0A0, At<float>(team + kTeamHeading), facing)) > 130.0f) return false;
    if (Ask(pes_fn_140A4C9A0, matchAi, owner, -12.0f)) return false;
    const float line = At<float>(At<uint64_t>(matchAi + kAnalysisOfMatchAi) + int64_t(side) * 20 + kAnalysisOwnLines);
    const uint64_t body = Body(uint32_t(owner));
    const uint8_t forwardByte = At<uint8_t>(Team(side) + kTeamForward);
    if (Ask(pes_fn_140A4C720, line, At<float>(body + kBodyPlace), forwardByte, -12.0f)) return false;
    return !(float(int8_t(forwardByte)) * At<float>(body + kBodyPlace) > Pitch(kPitchHalfLength) - 10.0f);
  }

  // 0x1405A5400. Nothing is in the way ahead of him: no opponent in his channel level with him or farther.
  bool ChannelIsEmpty(uint64_t matchAi, uint32_t player) {
    const int side = SideOf(player);
    const uint64_t team = Team(side);
    if (Ask(pes_fn_140A4E720, matchAi, player, At<float>(team + kTeamHeading), 100.0f, 20.0f, 0, 0, 0.0f)) return false;
    const uint64_t body = Body(player);
    const uint8_t forwardByte = At<uint8_t>(team + kTeamForward);
    const uint64_t analysis = At<uint64_t>(matchAi + kAnalysisOfMatchAi);
    const int other = side ^ 1;
    const float line = At<float>(analysis + kAnalysisLines + kAnalysisLineBytes * other);
    const uint64_t list = Run(pes_fn_140507740, analysis, player);
    for (int place = 0; place < kTeamSize; ++place) {
      uint32_t opponent = At<uint32_t>(list + 8 * uint64_t(other * kTeamSize + place));
      if (opponent >= kPlayers) continue;
      const uint64_t his = Body(opponent);
      const int man = int(opponent % kTeamSize);
      const uint64_t theirs = Team(other);
      if (At<int32_t>(theirs + kTeamPositions + 4 * man) == int(Role::kGoalkeeper)) {
        const float forward = float(int8_t(forwardByte));
        if (forward * At<float>(his + kBodyPlace) > forward * line) continue;
      }
      if (std::fabs(At<float>(his + kBodyPlace + 8) - At<float>(body + kBodyPlace + 8)) > 6.5f) continue;
      if (Ask(pes_fn_140A4C720, At<float>(body + kBodyPlace), At<float>(his + kBodyPlace), forwardByte, -3.8f)) return false;
    }
    return true;
  }

  // 0x1405A0D20. He has just been played to, is near the ball, and is not a defensive full back.
  bool JustPlayedToAndNear(uint64_t matchAi, uint32_t player) {
    const int side = SideOf(player);
    const uint64_t sideObject = SideObject(side);
    const uint64_t team = Team(side);
    if (Ask(pes_fn_140A64030, player, kDefensiveFullBack, sideObject, team)) return false;
    const uint64_t event = Run(pes_fn_140A3E190, At<uint64_t>(matchAi + kEventsOfMatchAi), 0);
    if (uint32_t(At<int32_t>(event) - 1) > 1) return false;
    if (Run<uint32_t>(pes_fn_140A62EA0, matchAi, At<uint64_t>(event + kEventMan)) != player) return false;
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    const int32_t since = int32_t(std::fabs(float(At<int32_t>(match + kMatchFrame) - At<int32_t>(event + kEventFrame))));
    if (since > Run<int32_t>(pes_fn_141E532E0)) return false;

    const uint64_t analysis = At<uint64_t>(matchAi + kAnalysisOfMatchAi);
    const int8_t forwardByte = At<int8_t>(team + kTeamForward);
    const uint64_t ball = analysis + kAnalysisBall;
    const float line = At<float>(analysis + (uint64_t(side) + 3) * 20);
    const int closed = Run<int>(pes_fn_140A4F1E0, ball, uint8_t(forwardByte));
    const float forward = float(forwardByte);
    if (forward * line > forward * At<float>(ball) && closed != 0) return false;

    const Vec3& he = At<Vec3>(Body(player) + kBodyPlace);
    const Vec3& at = At<Vec3>(ball);
    const float z = he.z - at.z, x = he.x - at.x;
    const float limit = closed != 0 ? 14.0f : 18.0f;
    return !(z * z + x * x > limit * limit);
  }

  // 0x1405A5B20. A goal poacher, unless he has been on a run of some kind for 2.5 s or less.
  bool PoacherIsFresh(uint64_t matchAi, uint32_t player) {
    if (Run<int>(pes_fn_140A62D90, matchAi, player, 0) == 0x3CC) return true;
    const int side = SideOf(player);
    uint64_t team = Team(side);
    const uint64_t sideObject = SideObject(side);
    if (!Ask(pes_fn_140A64030, player, kGoalPoacher, sideObject, team)) return false;
    team = Team(side);
    const int man = ManOf(player);
    const uint64_t record = team + kTeamStateSince + kTeamStateSinceBytes * uint64_t(man);
    int32_t state = 0;
    if (man < kTeamSize) state = At<int32_t>(Run(pes_fn_140A401C0, record, 1));
    switch (state) {
      case 0x1D:
      case 0x1E:
      case 0x1F:
      case 0x20:
      case 0x21:
      case 0x24:
      case 0x25:
      case 0x27:
      case 0x2C: break;
      default: return true;
    }
    const uint64_t since = Run(pes_fn_140A401C0, record, 0);
    const uint32_t began = At<uint32_t>(since + 4), now = At<uint32_t>(since + 8);
    const float rate = FrameRate();
    return now - began > uint32_t(int64_t(rate * 2.5f + 0.5f));
  }
};

template <bool (Bars::*Question)(const Context&, uint32_t), uint64_t kStack>
void OfTheRun(PesState& s) {
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const Frame frame(s, kStack);
  Bars bars(s);
  s.gpr[RAX] = (bars.*Question)(c, player);
}

template <bool (Bars::*Question)(uint64_t, uint32_t), uint64_t kStack>
void OfTheMatch(PesState& s) {
  const uint64_t matchAi = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const Frame frame(s, kStack);
  Bars bars(s);
  s.gpr[RAX] = (bars.*Question)(matchAi, player);
}

void Early(PesState& s) {
  const uint64_t matchAi = s.gpr[RCX];
  const int32_t side = int32_t(s.gpr[RDX]);
  const Frame frame(s, 0x38);
  s.gpr[RAX] = Bars(s).SideMayRunEarly(matchAi, side);
}

constexpr auto NobodyToGoWith = OfTheRun<&Bars::NobodyToGoWithHim, 0x78>;
constexpr auto OpenFromCarrier = OfTheRun<&Bars::OpenFromTheManOnTheBall, 0xB8>;
constexpr auto WideForTouch = OfTheMatch<&Bars::WideForTheTouch, 0x58>;
constexpr auto Channel = OfTheMatch<&Bars::ChannelIsEmpty, 0xA8>;
constexpr auto PlayedTo = OfTheMatch<&Bars::JustPlayedToAndNear, 0x38>;
constexpr auto Fresh = OfTheMatch<&Bars::PoacherIsFresh, 0x28>;

}  // namespace

PES_REPLACE_ANSWERS(140609B40, NobodyToGoWith, 1)
PES_REPLACE_ANSWERS(14060A100, OpenFromCarrier, 1)
PES_REPLACE_ANSWERS(140608570, WideForTouch, 1)
PES_REPLACE_ANSWERS(1405AAF00, Early, 1)
PES_REPLACE_ANSWERS(1405A5400, Channel, 1)
PES_REPLACE_ANSWERS(1405A0D20, PlayedTo, 1)
PES_REPLACE_ANSWERS(1405A5B20, Fresh, 1)
