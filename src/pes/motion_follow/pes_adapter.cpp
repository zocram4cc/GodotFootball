// Between PES's match and follow.hpp: 0x140679470(-, asked, man, may, way, result).
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "follow.hpp"

#define PES_FUNCTIONS(X)                                                                                                                          \
  X(140A48910) X(140A48A10) X(140A41190) X(140A3E190) X(141E532D0) X(140A6C6D0) X(140A57710) X(140A57800) X(140A71540) X(14043A020) X(140481B00) \
  X(140A3E7D0) X(140A60530) X(140A62E40) X(140A57720) X(1404A53E0) X(140A6E6B0) X(140A6E5E0) X(140A6E150) X(1404583B0) X(140A71240) X(1405D06C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::motion_follow;
using pes::At;
using pes::CallFromPesFrame;

enum { RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
// What is asked about (names INF).
constexpr uint64_t kAskBody = 0x00, kAskThink = 0x08, kAskTeams = 0x18, kAskTeamsOther = 0x20, kAskSideTeams = 0x28, kAskField = 0x38,
                   kAskAnalysis = 0x40, kAskEvents = 0x48, kAskMatch = 0x50, kAskBall = 0x58, kAskMan = 0x60;
constexpr uint64_t kThinkMode = 0x1448, kEventWhen = 0x10, kBodyPosition = 0x55C, kBodyFacing = 0x554, kBodyAction = 0x5D0, kTeamDirection = 0x254;
constexpr uint64_t kMotionFrame = 0x1A, kMotionContact = 0x1C, kMotionPhase = 0x40, kMotionWay = 0x11C, kAnalysisWayOfMan = 0x247D4;

struct Asked {
  uint64_t asked, man_at, may, way, result;
};

void Follow(PesState& s, const Asked& a) {
  const Numbers& n = kPes;
  const uint64_t base = s.gpr[RSP];  // PES's stack at its calls
  const uint64_t step_at = base + 0x48, event_at = base + 0x38, scratch = base + 0x140;
  const uint64_t analysis = At<uint64_t>(a.asked + kAskAnalysis);
  const uint64_t body = At<uint64_t>(a.asked + kAskBody);
  const uint64_t think = At<uint64_t>(a.asked + kAskThink);
  const uint64_t motion = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), At<uint32_t>(a.man_at));
  const uint64_t his = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), At<uint32_t>(a.man_at));
  const int32_t man = At<int32_t>(a.asked + kAskMan);
  const uint64_t ball = At<uint64_t>(a.asked + kAskBall);
  const uint64_t match = At<uint64_t>(a.asked + kAskMatch);
  const uint64_t events = At<uint64_t>(a.asked + kAskEvents);
  const uint64_t team = At<uint64_t>(a.asked + ((man >= 11 && man < 22) ? kAskTeamsOther : kAskTeams));
  At<uint8_t>(a.may) = 1;
  const int32_t count = CallFromPesFrame<int32_t>(s, pes_fn_140A41190, team, a.asked + kAskMan);

  bool early = false;
  if (At<int32_t>(think + kThinkMode) == 2) {
    const int32_t now = At<int32_t>(match + kMatchFrame);
    const uint64_t last = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0);
    early = uint32_t(now - At<int32_t>(last + kEventWhen)) > uint32_t(n.event_frames);
  }
  constexpr float kKmhPerMetreASecond = 0.6944444f;
  const auto step_of = [&](uint64_t whose) {
    const float slowest = kKmhPerMetreASecond / CallFromPesFrame<float>(s, pes_fn_141E532D0);
    return At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, whose, step_at, slowest));
  };
  const auto kmh = [&](float squared) { return CallFromPesFrame<float>(s, pes_fn_141E532D0) * 60 * 60 / 1000 * std::sqrt(squared); };

  if (early) {
    At<int32_t>(a.result) = 2;
  } else {
    const Vec3 mine = step_of(body);
    const float pace = OfHisPace(kmh(mine.x * mine.x + mine.y * mine.y + mine.z * mine.z));
    const int32_t action = At<int32_t>(body + kBodyAction);
    if (action == n.action_never) {
      At<uint8_t>(a.may) = 0;
      return;
    }
    int part = n.part;
    if (action == n.action_own_rule) {
      const float heading = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57710, ball));
      const float turned = Ramp(OffBy(At<float>(motion + kMotionWay), heading), n.turned_from, n.turned_to);
      const uint8_t phase = At<uint8_t>(motion + kMotionPhase);
      part = n.action_part;
      if (uint8_t(phase - 3) <= 1) {
        const Vec3 theirs = step_of(his);
        const float sp = kmh(theirs.z * theirs.z + theirs.x * theirs.x);
        part -= int(Ramp(sp, n.mate_slow, n.mate_fast) * n.mate_takes);
      }
      part += int(float(100 - part) * turned);
    }
    const float direction = float(At<int8_t>(team + kTeamDirection));
    const float ball_up = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, ball));
    if (direction * At<float>(body + kBodyPosition) > direction * ball_up) {
      const float wide = CallFromPesFrame<float>(s, pes_fn_140A71540, analysis, At<uint8_t>(team + kTeamDirection));
      if (CallFromPesFrame<float>(s, pes_fn_14043A020, wide, motion + kMotionWay) > n.wide_off && part < n.wide_part) part = n.wide_part;
    }
    const float squared = At<Distances>(analysis + kAnalysisBallDistances).Squared(uint32_t(At<int32_t>(a.asked + kAskMan)));
    const float nearness = Nearness(std::sqrt(squared), pace);
    part += int((float(part) - 100) * n.near_takes * pace * nearness);
    const float wide = CallFromPesFrame<float>(s, pes_fn_140A71540, analysis, At<uint8_t>(team + kTeamDirection));
    const float away = Ramp(CallFromPesFrame<float>(s, pes_fn_14043A020, wide, motion + kMotionWay), n.away_from, n.away_to);
    bool to_the_end = true;
    if (count >= 0) {
      const float other = At<float>(analysis + uint64_t(int64_t(At<int32_t>(a.asked + kAskMan)) * 4) + kAnalysisWayOfMan);
      if (!(CallFromPesFrame<float>(s, pes_fn_140481B00, motion + kMotionWay, other) > n.count_off)) {
        to_the_end = false;
        if (n.count_part > float(part)) part = Towards(part, n.count_part, away);
      }
    }
    if (to_the_end) part = Towards(part, 100, away);
    const int32_t from = int32_t(At<uint16_t>(motion + kMotionContact)) * part / 100;
    if (from > int32_t(At<uint16_t>(motion + kMotionFrame))) At<uint8_t>(a.may) = 0;
    else At<int32_t>(a.result) = 2;
  }

  uint32_t who = 0xFF;  // whose the ball's last event is
  CallFromPesFrame(s, pes_fn_140A3E7D0, events, event_at, 0);
  if (CallFromPesFrame<bool>(s, pes_fn_140A60530, event_at)) {
    const uint64_t name = At<uint64_t>(event_at);
    const uint64_t of = At<uint64_t>(a.asked + uint64_t(int64_t(int32_t(name)) * 8) + kAskSideTeams);
    who = CallFromPesFrame<uint32_t>(s, pes_fn_140A62E40, of, name);
  }

  const auto may_not = [&] { At<uint8_t>(a.may) = 0; };
  if (At<int32_t>(a.result) == 2) {
    At<uint32_t>(a.way) = At<uint32_t>(motion + kMotionWay);
    const uint64_t moves = CallFromPesFrame<uint64_t>(s, pes_fn_140A57720, ball);
    const float heading = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_1404A53E0, scratch, moves));
    if (OffBy(heading, At<float>(a.way)) > n.dir_same && At<int32_t>(think + kThinkMode) != 2 && count < 0) return may_not();
    if (At<uint8_t>(motion + kMotionPhase) == 2 || CallFromPesFrame<uint8_t>(s, pes_fn_140A6E6B0, his) == 0) may_not();
    return;
  }
  const int8_t kind = At<int8_t>(motion + 1);
  if (kind == 5) return may_not();
  if (who > 21 && !CallFromPesFrame<bool>(s, pes_fn_140A6E5E0, int(kind)) &&
      !CallFromPesFrame<bool>(s, pes_fn_140A6E150, int(At<int8_t>(motion + 1))))
    return may_not();
  const Vec3& moves = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57720, ball));
  if (std::sqrt(moves.z * moves.z + moves.x * moves.x) == 0.0f) return may_not();
  if (At<uint8_t>(a.may) == 0) return;
  At<int32_t>(a.result) = 1;
  if (n.faces_it > CallFromPesFrame<float>(s, pes_fn_1404583B0, his + kBodyFacing, motion + kMotionWay)) {
    At<uint32_t>(a.way) = At<uint32_t>(motion + kMotionWay);
    return;
  }
  const float direction = float(At<int8_t>(team + kTeamDirection));
  const float ball_up = direction * At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, ball));
  if (-At<float>(At<uint64_t>(a.asked + kAskField) + 0x18) > ball_up) {
    const float way = CallFromPesFrame<float>(s, pes_fn_140A71240, analysis, At<uint8_t>(team + kTeamDirection));
    CallFromPesFrame(s, pes_fn_1405D06C0, a.way, way);
  } else if (At<uint32_t>(a.man_at) == who) {
    At<uint32_t>(a.way) = At<uint32_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57710, ball));
  } else {
    At<uint32_t>(a.way) = At<uint32_t>(his + kBodyFacing);
  }
}

void FollowsIt(PesState& s) {
  const auto stacked = [&](int nth) { return At<uint64_t>(s.gpr[RSP] + uint64_t(nth) * 8); };  // the fifth argument is nth 5
  const Asked asked{s.gpr[RDX], s.gpr[R8], s.gpr[R9], stacked(5), stacked(6)};
  s.gpr[RSP] -= 0x128;
  Follow(s, asked);
  s.gpr[RSP] += 0x128;
}

}  // namespace

PES_REPLACE(140679470, FollowsIt, {s.gpr[R9], 1}, {At<uint64_t>(s.gpr[RSP] + 40), 4}, {At<uint64_t>(s.gpr[RSP] + 48), 4})
