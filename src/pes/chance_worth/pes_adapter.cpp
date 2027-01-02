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
  X(14043A0A0) X(140A714A0) X(140A72E70) X(1405988F0) X(140A4C9A0) X(140A62850) X(141E532D0) X(140A6C6D0) X(1404C8DC0) X(140458740)              \
  X(140A627E0) X(140599E90) X(140591AB0) X(1404567E0) X(140456EA0) X(140A79640) X(140439FE0) X(140A62780) X(140A72180) X(140A8F7C0)              \
  X(140A90D80) X(1405A3080) X(140A50250) X(140655760) X(140A90D30) X(140A92D40) X(140A53DA0)                                                    \
  X(140A54130) X(140A401C0) X(1405A4790) X(140A489F0) X(140A580A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::chance_worth::Best;
using pes::chance_worth::kNumbers;
using pes::chance_worth::kRunIn;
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
constexpr uint64_t kTeamManStates = 0x4C00;  // a second state a man (OPEN), not the one of what he is doing
constexpr int32_t kChanceState = 30;
constexpr uint32_t kAreaBox = 0x800;  // INF: bit 11 of the field's areas at a place, for a side's way of play
constexpr int kTeam = 11, kMen = 22;

bool IsSecondTeam(int32_t player) { return player >= kTeam && player < kMen; }
uint32_t NumberInTeam(uint32_t player) { return player <= 21 ? player % kTeam : 0; }

// --- 0x14059ED10: a place on the offside line, in one of the lanes around him ---------------------------------------------------------------------

// `here` is where the search starts from, `out` gets the place. `mate` is a team-mate whose own place must be kept off (none past 21), `cap` the
// most a lane counts, `reach` the lanes looked at to each side, `any_way` leaves out that he must face it.
constexpr uint64_t kLinePlaceBytes = 0x158;  // PES's frame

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
  // PES keeps these in its caller's argument slots: its own in the first four, and "a mate goes" in the place of the reach, once read.
  const uint64_t entry = s.gpr[4] + kLinePlaceBytes;
  At<uint32_t>(entry + 0x08) = uint32_t(other);
  At<uint32_t>(entry + 0x10) = lanes.last;
  At<uint64_t>(entry + 0x18) = here;
  At<uint64_t>(entry + 0x20) = out;
  At<uint8_t>(entry + 0x38) = mate_goes;
  // Asked once, before the lanes and even when there are none.
  const bool allowed = CallFromPesFrame<bool>(s, pes_fn_1405A4830, match_ai, player, 0, 1);
  if (lanes.first > lanes.last) return false;

  const uint64_t line = analysis + pes::shape::kOffsideLines + uint64_t(other) * pes::shape::kLinesBytes;
  Best best;
  for (uint8_t lane = lanes.first; lane <= lanes.last; ++lane) {
    const float across = CallFromPesFrame<float>(s, pes_fn_140A71990, half_width, uint32_t(lane));
    const Vec3 place{At<float>(line), 0.0f, across};
    const uint64_t at = AddressOf(place);
    const uint8_t open = At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A7B2C0, analysis + kAnalysisLanes, uint32_t(other), uint32_t(lane)));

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
      const float to = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, entry + 0x28, position, at));  // in the mate's slot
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
    if (At<int32_t>(c_.team + kTeamManStates + 4 * uint64_t(NumberInTeam(player_))) < kNumbers.state_at_least)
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
      if (kind == 14 || kind == 16 || kind == 20 || kind == 21) return true;  // such a run under way: nobody else goes
      const uint64_t mate = Ask<uint64_t>(pes_fn_140A48A10, Main(), n) + kBodyX;
      const float ball_z = Z(ball_), his = Z(mate) - ball_z;
      if (!(pes::chance_worth::Side(his) == pes::chance_worth::Side(Z(mine_) - ball_z))) continue;
      if (!(kNumbers.same_lane_m > std::fabs(his))) continue;
      if (!(Way() * X(mate) > Way() * X(mine_))) continue;
      if (!Ask<bool>(pes_fn_140A4C720, X(ball_), X(mate), uint32_t(int32_t(int8_t(forward_))), kNumbers.further_than_ball_m)) return true;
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
      if (Pitch(pes::shape::kPitchBox) + kNumbers.past_box_front_m > Way() * X(mate)) break;  // from their goal on: the rest are further out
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

// --- 0x14059DC20: a run in behind, to the place a pass would find him -----------------------------------------------------------------------------

constexpr uint64_t kBodyFacing = 0x554, kAnalysisFirstOfThem = 0x22E4C, kFirstOfThemByMan = 200, kFirstOfThemBySide = 88;
constexpr uint64_t kAnalysisPassWays = 0x24C6A;  // OPEN: what 0x140A72180 keeps there
constexpr uint64_t kListPoints = 4, kListBytes = 0xC0, kTableBytes = 0xD0, kTableRanks = 0xB2, kTableCounts = 0xB0;

class RunIn {
 public:
  RunIn(PesState& s, uint64_t match_ai, uint32_t player, uint64_t out)
      : s_(s), match_ai_(match_ai), out_(out), analysis_(At<uint64_t>(match_ai + kAnalysisOfMatchAi)), player_(player),
        side_(IsSecondTeam(int32_t(player))) {}

  bool Find() {
    if (!Placed()) return false;
    if (!Marked()) return false;
    return Place();
  }

 private:
  template <typename R = void, typename... A>
  R Ask(void (*function)(PesState&), A... arguments) {
    return CallFromPesFrame<R>(s_, function, arguments...);
  }
  static float X(uint64_t at) { return At<float>(at); }
  static float Z(uint64_t at) { return At<float>(at + 8); }
  static float Flat(float x, float z) { return std::sqrt(z * z + x * x); }
  float Turn(float from, float to) { return std::fabs(Ask<float>(pes_fn_14043A0A0, from, to)); }
  float TicksASecond() { return Ask<float>(pes_fn_141E532D0); }  // INF
  uint32_t Ticks(float seconds) { return uint32_t(int64_t(TicksASecond() * seconds + 0.5f)); }

  // Where he and the ball are.
  bool Placed() {
    const uint64_t main = Main();
    match_ = At<uint64_t>(main + kMainTeams);
    const uint64_t pitch = At<uint64_t>(main + kPitch);
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side_);
    const float box = At<float>(pitch + pes::shape::kPitchBox), box_across = At<float>(pitch + pes::shape::kPitchBoxAcross);
    heading_ = At<float>(team + kTeamHeading);
    forward_ = At<uint8_t>(team + kTeamForward);
    const float goal_area_across = At<float>(pitch + pes::shape::kPitchGoalAreaAcross);
    me_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_);
    mine_ = me_ + kBodyX;
    way_ = float(int8_t(forward_));
    const float along = way_ * X(mine_);
    if (box - kRunIn.short_of_box_m > along) return false;
    ball_ = analysis_ + pes::shape::kSeenBall;
    const float across = std::fabs(Z(mine_));
    if (!(box_across - kRunIn.wide_inside_box_m <= across)) {
      if (goal_area_across > across) return false;
      if (kRunIn.central_ball_across_m > std::fabs(Z(mine_) - Z(ball_))) return false;
    }
    if (!(along <= box + kRunIn.past_box_m)) return false;
    if (!Ask<bool>(pes_fn_140A4C9A0, match_ai_, player_, kRunIn.asked_behind_m) && box - kRunIn.deep_enough_m > way_ * X(mine_)) return false;
    if (Ask<bool>(pes_fn_140A4C9A0, match_ai_, player_, 0.0f)) return false;
    if (std::fabs(X(mine_) - X(ball_)) > kRunIn.ball_along_m) return false;
    if (std::fabs(Z(ball_)) > std::fabs(Z(mine_))) return false;
    if (std::fabs(Z(mine_) - Z(ball_)) > kRunIn.ball_across_m) return false;
    if (!Ask<bool>(pes_fn_140A4C720, X(ball_), X(mine_), uint32_t(forward_), kRunIn.ball_deeper_m)) return false;
    const float dz = Z(mine_) - Z(ball_), dx = X(mine_) - X(ball_);
    return !(dz * dz + dx * dx > kRunIn.ball_reach_sq_m2);
  }

  // The man he has to get away from: whom 0x140A62850 names, else the first of theirs in the analysis' order for him. He must be level or ahead of
  // him and near across; one who faces the side's way must also be on the move and turned away.
  bool Marked() {
    marker_ = Ask<uint32_t>(pes_fn_140A62850, match_ai_, player_);
    if (marker_ > 21) {
      const uint64_t other = side_ == 0;
      const int64_t man = int32_t(player_);
      marker_ = At<uint32_t>(At<uint64_t>(match_ai_ + kAnalysisOfMatchAi) + kFirstOfThemBySide * other + kAnalysisFirstOfThem +
                             (man < kMen ? man * int64_t(kFirstOfThemByMan) : 0));
      if (marker_ > 21) return false;
    }
    his_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), marker_);
    if (std::fabs(Z(his_ + kBodyX)) > std::fabs(Z(mine_))) return false;
    if (std::fabs(Z(mine_) - Z(his_ + kBodyX)) > kRunIn.marker_across_m) return false;
    if (!(X(mine_) * way_ <= X(his_ + kBodyX) * way_) && !(std::fabs(X(mine_) - X(his_ + kBodyX)) <= kRunIn.level_with_marker_m)) return false;
    if (Turn(heading_, At<float>(his_ + kBodyFacing)) > kRunIn.marker_open_deg) return true;

    Vec3 moves{};
    const uint64_t moved = Ask<uint64_t>(pes_fn_140A6C6D0, his_, AddressOf(moves), kRunIn.step_m_s / TicksASecond());
    const float pace = Flat(X(moved), Z(moved));
    if (Ask<float>(pes_fn_1404C8DC0, kRunIn.marker_pace) > pace) return false;
    const float turned = Ask<float>(pes_fn_140458740, his_, kRunIn.step_m_s / TicksASecond());
    return !(kRunIn.marker_turned_deg > Turn(heading_, turned));
  }

  // Nine places past the offside line, beside the marker on the ball's side; the worthiest that can be run to and passed to.
  bool Place() {
    const uint32_t on_ball = Ask<uint32_t>(pes_fn_140A627E0, match_ai_, 0);
    if (on_ball > 21) return false;
    const uint64_t passer = Ask<uint64_t>(pes_fn_140A48A10, Main(), on_ball);
    const float passer_facing = At<float>(passer + kBodyFacing);
    const float line = Ask<float>(pes_fn_140599E90, match_ai_, side_, player_, 0);
    const float my_x = X(mine_), line_ahead = way_ * line;
    if (my_x * way_ > line_ahead) return false;
    const float toward_ball = pes::chance_worth::Side(Z(ball_) - Z(mine_));
    const float z0 = toward_ball + Z(his_ + kBodyX);
    float x = way_ * kRunIn.beyond_line_m + line;
    if (!(std::fabs(my_x - x) <= kRunIn.at_most_ahead_m)) x = way_ * kRunIn.at_most_ahead_m + my_x;
    if (!(line_ahead <= way_ * x)) x = line;

    alignas(16) uint8_t list[kListBytes];
    const uint64_t places = reinterpret_cast<uint64_t>(list);
    Ask(pes_fn_140591AB0, places);
    const float apart = toward_ball * kRunIn.places_apart_m;
    uint32_t& count = At<uint32_t>(places);
    const auto add = [&](float at_x, float at_z) {
      const uint64_t slot = places + kListPoints + sizeof(Vec3) * count;
      ++count;
      At<Vec3>(slot) = {at_x, 0.0f, at_z};
    };
    for (int row = 0; row < kRunIn.rows; ++row) {
      float z = z0;
      add(x, z);
      for (int k = 1; k < kRunIn.places_a_row; ++k) add(x, z += apart);
      x += way_ * kRunIn.rows_apart_m;
    }

    // Their men by how far off the ball-carrier's side's heading they stand, seen from the ball.
    alignas(16) uint8_t table_bytes[kTableBytes];
    const uint64_t table = reinterpret_cast<uint64_t>(table_bytes);
    Ask(pes_fn_1404567E0, table);
    uint32_t side_slot = uint32_t(side_);
    const uint32_t theirs = Ask<uint32_t>(pes_fn_140456EA0, AddressOf(side_slot));
    for (int k = 0; k < kTeam; ++k) {
      const int32_t n = int32_t(theirs) * kTeam + k;
      if (uint32_t(n) > 21 || At<uint8_t>(match_ + pes::shape::kMatchOnPitch + n) == 0) continue;
      const uint64_t body = Ask<uint64_t>(pes_fn_140A48A10, Main(), n);
      const float bearing = Ask<float>(pes_fn_140439EF0, ball_, body + kBodyX);
      const float off = Turn(heading_, bearing);
      const int team = n >= kTeam;
      At<uint32_t>(table + 8 * (uint64_t(At<uint8_t>(table + kTableCounts + team)) + kTeam * team)) = uint32_t(n);
      At<float>(table + 8 * (uint64_t(At<uint8_t>(table + kTableCounts + team)) + kTeam * team) + 4) = off;
      ++At<uint8_t>(table + kTableCounts + team);
    }
    Ask(pes_fn_140A79640, table, 0);

    const float my_facing = At<float>(me_ + kBodyFacing);
    const float to_marker = Ask<float>(pes_fn_140439FE0, At<uint64_t>(match_ai_ + kAnalysisOfMatchAi), player_, marker_);
    const uint32_t other = side_ == 0;
    Vec3 goal{};
    Ask(pes_fn_140A62780, AddressOf(goal), match_ai_, other);
    if (count == 0) return false;

    const Vec3 line_from{line, 0.0f, -1000.0f}, line_to{line, 0.0f, 1000.0f};
    const Vec3 marker_from{X(his_ + kBodyX), 0.0f, -1000.0f}, marker_to{X(his_ + kBodyX), 0.0f, 1000.0f};
    Vec3 best{0.0f, -1.0f, 0.0f};
    float best_worth = 0.0f, best_x = 0.0f;
    for (uint32_t i = 0; i < count; ++i) {
      const uint64_t at = places + kListPoints + sizeof(Vec3) * i;
      const float way_there = Ask<float>(pes_fn_140439EF0, mine_, at);
      if (kRunIn.not_at_marker_deg > Turn(way_there, to_marker)) continue;
      if (kRunIn.off_heading_deg > Turn(heading_, way_there)) continue;
      if (Turn(my_facing, way_there) > kRunIn.turn_deg) continue;
      const float pass_way = Ask<float>(pes_fn_140439EF0, ball_, at);
      if (!Ask<bool>(pes_fn_140A72180, At<uint64_t>(match_ai_ + kAnalysisOfMatchAi) + kAnalysisPassWays, pass_way)) continue;
      if (Turn(passer_facing, pass_way) > kRunIn.passer_turn_deg) continue;

      // Onside on the way there, and past the marker's depth no wider than him.
      Vec3 end = At<Vec3>(mine_);
      float angle = pes::chance_worth::OnCircle(way_there);
      Ask(pes_fn_140A8F7C0, AddressOf(end), AddressOf(angle), kRunIn.ray_m);
      Vec3 crossing{};
      if (!Ask<bool>(pes_fn_140A90D80, AddressOf(crossing), mine_, AddressOf(end), AddressOf(line_to), AddressOf(line_from))) continue;
      if (Ask<bool>(pes_fn_1405A3080, match_ai_, player_, AddressOf(crossing), 1, 1)) continue;
      Vec3 past{};
      if (!Ask<bool>(pes_fn_140A90D80, AddressOf(past), mine_, AddressOf(end), AddressOf(marker_to), AddressOf(marker_from))) continue;
      if (std::fabs(Z(his_ + kBodyX)) > std::fabs(past.z)) continue;

      const float pass_m = Flat(X(ball_) - X(at), Z(ball_) - Z(at));
      if (Ask<int32_t>(pes_fn_140A50250, match_ai_, side_, 1) <= 0 && pass_m > kRunIn.short_pass_m) continue;
      const float ball_a_tick = pass_m / float(Ask<int32_t>(pes_fn_140655760, match_ai_, player_, at, 0));

      // Each of their three nearest the ball's line: when he is at the spot where he would cut it, against the ball.
      float square_left = pes::chance_worth::OnCircle(pes::chance_worth::OnCircle(pass_way) + 90.0f);
      float square_right = pes::chance_worth::OnCircle(pes::chance_worth::OnCircle(pass_way) - 90.0f);
      const int32_t lead = OpponentsLead(table, at, ball_a_tick, square_left, square_right);

      const int32_t mine_ticks = Ask<int32_t>(pes_fn_140655760, match_ai_, player_, at, 0);
      const int32_t behind = mine_ticks - Ask<int32_t>(pes_fn_140655760, match_ai_, marker_, at, 0);
      const float worth = Worth(Flat(goal.x - X(at), goal.z - Z(at)), behind, lead);

      if (!(worth > best_worth) && (!(worth == best_worth) || !(X(at) * way_ > way_ * best_x))) continue;
      best_worth = worth, best_x = X(at), best = At<Vec3>(at);
    }

    if (0.0f > best.y) return false;
    float angle = 0.0f;
    Ask(pes_fn_140439E50, AddressOf(angle), mine_, AddressOf(best));
    Vec3 end = At<Vec3>(mine_);
    Ask(pes_fn_140A8F7C0, AddressOf(end), AddressOf(angle), kRunIn.ray_m);
    // Where the way to it crosses the offside line, else the place itself.
    if (!Ask<bool>(pes_fn_140A90D80, out_, mine_, AddressOf(end), AddressOf(line_to), AddressOf(line_from))) At<Vec3>(out_) = best;
    return true;
  }

  int32_t OpponentsLead(uint64_t table, uint64_t at, float ball_a_tick, float& square_left, float& square_right) {
    int32_t lead = 0;
    const uint64_t other = side_ == 0;
    for (int k = 0; k < kTeam; ++k) {
      const int32_t man = At<int32_t>(table + 8 * (other * kTeam + k));
      if (uint32_t(man) > 21) continue;
      if (At<uint8_t>(table + kTableRanks + man) >= kRunIn.opponents_looked_at) break;
      const uint64_t his = Ask<uint64_t>(pes_fn_140A48A10, Main(), man) + kBodyX;
      Vec3 left = At<Vec3>(his);
      Ask(pes_fn_140A8F7C0, AddressOf(left), AddressOf(square_left), kRunIn.ray_m);
      Vec3 right = At<Vec3>(his);
      Ask(pes_fn_140A8F7C0, AddressOf(right), AddressOf(square_right), kRunIn.ray_m);
      Vec3 cut{}, found{};
      const uint64_t answer = Ask<uint64_t>(pes_fn_140A90D30, AddressOf(found), AddressOf(left), AddressOf(right), ball_, at);
      if (answer != AddressOf(cut)) cut = At<Vec3>(answer);
      if (0.0f > cut.y) continue;
      // Further from the ball across than he is, yet the spot nearer than he is: can the runner get in his way?
      const float his_across = std::fabs(Z(his) - Z(ball_)), my_across = std::fabs(Z(mine_) - Z(ball_));
      if (!(his_across <= my_across) && !(my_across <= std::fabs(cut.z - Z(ball_)))) {
        float to_cut = 0.0f;
        if (!(cut.z == Z(his) && cut.x == X(his))) {
          to_cut = Ask<float>(pes_fn_140A92D40, cut.x - X(his), cut.z - Z(his));
          if (0.0f > to_cut) to_cut += 6.2831855f;
          to_cut *= 57.295776f;
        }
        if (Ask<bool>(pes_fn_140A53DA0, match_ai_, player_, his, to_cut, kRunIn.opponent_reach_deg, kRunIn.opponent_reach_m, 0.0f)) continue;
      }
      const int32_t his_ticks = Ask<int32_t>(pes_fn_140655760, match_ai_, man, AddressOf(cut), 0);
      const float ball_ticks = Flat(X(ball_) - cut.x, Z(ball_) - cut.z) / ball_a_tick;
      const int32_t ahead = int32_t(0u - uint32_t(his_ticks) - uint32_t(int32_t(ball_ticks * -kRunIn.late_share)));
      if (lead < ahead) lead = ahead;
    }
    return lead;
  }

  // Nearness to goal, and being there before the marker, less an opponent's being there before the ball. PES asks the tick rate anew for each span.
  float Worth(float to_goal_m, int32_t behind, int32_t lead) {
    float worth = pes::chance_worth::Nearness(to_goal_m) * kRunIn.worth_of_each;
    const float lost = float(Ticks(kRunIn.race_lost_s));
    const float won = float(Ticks(1.0f)) * kRunIn.race_won_s;
    const float first = pes::chance_worth::First(float(behind), lost, won);
    worth += first * first * kRunIn.worth_of_each;
    const float none = float(Ticks(1.0f)) * kRunIn.lead_none_s;
    return worth - pes::chance_worth::Lead(float(lead), none) * kRunIn.worth_of_each;
  }

  PesState& s_;
  const uint64_t match_ai_, out_, analysis_;
  const uint32_t player_;
  const int side_;
  uint32_t marker_ = 0;
  uint8_t forward_ = 0;
  float way_ = 0.0f, heading_ = 0.0f;
  uint64_t match_ = 0, me_ = 0, mine_ = 0, ball_ = 0, his_ = 0;
};

// --- 0x14060A750: the chance run's first case of its own -------------------------------------------------------------------------------------------

constexpr float kFirstCaseAhead_m = 0.3f, kFirstCaseBehind_m = -6.5f;  // for 0x140A4C9A0 (OPEN what it measures)
constexpr float kJustBegun_s = 0.5f;
constexpr int32_t kStateAlwaysLooked = 47;  // OPEN

// Not where 0x140A4C9A0 already holds at 0.3, and only with concept 3 (0x140A54130). A man in state 47 whose 0x140A580A0 is 9 to 11 is taken at
// once; else his action before this one must let 0x1405A4790 through, his present one be at most half a second old, and he hold at -6.5.
bool FirstCase(PesState& s, const Context& c, uint32_t player) {
  if (CallFromPesFrame<bool>(s, pes_fn_140A4C9A0, c.match_ai, player, kFirstCaseAhead_m)) return false;
  if (!CallFromPesFrame<bool>(s, pes_fn_140A54130, c.match_ai, player, 3)) return false;
  const uint32_t number = NumberInTeam(player);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), c.side);
  if (At<int32_t>(team + kTeamStates + 4 * uint64_t(number)) == kStateAlwaysLooked) {
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), player);
    if (uint8_t(CallFromPesFrame<uint32_t>(s, pes_fn_140A580A0, body) - 9) <= 2) return true;
  }
  const auto history = [&](int back) {
    const uint64_t now = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), c.side);
    return CallFromPesFrame<uint64_t>(s, pes_fn_140A401C0, now + pes::runs::kTeamHistory + pes::runs::kHistoryBytes * uint64_t(number), back);
  };
  const uint32_t before = At<uint32_t>(history(1));
  if (!CallFromPesFrame<bool>(s, pes_fn_1405A4790, c.match_ai, before, 0, 1, 0)) return false;
  const uint64_t present = history(0);
  const uint32_t frame = At<uint32_t>(present + pes::runs::kHistoryNow), since = At<uint32_t>(present + pes::runs::kHistorySince);
  const float ticks = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  if (frame - since > uint32_t(int64_t(ticks * kJustBegun_s + 0.5f))) return false;
  return CallFromPesFrame<bool>(s, pes_fn_140A4C9A0, c.match_ai, player, kFirstCaseBehind_m);
}

// PES's frames, so that what is still translated lies on the stack where PES's would.
constexpr uint64_t kBoxRunnerFrame = 0xE8, kRunInFrame = 0x3F8, kFirstCaseFrame = 0x38;

// (match AI, player, out)
void ChanceRunIn(PesState& s) {
  const uint64_t rsp = s.gpr[RSP], match_ai = s.gpr[RCX], out = s.gpr[R8];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = rsp - kRunInFrame;
  const bool found = RunIn(s, match_ai, player, out).Find();
  s.gpr[RSP] = rsp;
  s.gpr[RAX] = found;
}

// (match AI, player, from, out, team-mate kept off, most a lane counts, lanes to each side, any way he faces)
void ChanceLinePlace(PesState& s) {
  const uint64_t rsp = s.gpr[RSP], match_ai = s.gpr[RCX], here = s.gpr[R8], out = s.gpr[R9];
  const int32_t player = int32_t(s.gpr[RDX]);
  const uint32_t mate = At<uint32_t>(rsp + 0x28);
  const uint8_t cap = At<uint8_t>(rsp + 0x30), reach = At<uint8_t>(rsp + 0x38), any_way = At<uint8_t>(rsp + 0x40);
  s.gpr[RSP] = rsp - kLinePlaceBytes;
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

// (the run's context, player)
void ChanceFirstCase(PesState& s) {
  const uint64_t rsp = s.gpr[RSP];
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = rsp - kFirstCaseFrame;
  const bool so = FirstCase(s, c, player);
  s.gpr[RSP] = rsp;
  s.gpr[RAX] = so;
}

}  // namespace

PES_REPLACE_ANSWERS(14059ED10, ChanceLinePlace, 1, {s.gpr[R9], sizeof(Vec3)}, {s.gpr[RSP] + 0x08, 4}, {s.gpr[RSP] + 0x10, 4},
                    {s.gpr[RSP] + 0x18, 16}, {s.gpr[RSP] + 0x28, 4}, {s.gpr[RSP] + 0x38, 1})
PES_REPLACE_ANSWERS(140603D00, ChanceBoxRunner, 1)
PES_REPLACE_ANSWERS(14060A750, ChanceFirstCase, 1)
PES_REPLACE_ANSWERS(14059DC20, ChanceRunIn, 1, {s.gpr[R8], sizeof(Vec3)})
