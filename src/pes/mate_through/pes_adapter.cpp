// Between PES's match and rules.hpp: 0x142123750, asked by 0x142125BB0 of one team-mate of the man on the ball.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A48A10) X(140A489F0) X(140A48A30) X(142118D20) X(141E532E0) X(141E532D0) X(140A92D40) X(14043A0A0) X(140477130) X(140474C40) X(140458740)      \
  X(140698CC0) X(14063C560) X(140698D10) X(140699710) X(1406997A0) X(140A8F890) X(1421085B0) X(141587AA0) X(14063D2F0) X(14063EA10) X(140A92C80)      \
  X(140A63950) X(14063E960) X(14063E830) X(14124DAD0) X(140507740) X(140A57800) X(140439E50) X(1405D06C0) X(14063DE20)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;
using namespace pes::mate_through;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

// The caller's object.
constexpr uint64_t kCtxCarrier = 0x0, kCtxTeams = 0x8, kCtxBall = 0x20, kCtxUnknown = 0x28;
constexpr uint64_t kCarrierDirection = 0x14, kCarrierSwitch = 0x3C;  // of the first: his number at 0
constexpr uint64_t kBallPlace = 0x40;                               // OPEN: taken to be the ball's
constexpr uint64_t kAnalysisOfTeams = 0x18, kAnalysisBallAcrossOfSide = 0x40 /* 20 bytes a side */, kNearest = 0x22E4C;
constexpr uint64_t kBodyPlace = 0x55C, kBodyStep = 0x574;
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamFlagB8A2 = 0xB8A2;
constexpr uint64_t kMainPitch = 0x2AA8, kMainBall = 0x40;
constexpr float kDegrees = 57.2957763671875f, kFullTurn_rad = 6.2831854820251465f, kSpeedPerFrame = 0.6944444179534912f;

class Question {
 public:
  Question(PesState& s, uint32_t mate, uint64_t ctx, uint8_t flag) : s_(s), mate_(mate), ctx_(ctx), flag_(flag) {}
  bool Answer();

 private:
  template <typename Result = void, typename... A>
  Result Ask(void (*f)(PesState&), A... a) {
    return CallFromPesFrame<Result>(s_, f, a...);
  }
  template <typename... A>
  bool Is(void (*f)(PesState&), A... a) {
    return Ask<bool>(f, a...);
  }
  uint64_t Man(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), man); }
  uint32_t Frames() { return Ask<uint32_t>(pes_fn_141E532E0); }  // logic frames a second
  static Vec3 After(uint64_t man, uint32_t frames) {
    const float n = float(int64_t(frames));
    const Vec3 step = At<const Vec3>(man + kBodyStep), here = At<const Vec3>(man + kBodyPlace);
    return {n * step.x + here.x, n * step.y + here.y, n * step.z + here.z};
  }
  float Bearing(uint64_t from, uint64_t to) {
    float room = 0;
    return At<float>(Ask<uint64_t>(pes_fn_140474C40, from, AddressOf(room), to));
  }
  bool SomeoneInTheWay(uint64_t man, int carrier_side, uint32_t carrier, float team_heading);
  bool ClearForTheSwitch(uint32_t carrier, int carrier_side, uint64_t mine);

  PesState& s_;
  const uint32_t mate_;
  const uint64_t ctx_;
  const uint8_t flag_;
  alignas(16) uint8_t work_[0x60] = {};
  alignas(16) uint8_t object_[0x1A0] = {};
};

// Far from goal, with the ball's half-side ahead of him: a man of the other side found ahead who is nearer the goal line than he may be.
bool Question::SomeoneInTheWay(uint64_t man, int carrier_side, uint32_t carrier, float team_heading) {
  float heading = team_heading;
  if (heading < 0.0f) heading += 360.0f;
  else if (heading >= 360.0f) heading -= 360.0f;
  const uint64_t ball = At<uint64_t>(ctx_ + kCtxBall);
  const float cone = Cone(std::fabs(At<float>(ball + kBallPlace + 8) - At<float>(man + kBodyPlace + 8)));
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(ctx_ + kCtxTeams) + kAnalysisOfTeams);
  const int other = carrier_side < 2 ? carrier_side ^ 1 : 0;
  float deep = At<float>(analysis + kAnalysisBallAcrossOfSide + int64_t(other) * 20) - At<float>(ball + kBallPlace);
  deep *= At<float>(At<uint64_t>(ctx_ + kCtxCarrier) + kCarrierDirection);
  if (!(deep > 0.0f)) return false;

  Ask(pes_fn_1421085B0, AddressOf(work_) + 4);
  At<uint32_t>(AddressOf(work_)) = 255;
  Ask(pes_fn_141587AA0, AddressOf(work_) + 4);
  float aim = heading;
  const Vec3 ahead = After(man, Frames() >> 2);
  const uint32_t quarter = Frames() >> 2;
  deep += kNumbers.search_beyond_m;
  Ask(pes_fn_14063D2F0, AddressOf(work_), At<uint64_t>(ctx_ + kCtxTeams), carrier, uint32_t(other), AddressOf(ahead), AddressOf(aim), deep, cone,
      kNumbers.search_beyond_m, uint8_t(0), quarter, flag_, kNumbers.search_unknown_bits);
  Ask(pes_fn_14063EA10, AddressOf(work_));
  const uint32_t found = At<uint32_t>(AddressOf(work_) + 8);
  if (found >= uint32_t(kPlayers)) return false;

  const uint64_t him = Man(found);
  const Vec3 mine = After(man, Frames() / 6);
  const Vec3 his = After(him, Frames() / 6);
  const float off = Folded(Bearing(AddressOf(mine), AddressOf(his)) - heading);
  const float allowed = Ask<float>(pes_fn_140A92C80, std::fabs(off), kNumbers.search_beyond_m);
  const float direction = At<float>(At<uint64_t>(ctx_ + kCtxCarrier) + kCarrierDirection);
  return direction * his.x - direction * mine.x > allowed;
}

// With the switch on: nobody near rated about as well as he is, or he is great, or nobody close.
bool Question::ClearForTheSwitch(uint32_t carrier, int carrier_side, uint64_t mine) {
  const uint64_t teams = At<uint64_t>(ctx_ + kCtxTeams), analysis = At<uint64_t>(teams + kAnalysisOfTeams);
  const auto Ratings = [&](uint64_t record) { return Ask<uint64_t>(pes_fn_14124DAD0, record); };
  uint8_t better = 1;
  const uint8_t rating = At<uint8_t>(Ratings(mine) + 0x31);
  const uint64_t list = Ask<uint64_t>(pes_fn_140507740, analysis, mate_);
  for (int k = 0;;) {
    const int other = carrier_side < 2 ? carrier_side ^ 1 : 0;
    const uint64_t entry = other < 2 && k < kTeamSize ? list + (int64_t(other) * kTeamSize + k) * 8 : list;
    const uint32_t him = At<uint32_t>(entry);
    if (him >= uint32_t(kPlayers) || At<float>(entry + 4) > kNumbers.nearby_m2) break;
    const uint64_t record = Ask<uint64_t>(pes_fn_140A489F0, Main(), him);
    if (int(rating) <= int(At<uint8_t>(Ratings(record) + 0x31)) + kNumbers.much_better_by) {
      better = 0;
      break;
    }
    if (++k >= kTeamSize) break;
  }
  const uint8_t a = At<uint8_t>(Ratings(mine) + 0x1A);
  const uint8_t b = At<uint8_t>(Ratings(mine) + 0x1D);
  const uint8_t c = At<uint8_t>(Ratings(mine) + 0x28);
  const uint8_t d = At<uint8_t>(Ratings(mine) + 0x2C);

  const int other = carrier_side < 2 ? carrier_side ^ 1 : 0;
  const int32_t me = int32_t(mate_);
  uint64_t closest = analysis + (me < kPlayers ? int64_t(me) * 200 : 0) + kNearest;
  if (other < 2) closest += int64_t(other) * 88;
  const bool alone = At<uint32_t>(closest) >= uint32_t(kPlayers) || !(kNumbers.alone_m2 > At<float>(closest + 4));
  return better || Great(a, b, c, d) || alone;
}

bool Question::Answer() {
  const uint32_t carrier = At<uint32_t>(At<uint64_t>(ctx_ + kCtxCarrier));
  const int side = int32_t(carrier) >= kTeamSize && int32_t(carrier) < kPlayers ? 1 : 0;
  const uint64_t teams = At<uint64_t>(ctx_ + kCtxTeams);
  const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
  const uint64_t man = Man(mate_);
  const uint64_t record = Ask<uint64_t>(pes_fn_140A489F0, Main(), mate_);
  const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), uint32_t(side));
  const uint64_t theirs = Ask<uint64_t>(pes_fn_140A48A30, Main(), uint32_t(side < 2 ? side ^ 1 : 0));
  float length = At<float>(pitch);
  if (At<uint8_t>(theirs + kTeamForward) != 0xFF) length = -length;
  const Vec3 goal{length, 0.0f, 0.0f};
  const uint32_t number = carrier <= 21 ? carrier % kTeamSize : 0;
  if (Ask<uint32_t>(pes_fn_142118D20, At<uint64_t>(ctx_ + kCtxUnknown) + 2924, number) != 11) return false;

  const Vec3 ahead = After(man, Frames());
  const uint64_t ball = At<uint64_t>(ctx_ + kCtxBall);
  const float from_x = At<float>(ball + kBallPlace), from_z = At<float>(ball + kBallPlace + 8);
  float bearing = 0.0f;
  if (!(ahead.z == from_z && ahead.x == from_x)) {
    bearing = Ask<float>(pes_fn_140A92D40, ahead.x - from_x, ahead.z - from_z);
    if (0.0f > bearing) bearing += kFullTurn_rad;
    bearing *= kDegrees;
  }
  if (std::fabs(Ask<float>(pes_fn_14043A0A0, At<float>(team + kTeamHeading), bearing)) > kNumbers.ahead_of_ball_deg) return false;
  if (kNumbers.least_of_477130 > Ask<float>(pes_fn_140477130, man)) return false;

  {
    const int one = int32_t(At<float>(At<uint64_t>(ctx_ + kCtxCarrier) + kCarrierDirection));
    float far_x = At<float>(pitch);
    if (uint8_t(one) != 1) far_x = -far_x;
    const Vec3 far_goal{far_x, 0.0f, 0.0f};
    const float to_goal = Bearing(man + kBodyPlace, AddressOf(far_goal));
    const float per_frame = kSpeedPerFrame / Ask<float>(pes_fn_141E532D0);
    const float running = Ask<float>(pes_fn_140458740, man, per_frame);
    if (std::fabs(Ask<float>(pes_fn_14043A0A0, to_goal, running)) > kNumbers.goalward_deg) return false;
  }

  Ask(pes_fn_140698CC0, AddressOf(object_));
  Ask(pes_fn_14063C560, AddressOf(work_), teams, mate_);
  Ask(pes_fn_140698D10, AddressOf(object_), teams, AddressOf(work_), AddressOf(ahead), At<uint64_t>(ctx_ + kCtxUnknown) + 268, uint8_t(0));
  if (!Is(pes_fn_140699710, AddressOf(object_)) || !Is(pes_fn_1406997A0, AddressOf(object_))) return false;

  const float to_goal_m2 = Ask<float>(pes_fn_140A8F890, AddressOf(goal), AddressOf(ahead));
  if (to_goal_m2 > kNumbers.near_goal_m2 && SomeoneInTheWay(man, side, carrier, At<float>(team + kTeamHeading))) return false;

  if (At<uint32_t>(At<uint64_t>(ctx_ + kCtxCarrier) + kCarrierSwitch) && !At<uint8_t>(team + kTeamFlagB8A2) &&
      !Is(pes_fn_140A63950, teams, uint32_t(side), 7u, 255u) && !Is(pes_fn_14063E960, teams, carrier, 14u) &&
      !Is(pes_fn_14063E830, teams, carrier, 3u) && !ClearForTheSwitch(carrier, side, record))
    return false;

  const uint64_t ball_object = At<uint64_t>(Main() + kMainBall);
  const uint64_t ball_at = Ask<uint64_t>(pes_fn_140A57800, ball_object);
  float room = 0, into = 0;
  const float aim = At<float>(Ask<uint64_t>(pes_fn_140439E50, AddressOf(room), ball_at, AddressOf(ahead)));
  const uint64_t direction = Ask<uint64_t>(pes_fn_1405D06C0, AddressOf(into), aim);
  const Vec3 from = At<const Vec3>(At<uint64_t>(ctx_ + kCtxBall) + kBallPlace);
  const uint32_t sixth = Frames() / 6;
  return Is(pes_fn_14063DE20, teams, mate_, AddressOf(from), direction, kNumbers.reach, kNumbers.length, kNumbers.width, uint8_t(1), sixth, flag_,
            kNumbers.last);
}

// (team-mate, the caller's object, flag) -> yes or no
void Through(PesState& s) {
  constexpr uint64_t kBelow = 0x3C8;  // seven registers and 0x390 bytes
  const uint32_t mate = uint32_t(s.gpr[RCX]);
  const uint64_t ctx = s.gpr[RDX];
  const uint8_t flag = uint8_t(s.gpr[R8]);
  s.gpr[RSP] -= kBelow;
  const bool yes = Question(s, mate, ctx, flag).Answer();
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(142123750, Through, 1)
