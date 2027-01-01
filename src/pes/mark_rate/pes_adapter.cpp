// How much a man of the other side is to be marked by this one, 0 to 100 (0x1406216A0). See README.md.
#include <bit>
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A48A10) X(141E532D0) X(140A6C6D0) X(140A92D40) X(140A62780) X(140A533A0) X(140A4C930) X(140A48910) X(140A72E70) X(140A627E0)              \
  X(140A48A30) X(140529490) X(140A63950) X(14043A0A0) X(140A3E190) X(140A6E320) X(140A489F0) X(140A58550) X(140A62180) X(140A55D40)              \
  X(141E532E0) X(140A74EC0) X(1408C50A0) X(1406213B0) X(140621550) X(140A64260) X(140A40BD0) X(140A603C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::mark_rate::kNumbers;
using pes::shape::AddressOf;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kPitch = 0x2AA8, kMainTeams = 0x270, kMainUnknown180 = 0x180;
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kEventsOfMatchAi = 0xE0;
constexpr uint64_t kAnalysisNearSpots = 141748, kAnalysisNearSpotsForward = 142236;  // ranked men, two sides of eleven
constexpr uint64_t kAnalysisRankOfMan = 0x247BE, kAnalysisRankedSq = 0x24710;
constexpr uint64_t kTeamHeading = 0x250, kTeamAttacks = 0x254, kTeamNext = 0x78, kTeamOrderValues = 0x8E08, kTeamPerNumber = 0x558;
constexpr uint64_t kTeamUnknownA53C = 0xA53C, kTeamFlagB8A3 = 0xB8A3, kTeamByteB8A4 = 0xB8A4, kTeamMaskB8BC = 0xB8BC, kTeamValueB8D0 = 0xB8D0;
constexpr uint64_t kMatchTicks11A0 = 0x11A0, kMatchTaker = 0x173C;
constexpr uint64_t kBodyUnknown1 = 0x1, kBodyUnknown1A = 0x1A, kBodyUnknown1C = 0x1C, kBodyFacing = 0x554, kBodyPosition = 0x55C,
                   kBodyAction = 0x5D0;
constexpr uint64_t kAskedMatchAi = 0x0, kAskedSide = 0x10;
constexpr uint64_t kFrame = 0x138;
constexpr int kTeam = 11;

class Rate {
 public:
  Rate(PesState& s, uint64_t asked, uint64_t team, uint64_t marker, uint64_t target, float ahead, uint8_t flag)
      : s_(s), asked_(asked), team_(team), marker_(marker), target_(target), match_ai_(At<uint64_t>(asked + kAskedMatchAi)), ahead_(ahead), flag_(flag) {}

  float Of() {
    analysis_ = At<uint64_t>(match_ai_ + kAnalysisOfMatchAi);
    ball_ = analysis_ + pes::shape::kSeenBall;
    his_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), Man(target_));
    Vec3 moves{};
    Ask(pes_fn_140A6C6D0, his_, AddressOf(moves), kNumbers.step_m_s / Ask<float>(pes_fn_141E532D0));
    his_z_ = moves.z * ahead_ + At<float>(his_ + kBodyPosition + 8);
    his_x_ = moves.x * ahead_ + At<float>(his_ + kBodyPosition);
    if (!(his_z_ == BallZ() && his_x_ == BallX())) Ask<float>(pes_fn_140A92D40, his_x_ - BallX(), his_z_ - BallZ());  // asked, not used
    side_ = At<int32_t>(asked_ + kAskedSide);
    forward_ = At<uint8_t>(team_ + kTeamAttacks);
    Ask(pes_fn_140A62780, AddressOf(goal_), match_ai_, side_);
    Ask(pes_fn_140A48A10, Main(), Man(marker_));
    match_ = At<uint64_t>(Main() + kMainTeams);
    if (MustBeMarked()) return kNumbers.full;
    return Graded();
  }

 private:
  template <typename R = void, typename... A>
  R Ask(void (*function)(PesState&), A... arguments) {
    return CallFromPesFrame<R>(s_, function, arguments...);
  }
  static uint32_t Man(uint64_t at) { return At<uint32_t>(at); }
  float BallX() const { return At<float>(ball_); }
  float BallZ() const { return At<float>(ball_ + 8); }
  float Way() const { return float(int8_t(forward_)); }
  static int Other(int32_t side) { return uint32_t(side) <= 1 ? side == 0 : 0; }
  static uint32_t Number(uint32_t man) { return man <= 21 ? man % kTeam : 0; }
  uint32_t Areas(uint64_t pitch, float x, float z) { return Ask<uint32_t>(pes_fn_140A72E70, pitch, x, z, AddressOf(forward_)); }
  bool Order(int32_t side, int which, uint32_t man) { return Ask<bool>(pes_fn_140A63950, match_ai_, side, which, man); }
  // The angle of a way, 0 to 360 degrees; 0 for no way.
  float Angle(bool none, float x, float z) {
    if (none) return 0.0f;
    float a = Ask<float>(pes_fn_140A92D40, x, z);
    if (0.0f > a) a += 6.2831855f;
    return a * 57.295776f;
  }
  float Turn(float from, float to) { return std::fabs(Ask<float>(pes_fn_14043A0A0, from, to)); }

  bool MustBeMarked() {
    if (Ask<bool>(pes_fn_140A533A0, match_ai_, 0)) {
      const uint64_t pitch = At<uint64_t>(Main() + kPitch);
      const float box = At<float>(pitch + pes::shape::kPitchBox), across = At<float>(pitch + pes::shape::kPitchBoxAcross);
      if (Ask<bool>(pes_fn_140A4C930, match_ai_, Man(marker_), his_x_))
        if (!(std::fabs(his_x_) <= box - kNumbers.near_box_m) && across > std::fabs(his_z_)) return true;
      return (int32_t(At<int32_t>(team_ + kTeamMaskB8BC)) >> (Number(Man(marker_)) & 31)) & 1;
    }
    if (At<uint32_t>(match_ + pes::shape::kMatchRestart) != 2) return false;
    const uint32_t taker = At<uint32_t>(match_ + kMatchTaker);
    if (taker > 21 || At<uint8_t>(Ask<uint64_t>(pes_fn_140A48910, Main(), taker) + kBodyUnknown1) != 28) return false;
    const uint64_t pitch = At<uint64_t>(Main() + kPitch);
    return (Areas(pitch, At<float>(his_ + kBodyPosition), At<float>(his_ + kBodyPosition + 8)) >> 10) & 1;
  }

  float Graded() {
    uint32_t on_ball = Ask<uint32_t>(pes_fn_140A627E0, match_ai_, 0);
    if (on_ball > 21) on_ball = At<uint32_t>(Ask<uint64_t>(pes_fn_140A48A30, Main(), Other(side_)) + kTeamNext);
    float rate = Ask<float>(pes_fn_140529490, match_ai_, Man(target_)) * kNumbers.full;
    const float dz = At<float>(his_ + kBodyPosition + 8) - BallZ(), dx = At<float>(his_ + kBodyPosition) - BallX();
    const float from_ball = std::sqrt(dz * dz + dx * dx);
    if (At<uint8_t>(team_ + kTeamFlagB8A3) != 0) rate *= kNumbers.line_kept_share;
    if (Order(side_, 13, 255)) rate = kNumbers.full;

    const uint64_t pitch = At<uint64_t>(Main() + kPitch);
    uint32_t wide = (int32_t(Areas(pitch, BallX(), BallZ())) >> 12) & 1;
    if (((Areas(pitch, BallX(), BallZ()) >> 13) & 1) && flag_ != 0) wide = 1;
    if ((Areas(pitch, BallX(), BallZ()) >> 10) & 1) {
      const uint64_t theirs = Ask<uint64_t>(pes_fn_140A48A30, Main(), Other(At<int32_t>(asked_ + kAskedSide)));
      const float to_goal = Angle(goal_.z == BallZ() && goal_.x == BallX(), goal_.x - BallX(), goal_.z - BallZ());
      if (Turn(to_goal, At<float>(theirs + kTeamHeading)) > kNumbers.angle_off_heading_deg) wide = 1;
    }
    const uint64_t event = Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(match_ai_ + kEventsOfMatchAi), 0);
    const uint32_t kind = At<uint32_t>(event);
    if (kind == 3 && At<uint32_t>(event + 0x40) - kind <= 1) wide = 1;
    const uint32_t how = At<uint32_t>(event + 0x1C);
    if (how == 4 && kind == 3) wide = 1;
    if (how == 5 && kind == 3) wide = 1;
    if (wide) {
      if (!(At<float>(pitch + pes::shape::kPitchBoxAcross) <= std::fabs(his_z_)) &&
          !(At<float>(pitch + pes::shape::kPitchBox) - kNumbers.set_piece_deep_m <= Way() * his_x_))
        rate = kNumbers.full;
      else
        wide = 0;
    }

    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side_);
    const bool somebody = At<uint8_t>(team + kTeamFlagB8A3) != 0 ? Ask<uint32_t>(pes_fn_140A627E0, match_ai_, 0) <= 21 : on_ball <= 21;
    if (!(wide && Order(At<int32_t>(asked_ + kAskedSide), 11, 255)) && somebody) rate = InFrontOfTheCarrier(rate, on_ball, from_ball);

    const float line = At<float>(analysis_ + pes::shape::kLinesBytes * int64_t(At<int32_t>(asked_ + kAskedSide)) + pes::shape::kOffsideLines);
    bool carrier_busy = false;
    if (on_ball <= 21) {
      const uint64_t state = Ask<uint64_t>(pes_fn_140A48910, Main(), on_ball);
      if (Ask<bool>(pes_fn_140A6E320, int32_t(At<int8_t>(state + kBodyUnknown1))))
        if (At<uint16_t>(state + kBodyUnknown1A) < At<uint16_t>(state + kBodyUnknown1C)) carrier_busy = true;
      if (At<uint32_t>(Ask<uint64_t>(pes_fn_140A48A10, Main(), on_ball) + kBodyAction) == 7) carrier_busy = true;
    }
    if (flag_ != 0) rate = AtTheLine(rate, line, from_ball, carrier_busy);
    rate = Orders(rate);

    return Finish(rate, line);
  }

  // A rate above what the carrier's facing allows comes down towards it, the more the further this man is from the ball.
  float InFrontOfTheCarrier(float rate, uint32_t on_ball, float from_ball) {
    const uint64_t body = Ask<uint64_t>(pes_fn_140A48A10, Main(), on_ball);
    const float facing = At<float>(body + kBodyFacing);
    const float way = Angle(his_z_ == BallZ() && his_x_ == BallX(), his_x_ - BallX(), his_z_ - BallZ());
    const float faced = pes::mark_rate::Fading(Turn(facing, way), kNumbers.facing_full_deg, kNumbers.facing_none_deg) * rate;
    const float far = pes::mark_rate::Rising(from_ball, kNumbers.ball_near_m, kNumbers.ball_far_m);
    if (rate > faced) rate += (faced - rate) * (far * kNumbers.full) / kNumbers.full;
    return rate;
  }

  // With the flag: a man at their line gets more, by how near the ball he is and by 0x140A58550 of the marker.
  float AtTheLine(float rate, float line, float from_ball, bool carrier_busy) {
    const float by = Way() * At<float>(his_ + kBodyPosition) - Way() * line;
    float there = pes::mark_rate::BeyondLine(by, 3.0f, 7.0f, 0.25f);
    float near = pes::mark_rate::Fading(from_ball, 10.0f, 30.0f);
    if (carrier_busy) {
      there = pes::mark_rate::BeyondLine(by, 6.0f, 8.0f, 0.5f);
      near = pes::mark_rate::Fading(from_ball, 30.0f, 40.0f);
    }
    const uint64_t think = Ask<uint64_t>(pes_fn_140A489F0, Main(), Man(marker_));
    const uint8_t gift = Ask<uint8_t>(pes_fn_140A58550, think);
    const float more = (float(gift) * kNumbers.gift_span / kNumbers.full + kNumbers.gift_floor) * (near * there * kNumbers.full - rate) / kNumbers.full + rate;
    return more <= rate ? rate : more;
  }

  float Orders(float rate) {
    if (At<uint8_t>(team_ + kTeamUnknownA53C) != 0) rate = kNumbers.full;
    const uint8_t pressing = At<uint8_t>(team_ + kTeamByteB8A4);
    if (Ask<uint32_t>(pes_fn_140A62180, match_ai_, side_, 4) == 0 &&
        !Ask<bool>(pes_fn_140A55D40, At<uint64_t>(Main() + kMainUnknown180), side_, 3) &&
        At<uint8_t>(Ask<uint64_t>(pes_fn_140A48A30, Main(), side_) + kTeamByteB8A4) >= 2) {
      const uint32_t ticks = At<uint32_t>(At<uint64_t>(Main() + kMainTeams) + kMatchTicks11A0);
      if (ticks < Ask<uint32_t>(pes_fn_141E532E0) * 5u) {
        const uint64_t table = At<uint64_t>(match_ai_ + kAnalysisOfMatchAi) + (int8_t(forward_) > 0 ? kAnalysisNearSpotsForward : kAnalysisNearSpots);
        const uint32_t marker = Man(marker_);
        for (int k = 0; k < 3; ++k) {
          const bool in_table = side_ < 2 && k < kTeam;
          if (At<uint32_t>(table + (in_table ? 8 * (int64_t(side_) * kTeam + k) : 0)) == marker) rate = kNumbers.full;
        }
      }
      const uint32_t since = Ask<uint32_t>(pes_fn_140A74EC0, At<uint64_t>(match_ai_ + kEventsOfMatchAi), At<uint64_t>(Main() + kMainTeams));
      if (since < Ask<uint32_t>(pes_fn_141E532E0) << 2) rate = kNumbers.full;
    }

    const uint32_t number = Number(Man(marker_));
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), At<int32_t>(asked_ + kAskedSide));
    const uint32_t his = Ask<uint32_t>(pes_fn_1408C50A0, team + kTeamOrderValues, number, 3);
    if (uint32_t(Other(At<int32_t>(asked_ + kAskedSide))) * kTeam + his == Man(target_) && kNumbers.his_own > rate) rate = kNumbers.his_own;
    if (Order(At<int32_t>(asked_ + kAskedSide), 14, Man(target_)) && kNumbers.full > rate) rate = kNumbers.full;

    const float level = float(pressing);
    float push;
    if (At<uint32_t>(match_ + pes::shape::kMatchPlay) == uint32_t(pes::shape::kInPlay))
      push = !(2.0f < level) ? 0.0f : level < 4.0f ? (level - 2.0f) * 0.5f : 1.0f;
    else
      push = !(2.0f < level) ? 0.0f : level < 3.0f ? level - 2.0f : 1.0f;
    return rate + push * kNumbers.full * (kNumbers.full - rate) / kNumbers.full;
  }

  float Finish(float rate, float line) {
    const uint32_t marker = Man(marker_);
    const uint32_t value = At<uint32_t>(team_ + kTeamPerNumber + 4 * uint64_t(Number(marker)));
    if (value == At<uint32_t>(team_ + kTeamValueB8D0) && kNumbers.full > rate) rate = kNumbers.full;
    if (Order(At<int32_t>(asked_ + kAskedSide), 12, 255)) {
      const float by = Way() * At<float>(his_ + kBodyPosition) - Way() * line;
      float there = pes::mark_rate::BeyondLine(by, 15.0f, 17.0f, 0.5f);
      if (flag_ != 0) there = 1.0f;
      there *= kNumbers.full;
      if (!(there <= rate)) rate = there;
    }

    const uint32_t restart = At<uint32_t>(At<uint64_t>(Main() + kMainTeams) + pes::shape::kMatchRestart);
    float slot = rate;
    if (restart == 5) {
      Ask(pes_fn_1406213B0, asked_, Man(marker_), Man(target_), AddressOf(slot));
      rate = slot;
    } else if (restart == 2) {
      Ask(pes_fn_140621550, asked_, target_, AddressOf(slot));
      rate = slot;
    } else if (restart == 4) {
      rate = AtTheRestart(rate);
    }
    if (restart != 0 && restart != 8 && Ask<bool>(pes_fn_140A64260, match_ai_, Man(target_)) && !(rate > kNumbers.dangerous))
      rate = kNumbers.dangerous;

    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side_);
    slot = rate;
    const uint64_t cap_of = Ask<uint64_t>(pes_fn_140A40BD0, team, AddressOf(slot));
    const float cap = Ask<float>(pes_fn_140A603C0, cap_of, 13);
    if (!(rate <= cap)) rate = cap;
    if (!(rate <= kNumbers.full)) rate = kNumbers.full;
    return rate;
  }

  // Restart 4: by how far the analysis has him from its point (squared; 18 to 35 m).
  float AtTheRestart(float rate) {
    const uint32_t target = Man(target_);
    const uint64_t analysis = At<uint64_t>(At<uint64_t>(asked_ + kAskedMatchAi) + kAnalysisOfMatchAi);
    float square = 0.0f;
    if (target <= 21)
      square = At<float>(analysis + kAnalysisRankedSq + 8 * uint64_t(At<uint8_t>(analysis + target + kAnalysisRankOfMan) + (target >= 11 ? 11u : 0u)));
    const float far = std::sqrt(square);
    float share = 1.0f;
    if (kNumbers.restart_near_m < far) share = far < kNumbers.restart_far_m ? (far - kNumbers.restart_far_m) / -17.0f : 0.0f;
    share *= kNumbers.full;
    return rate > share ? rate : share;
  }

  PesState& s_;
  const uint64_t asked_, team_, marker_, target_, match_ai_;
  const float ahead_;
  const uint8_t flag_;
  uint64_t analysis_ = 0, ball_ = 0, his_ = 0, match_ = 0;
  float his_x_ = 0.0f, his_z_ = 0.0f;
  int32_t side_ = 0;
  uint8_t forward_ = 0;
  Vec3 goal_{};
};

// (?, {match AI, .., side}, the marking team's block, marker, target, ticks ahead as a float, ?, flag)
void MarkRate(PesState& s) {
  const uint64_t rsp = s.gpr[RSP], asked = s.gpr[RDX], team = s.gpr[R8], marker = s.gpr[R9];
  const uint64_t target = At<uint64_t>(rsp + 0x28);
  const float ahead = At<float>(rsp + 0x30);
  const uint8_t flag = At<uint8_t>(rsp + 0x40);
  s.gpr[RSP] = rsp - kFrame;
  const float rate = Rate(s, asked, team, marker, target, ahead, flag).Of();
  s.gpr[RSP] = rsp;
  s.xmm[0][0] = std::bit_cast<uint32_t>(rate);
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(1406216A0, MarkRate)
