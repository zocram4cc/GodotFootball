// Two of the searches the chance run asks: a place for it on the opponents' offside line (0x14059ED10), and whether this man is the one who goes
// for the box (0x140603D00). See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../runs/runs.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A48A30) X(140A48A10) X(140A71560) X(140A71990) X(140A7B2C0) X(1405A4830) X(1405A6DE0) X(1405A60F0) X(1405A73C0) X(1405A65A0) X(1405A7960)  \
  X(1405A7520) X(140439E50) X(140A489D0) X(140A64030) X(1405969B0) X(140A41B30) X(140A3E190) X(14060A0B0) X(140A4C720) X(140439EF0)                \
  X(14043A0A0) X(140A714A0) X(140A72E70) X(1405988F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::chance_worth::Best;
using pes::chance_worth::kNumbers;
using pes::runs::Context;
using pes::runs::kBodyX;
using pes::runs::kTeamStates;
using pes::runs::Ranked;
using pes::shape::AddressOf;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kPitch = 0x2AA8, kMainTeams = 0x270;
constexpr uint64_t kMotionFacing = 0x554, kTeamForward = 0x254, kTeamHeading = 0x250;
constexpr uint64_t kTeamManPlace = 0x26C, kTeamManKind = 0x28C, kTeamManStride = 0x40;  // what each man of the team is on
constexpr uint64_t kTeamNotedMan = 0xB8D4, kTeamNotedAcross = 0xB8E4, kTeamNoted = 0xB8E8;  // OPEN what is noted
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kAnalysisLanes = 0x25378, kAnalysisUnknown24D20 = 0x24D20;  // OPEN the second
constexpr uint64_t kMatchAiEvents = 0xE0;
constexpr int32_t kChanceState = 30;
constexpr uint32_t kAreaBox = 0x800;  // INF: bit 11 of the field's areas at a place, for a side's way of play
constexpr int kTeam = 11, kMen = 22;

bool IsSecondTeam(int32_t player) { return player >= kTeam && player < kMen; }
uint32_t NumberInTeam(uint32_t player) { return player <= 21 ? player % kTeam : 0; }

// --- 0x14059ED10: a place on the offside line, in one of the lanes around him ---------------------------------------------------------------------

// `here` is where the search starts from, `out` gets the place. `mate` is a team-mate whose own place must be kept off (none past 21), `cap` the
// most a lane counts, `reach` the lanes looked at to each side, `any_way` leaves out that he must face it.
bool LinePlace(PesState& s, uint64_t match_ai, int32_t player, uint64_t here, uint64_t out, uint32_t mate, uint8_t cap, uint8_t reach, uint8_t any_way) {
  const int side = IsSecondTeam(player), other = side ^ 1;
  const uint64_t analysis = At<uint64_t>(match_ai + kAnalysisOfMatchAi);
  CallFromPesFrame(s, pes_fn_140A48A30, Main(), side);
  const float half_width = At<float>(At<uint64_t>(Main() + kPitch) + pes::shape::kPitchTouchLine);
  const uint64_t position = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player) + kBodyX;
  const float facing = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player) + kMotionFacing);
  const uint8_t own = CallFromPesFrame<uint8_t>(s, pes_fn_140A71560, half_width, here);
  const auto lanes = pes::chance_worth::LanesAround(own, reach);

  bool mate_goes = false;
  float mate_across = 0.0f;
  if (mate <= 21) {
    const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
    mate_across = At<float>(team + kTeamManPlace + kTeamManStride * (mate % kTeam) + 8);
    mate_goes = true;
  }
  if (lanes.first > lanes.last) return false;

  const uint64_t line = analysis + pes::shape::kOffsideLines + uint64_t(other) * pes::shape::kLinesBytes;
  Best best;
  for (uint8_t lane = lanes.first; lane <= lanes.last; ++lane) {
    const float across = CallFromPesFrame<float>(s, pes_fn_140A71990, half_width, uint32_t(lane));
    const Vec3 place{At<float>(line), 0.0f, across};
    const uint64_t at = AddressOf(place);
    const uint8_t open = At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A7B2C0, analysis + kAnalysisLanes, uint32_t(lane), uint32_t(lane)));
    const bool allowed = CallFromPesFrame<bool>(s, pes_fn_1405A4830, match_ai, player, 0, 1);

    // The ways in, asked in this order; the first that says yes makes the lane certain.
    const auto certain = [&] {
      if (CallFromPesFrame<bool>(s, pes_fn_1405A6DE0, match_ai, player, at, open, allowed, 0, 0, 0)) return true;
      if (CallFromPesFrame<bool>(s, pes_fn_1405A60F0, match_ai, player, at, open, allowed)) return true;
      if (CallFromPesFrame<bool>(s, pes_fn_1405A73C0, match_ai, player, at, open)) return true;
      if (CallFromPesFrame<bool>(s, pes_fn_1405A65A0, match_ai, player, at, open, allowed)) return true;
      if (CallFromPesFrame<bool>(s, pes_fn_1405A7960, match_ai, player, at, open, allowed)) return true;
      if (open < kNumbers.certain) {
        const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
        if (At<uint8_t>(team + kTeamNoted) != 0 && At<uint32_t>(team + kTeamNotedMan) <= 21 &&
            !(std::fabs(across - At<float>(team + kTeamNotedAcross)) > kNumbers.called_across_m))
          return true;
      }
      return CallFromPesFrame<bool>(s, pes_fn_1405A7520, match_ai, player, at, open);
    };
    uint8_t worth = certain() ? kNumbers.certain : open;
    if (worth > cap) worth = cap;

    if (any_way == 0) {
      float bearing = 0.0f;
      const float to = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, AddressOf(bearing), position, at));
      if (!pes::chance_worth::Faces(facing, to)) continue;
    }
    if (mate_goes && kNumbers.kept_off_mate_m > std::fabs(across - mate_across)) continue;
    best.Take(lane, worth, std::fabs(across - At<float>(here + 8)));
  }
  if (!best.any) return false;
  At<float>(out) = At<float>(line);
  At<float>(out + 8) = CallFromPesFrame<float>(s, pes_fn_140A71990, half_width, uint32_t(best.lane));
  return true;
}

// --- 0x140603D00: is this the man who goes for the box? One at a time. ----------------------------------------------------------------------------

class BoxRunner {
 public:
  BoxRunner(PesState& s, const Context& c, uint32_t player)
      : s_(s), c_(c), player_(player), analysis_(At<uint64_t>(c.match_ai + kAnalysisOfMatchAi)) {}

  bool Goes() {
    if (At<int32_t>(c_.team + kTeamStates + 4 * uint64_t(NumberInTeam(player_) < uint32_t(kTeam) ? NumberInTeam(player_) : 0)) < kNumbers.state_at_least)
      return false;
    const uint64_t orders = Ask<uint64_t>(pes_fn_140A489D0, Main(), c_.side);
    if (Ask<bool>(pes_fn_140A64030, player_, 13, orders, c_.team)) return false;
    const bool ordered = Ask<bool>(pes_fn_140A64030, player_, 9, orders, c_.team);
    carrier_ = Ask<uint32_t>(pes_fn_1405969B0, c_.match_ai, c_.side);
    if (carrier_ > 21) return false;
    const bool asked_for = ordered && PasserAsksForHim(orders);
    if (!BallEventLets() || Ask<bool>(pes_fn_14060A0B0, analysis_ + kAnalysisUnknown24D20, player_)) return false;

    forward_ = At<uint8_t>(c_.team + kTeamForward);
    mine_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_) + kBodyX;
    pitch_ = At<uint64_t>(Main() + kPitch);
    ball_ = analysis_ + pes::shape::kSeenBall;
    if (!PlacedToArrive() || !BallWithinReach(asked_for)) return false;
    if (AnotherRunnerThere()) return false;
    ranked_ = Ask<uint64_t>(pes_fn_140A714A0, analysis_, forward_);
    if (MatesPastTheBall() > kNumbers.most_past_ball) return false;
    if (MatesInTheBox() > kNumbers.most_in_box) return false;
    Vec3 place{};
    return !(0.0f > Ask<float>(pes_fn_1405988F0, c_.match_ai, player_, AddressOf(place), 0));
  }

 private:
  template <typename R, typename... A>
  R Ask(void (*function)(PesState&), A... arguments) {
    return CallFromPesFrame<R>(s_, function, arguments...);
  }
  float Way() const { return float(int8_t(forward_)); }
  static float X(uint64_t at) { return At<float>(at); }
  static float Z(uint64_t at) { return At<float>(at + 8); }
  float Pitch(uint64_t offset) const { return At<float>(pitch_ + offset); }

  // With the order, both he and the passer must be in the concept, and the passer must be told to look for such runs (order 3).
  bool PasserAsksForHim(uint64_t orders) {
    return Ask<bool>(pes_fn_140A41B30, c_.team, 4, NumberInTeam(player_)) && Ask<bool>(pes_fn_140A41B30, c_.team, 4, carrier_ % kTeam) &&
           Ask<bool>(pes_fn_140A64030, carrier_, 3, orders, c_.team);
  }
  bool BallEventLets() {
    const uint64_t event = Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(c_.match_ai + kMatchAiEvents), 0);
    return At<uint32_t>(event) != 3 || ((At<uint32_t>(event + 0x1C) - 3) & ~2u) != 0;
  }
  // Short of the box and inside its width, the ball to the side of it and not far across, and he ahead of ball and carrier.
  bool PlacedToArrive() {
    const float my_x = X(mine_), my_z = Z(mine_), across = std::fabs(my_z);
    const float box = Pitch(pes::shape::kPitchBox), box_across = Pitch(pes::shape::kPitchBoxAcross);
    if (across > box_across + kNumbers.wide_of_box_m) return false;
    if (my_x * Way() > box - kNumbers.short_of_box_m) return false;
    const float ball_x = X(ball_), ball_z = Z(ball_);
    if (ball_x * Way() > box + kNumbers.ball_past_box_m && Pitch(pes::shape::kPitchGoalAreaAcross) > std::fabs(ball_z)) return false;
    if (ball_x * Way() > Pitch(pes::shape::kPitchGoalArea)) return false;
    if (std::fabs(ball_z) > box_across) return false;
    if (std::fabs(my_z - ball_z) > kNumbers.ball_from_him_across_m) return false;
    if (Ask<bool>(pes_fn_140A4C720, ball_x, my_x, uint32_t(int32_t(int8_t(forward_))), kNumbers.ahead_of_ball_m)) return false;
    const uint64_t his = Ask<uint64_t>(pes_fn_140A48A10, Main(), carrier_);
    if (Ask<bool>(pes_fn_140A4C720, At<float>(his + kBodyX), X(mine_), forward_, kNumbers.ahead_of_ball_m)) return false;
    if (std::fabs(Z(mine_) - Z(ball_)) > kNumbers.check_angle_beyond_m) {
      const float heading = At<float>(c_.team + kTeamHeading);
      const float bearing = Ask<float>(pes_fn_140439EF0, ball_, mine_);
      if (kNumbers.facing_off_ball_deg > std::fabs(Ask<float>(pes_fn_14043A0A0, heading, bearing))) return false;
    }
    return true;
  }
  bool BallWithinReach(bool asked_for) const {
    const float dz = Z(mine_) - Z(ball_), dx = X(mine_) - X(ball_);
    return !(dz * dz + dx * dx > (asked_for ? kNumbers.reach_asked_sq_m2 : kNumbers.reach_sq_m2));
  }
  // A team-mate already on a chance run on his side of the ball, near his lane and further forward.
  bool AnotherRunnerThere() {
    for (int i = 0; i < kTeam; ++i) {
      const int32_t n = c_.side * kTeam + i;
      if (uint32_t(n) > 21 || At<uint8_t>(At<uint64_t>(Main() + kMainTeams) + n + pes::shape::kMatchOnPitch) == 0 || uint32_t(n) == player_) continue;
      if (At<int32_t>(c_.team + kTeamStates + 4 * i) != kChanceState) continue;
      const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), c_.side);
      const uint32_t kind = At<uint32_t>(team + kTeamManKind + kTeamManStride * i);
      if (kind == 14 || kind == 16 || kind == 20 || kind == 21) return false;  // such a run under way: nobody else goes (PES ends the whole search)
      const uint64_t mate = Ask<uint64_t>(pes_fn_140A48A10, Main(), n) + kBodyX;
      const float ball_z = Z(ball_), his = Z(mate) - ball_z;
      if (!(pes::chance_worth::Side(his) == pes::chance_worth::Side(Z(mine_) - ball_z))) continue;
      if (!(kNumbers.same_lane_m > std::fabs(his))) continue;
      if (!(Way() * X(mate) > Way() * X(mine_))) continue;
      if (Ask<bool>(pes_fn_140A4C720, X(ball_), X(mate), uint32_t(int32_t(int8_t(forward_))), kNumbers.further_than_ball_m)) return true;
    }
    return false;
  }
  // The k-th man of his side in the analysis' order of men.
  uint32_t RankedMan(uint32_t k) const {
    const bool in_table = c_.side < 2 && k < uint32_t(kTeam);
    return At<uint32_t>(ranked_ + (in_table ? sizeof(Ranked) * (int64_t(c_.side) * kTeam + k) : 0));
  }
  int MatesPastTheBall() {
    int n = 0;
    for (uint32_t k = 0; k < uint32_t(kTeam); ++k) {
      const uint32_t p = RankedMan(k);
      if (p > 21) break;
      if (p == carrier_) continue;
      const uint64_t mate = Ask<uint64_t>(pes_fn_140A48A10, Main(), p);
      if (Way() * X(ball_) > Way() * At<float>(mate + kBodyX)) break;  // in order: the rest are behind it too
      ++n;
    }
    return n;
  }
  int MatesInTheBox() {
    int n = 0;
    for (uint32_t k = 0; k < uint32_t(kTeam); ++k) {
      const uint32_t p = RankedMan(k);
      if (p > 21) break;
      const uint64_t mate = Ask<uint64_t>(pes_fn_140A48A10, Main(), p) + kBodyX;
      if (Pitch(pes::shape::kPitchBox) + kNumbers.past_box_front_m > Way() * X(mate)) continue;
      if (std::fabs(Z(mate)) > kNumbers.waiting_across_m) continue;
      if (Ask<uint32_t>(pes_fn_140A72E70, pitch_, X(mate), Z(mate), AddressOf(forward_)) & kAreaBox) ++n;
    }
    return n;
  }

  PesState& s_;
  const Context& c_;
  const uint32_t player_;
  const uint64_t analysis_;
  uint32_t carrier_ = 0;
  uint8_t forward_ = 0;  // the byte: 1 or -1, the way his side attacks along the pitch
  uint64_t mine_ = 0, pitch_ = 0, ball_ = 0, ranked_ = 0;
};

// PES's frames, so that what is still translated lies on the stack where PES's would.
constexpr uint64_t kLinePlaceFrame = 0x158, kBoxRunnerFrame = 0xE8;

// (match AI, player, from, out, team-mate kept off, most a lane counts, lanes to each side, any way he faces)
void ChanceLinePlace(PesState& s) {
  const uint64_t rsp = s.gpr[RSP], match_ai = s.gpr[RCX], here = s.gpr[R8], out = s.gpr[R9];
  const int32_t player = int32_t(s.gpr[RDX]);
  const uint32_t mate = At<uint32_t>(rsp + 0x28);
  const uint8_t cap = At<uint8_t>(rsp + 0x30), reach = At<uint8_t>(rsp + 0x38), any_way = At<uint8_t>(rsp + 0x40);
  s.gpr[RSP] = rsp - kLinePlaceFrame;
  const bool found = LinePlace(s, match_ai, player, here, out, mate, cap, reach, any_way);
  s.gpr[RSP] = rsp;
  s.gpr[RAX] = found;
}

// (the run's context, player)
void ChanceBoxRunner(PesState& s) {
  const uint64_t rsp = s.gpr[RSP];
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = rsp - kBoxRunnerFrame;
  const bool goes = BoxRunner(s, c, player).Goes();
  s.gpr[RSP] = rsp;
  s.gpr[RAX] = goes;
}

}  // namespace

PES_REPLACE_ANSWERS(14059ED10, ChanceLinePlace, 1, {s.gpr[R9], sizeof(Vec3)})
PES_REPLACE_ANSWERS(140603D00, ChanceBoxRunner, 1)
