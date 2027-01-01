// Between PES's match and openness.hpp: 0x1421174F0(record, match ai, passer, mate, ball info, target, frames, ?, ?).
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "openness.hpp"

#define PES_FUNCTIONS(X)                                                                                                                            \
  X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(140A8F860) X(140474C40) X(140481B00) X(140A57720) X(14046F230) X(14124DAD0) X(140A58320) \
  X(140477130) X(140A63950) X(142118700) X(140A79640)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::pass_openness;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
// The record, 0xF8 bytes.
constexpr uint64_t kBand = 0x00, kByTeamWay = 0x04, kByHisWay = 0x08, kTarget = 0x0C, kNearest = 0x18, kBearing = 0xE0, kOffTeam = 0xE4, kOffHis = 0xE8,
                   kLength = 0xEC, kDifficulty = 0xF0, kOpenness = 0xF4;
constexpr uint64_t kInfoWay = 0x38, kInfoBall = 0x40, kInfoBallHeight = 0x44, kInfoStill = 0x6D;  // INF
constexpr uint64_t kTeamWay = 0x250, kGiftsPassing = 0x1B, kGiftsSkills = 0x40;                   // the abilities INF
constexpr uint64_t kBodyPosition = 0x55C, kBodySpeed = 0x574;

struct Asked {
  uint64_t out, context, passer;
  uint32_t mate;
  uint64_t info, target;
  uint32_t frames;
  uint8_t eighth, ninth;  // handed on to 0x142118700 (OPEN)
};

void Rate(PesState& s, const Asked& a) {
  const Numbers& n = kPes;
  const uint64_t base = s.gpr[RSP];  // PES's stack at its calls
  const uint64_t spot = base + 0x68, scratch = base + 0x7C, flag = base + 0x60;
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(a.passer + 8));
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), At<uint32_t>(a.passer));
  const uint64_t think = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), At<uint32_t>(a.passer));
  CallFromPesFrame(s, pes_fn_140A48910, Main(), At<uint32_t>(a.passer));
  CallFromPesFrame(s, pes_fn_140A48A10, Main(), a.mate);
  CallFromPesFrame(s, pes_fn_140A48910, Main(), a.mate);

  At<Vec3>(a.out + kTarget) = At<Vec3>(a.target);
  At<float>(a.out + kLength) = CallFromPesFrame<float>(s, pes_fn_140A8F860, a.info + kInfoBall, a.out + kTarget);
  At<uint32_t>(a.out + kBearing) = At<uint32_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140474C40, a.info + kInfoBall, scratch, a.out + kTarget));
  const float off_team = CallFromPesFrame<float>(s, pes_fn_140481B00, a.out + kBearing, At<float>(team + kTeamWay));
  At<float>(a.out + kOffTeam) = off_team;
  At<int32_t>(a.out + kByTeamWay) = KindByTeamWay(off_team);
  const float off_his = OffBy(At<float>(a.info + kInfoWay), At<float>(a.out + kBearing));
  At<float>(a.out + kOffHis) = off_his;
  At<int32_t>(a.out + kByHisWay) = KindByHisWay(off_his);
  At<float>(a.out + kDifficulty) = 0;

  float ball_part = 0;
  if (At<uint8_t>(a.info + kInfoStill) == 0) {
    At<Vec3>(spot) = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57720, At<uint64_t>(Main() + kMainBall)));
    const float x = At<float>(spot), z = At<float>(spot + 8);
    constexpr float kKmhPerMs = 3.6f;
    float fast = Ramp(std::sqrt(x * x + z * z) * kKmhPerMs, n.ball_slow, n.ball_fast);
    const float lengthy = Ramp(At<float>(a.out + kLength), n.pass_short, n.pass_long);
    fast *= fast;
    const float heading = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_14046F230, spot, scratch));
    float against = AgainstTheBall(OffBy(At<float>(a.out + kBearing), heading));
    against *= fast;
    ball_part = against + lengthy * fast;
    const uint64_t gifts = CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, think);
    if ((At<uint32_t>(gifts + kGiftsSkills) >> 12) & 1) ball_part *= n.gifted_keeps;
  }
  float run = 0;
  if (CallFromPesFrame<int>(s, pes_fn_140A58320, think) == n.runs_motion_kind)
    run = Ramp(CallFromPesFrame<float>(s, pes_fn_140477130, body), n.run_slow, n.run_fast);
  const float turn = Ramp(At<float>(a.out + kOffHis), n.turn_from, n.turn_to);
  const float height = At<float>(a.info + kInfoBallHeight);
  const float lifted = n.ball_down > height ? 0.0f : height >= n.ball_up ? 1.0f : (height - n.ball_down) / 0.891314f;
  At<float>(a.out + kDifficulty) = ball_part * n.ball_weight + At<float>(a.out + kDifficulty) + run * n.run_weight + turn * n.turn_weight + lifted;
  const float passing = float(At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, think) + kGiftsPassing));
  const bool ordered = CallFromPesFrame<bool>(s, pes_fn_140A63950, a.context, At<uint32_t>(a.passer + 8), 6, 0xFF);
  At<float>(a.out + kOpenness) = n.untouched;
  At<uint8_t>(flag) = 1;
  At<float>(a.out + kDifficulty) = PasserFactor(passing, ordered) * At<float>(a.out + kDifficulty);

  for (int i = 0; i < 22; ++i) {
    if (At<uint8_t>(match + kMatchOnThePitch + i) == 0) continue;
    if ((i >= 11 ? 1 : 0) != At<int32_t>(a.passer + 8))
      CallFromPesFrame(s, pes_fn_142118700, a.out, a.context, a.passer, a.mate, i, a.info, a.out + kTarget, a.frames, flag, a.eighth, a.ninth);
    const uint64_t his = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), i);
    const float ahead = float(a.frames);
    const Vec3& at = At<Vec3>(his + kBodyPosition);
    const Vec3& speed = At<Vec3>(his + kBodySpeed);
    At<float>(spot + 4) = ahead * speed.y + at.y;
    At<float>(spot) = ahead * speed.x + at.x;
    At<float>(spot + 8) = ahead * speed.z + at.z;
    const float far = CallFromPesFrame<float>(s, pes_fn_140A8F860, spot, a.target);
    Distances& list = At<Distances>(a.out + kNearest);
    const int side = i >= 11 ? 1 : 0;
    list.of[side][list.count[side]].player = uint32_t(i);
    list.of[side][list.count[side]].distance_squared = far;
    ++list.count[side];
  }
  CallFromPesFrame(s, pes_fn_140A79640, a.out + kNearest, 0);
  At<int32_t>(a.out + kBand) = At<uint8_t>(flag) != 0 ? 5 : Band(At<float>(a.out + kOpenness));
}

void RatesThePass(PesState& s) {
  const auto stacked = [&](int nth) { return At<uint64_t>(s.gpr[RSP] + uint64_t(nth) * 8); };  // the fifth argument is nth 5
  const Asked asked{s.gpr[RCX],           s.gpr[RDX],           s.gpr[R8],           uint32_t(s.gpr[R9]),  stacked(5), stacked(6),
                    uint32_t(stacked(7)), uint8_t(stacked(8)), uint8_t(stacked(9))};
  s.gpr[RSP] -= 0x188;
  Rate(s, asked);
  s.gpr[RSP] += 0x188;
}

}  // namespace

PES_REPLACE(1421174F0, RatesThePass, {s.gpr[RCX], 0xF8})
