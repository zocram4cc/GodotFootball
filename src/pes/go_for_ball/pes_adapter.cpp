// May this man go for the ball and take it before the others (0x1421162C0)? See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A489F0) X(141E532D0) X(140A3E190) X(140509E10) X(140A489D0) X(140A62D90) X(1405083A0) X(140A6CF70) X(140A57450) X(140A57800)              \
  X(140A48A10) X(14124DAD0) X(140507770) X(1405082D0) X(140A4D340) X(140A48A30) X(140A48910) X(14044E020) X(14046F230) X(14043A0A0)              \
  X(140439EF0) X(140A62EA0) X(140A6E450)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::go_for_ball::kNumbers;
using pes::shape::AddressOf;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kPitch = 0x2AA8, kMainBall = 0x40;
constexpr uint64_t kQueryPlayer = 0x4, kQueryContext = 0x38, kContextMatchAi = 0x18, kContextEvents = 0xE0;
constexpr uint64_t kAnalysisTable = 0x24840, kTableRanks = 0xB2, kTableSide = 88, kAnalysisFacings = 0x247D4, kAnalysisBallMan = 0x24838,
                   kAnalysisFlags251FA = 0x251FA;
constexpr uint64_t kThinkTicks = 0x1438, kThinkSpot = 0x1408, kThinkAim = 0x1414, kThinkSpotX = 0x143C, kThinkSpotZ = 0x1444;
constexpr uint64_t kBodyPosition = 0x55C, kBodyUnknown5D4 = 0x5D4, kStateKind = 0x1, kStateDone = 0x1A, kStateAll = 0x1C;
constexpr uint64_t kEventTeam = 0x4, kEventWho = 0x1C, kEventMan = 0x38, kOutMan = 0x10;
constexpr uint64_t kOrderSet1329 = 0x1329, kOrderTicks = 0x132C, kOrderGoes = 0x139B, kKeeperWord8D4 = 0x8D4, kTeamFlagB6DE = 0xB6DE;
constexpr uint64_t kFrame = 0x158;

class Claim {
 public:
  Claim(PesState& s, uint64_t out, uint64_t query, uint64_t keeper, uint64_t order, uint64_t asked)
      : s_(s), out_(out), query_(query), keeper_(keeper), order_(order), asked_(asked) {}

  bool May() {
    context_ = At<uint64_t>(query_ + kQueryContext);
    const int32_t player = At<int32_t>(query_ + kQueryPlayer);
    analysis_ = At<uint64_t>(context_ + kContextMatchAi);
    table_ = analysis_ + kAnalysisTable;
    rank_ = uint32_t(player) <= 21 ? At<uint8_t>(table_ + kTableRanks + player) : 0;
    mine_ = float(At<int32_t>(Think(player) + kThinkTicks));
    if (Asked() != 0) quick_ = mine_ * kNumbers.asked_share;
    else At<uint32_t>(out_ + kOutMan) = 255;
    if (mine_ >= kNumbers.too_late) return false;
    if (mine_ > Rate() * kNumbers.too_late_s) return false;
    ball_ = At<uint64_t>(Main() + kMainBall);
    event_ = Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(At<uint64_t>(query_ + kQueryContext) + kContextEvents), 0);
    if (Ask<bool>(pes_fn_140509E10, event_, ball_)) return false;

    const int32_t p = At<int32_t>(query_ + kQueryPlayer);
    side_ = p >= 11 && p < 22;
    const uint32_t other = uint32_t(side_ ^ 1);
    opponent_ = At<uint32_t>(other < 2 ? table_ + kTableSide * other : table_);
    changed_ = At<uint32_t>(out_ + kOutMan) != opponent_;
    if (changed_) At<uint32_t>(out_ + kOutMan) = opponent_;
    if (opponent_ <= 21) his_ = float(At<int32_t>(Think(opponent_) + kThinkTicks));
    Ask(pes_fn_140A489D0, Main(), side_);
    named_ = Ask<uint32_t>(pes_fn_140A62D90, context_, At<uint32_t>(query_ + kQueryPlayer), 0) == 33185;
    const bool set_piece = Ask<bool>(pes_fn_1405083A0, query_);
    ours_touched_ = At<int32_t>(event_ + kEventTeam) == side_;
    if (!ours_touched_ && !BallStaysInReach()) return false;
    Arrive();
    return set_piece ? AtASetPiece() : InPlay();
  }

 private:
  template <typename R = void, typename... A>
  R Ask(void (*function)(PesState&), A... arguments) {
    return CallFromPesFrame<R>(s_, function, arguments...);
  }
  uint64_t Think(uint32_t man) { return Ask<uint64_t>(pes_fn_140A489F0, Main(), man); }
  float Rate() { return Ask<float>(pes_fn_141E532D0); }
  uint8_t Asked() const { return At<uint8_t>(asked_); }
  static uint64_t Pitch() { return At<uint64_t>(Main() + kPitch); }
  static float Line(uint64_t offset) { return At<float>(Pitch() + offset); }
  uint64_t Flight(uint32_t tick) { return Ask<uint64_t>(pes_fn_140A6CF70, ball_, tick); }
  static uint32_t Whole(float ticks) { return uint32_t(int64_t(ticks)); }

  // The other side touched it last: where the ball is when their first man gets to it must still be worth going for.
  bool BallStaysInReach() {
    float x = 0.0f, z = 0.0f;
    if (kNumbers.too_late > his_) {
      const uint64_t at = Flight(Whole(his_));
      x = At<float>(at), z = At<float>(at + 8);
    } else {
      const uint64_t at = Flight(249);
      x = At<float>(at), z = At<float>(at + 8);
      const float beyond = his_ - kNumbers.too_late;
      Vec3 room{};
      const uint64_t moves = Ask<uint64_t>(pes_fn_140A57450, ball_, AddressOf(room), 249);
      z += beyond * At<float>(moves + 8);
      x += beyond * At<float>(moves);
    }
    const uint64_t pitch = Pitch();
    const float end = At<float>(pitch + pes::shape::kPitchGoalLine);
    const float past = (Asked() != 0 ? kNumbers.past_line_asked_m : kNumbers.past_line_m) + end;
    if (!(std::fabs(x) > past)) return !(std::fabs(z) > At<float>(pitch + pes::shape::kPitchTouchLine) + 1.0f);
    return OverTheLine(pitch);
  }

  // Going out over an end: only a ball that crosses near the goal, and soon enough.
  bool OverTheLine(uint64_t pitch) {
    const float end = At<float>(pitch + pes::shape::kPitchGoalLine);
    const float last = std::fabs(At<float>(Ask<uint64_t>(pes_fn_140A57800, ball_)));
    if (last >= end + kNumbers.clearly_out_m) return false;
    Vec3 room{};
    uint64_t moves = Ask<uint64_t>(pes_fn_140A57450, ball_, AddressOf(room), 0);
    const float ticks = std::fabs(end + kNumbers.post_m - last) / std::fabs(At<float>(moves));
    float height = 0.0f, across = 0.0f;
    if (kNumbers.too_late > ticks) {
      const uint64_t at = Flight(Whole(ticks));
      height = At<float>(at + 4), across = At<float>(at + 8);
    } else {
      const uint64_t at = Ask<uint64_t>(pes_fn_140A57800, ball_);
      height = At<float>(at + 4), across = At<float>(at + 8);
      moves = Ask<uint64_t>(pes_fn_140A57450, ball_, AddressOf(room), 0);
      height += ticks * At<float>(moves + 4);
      across += ticks * At<float>(moves + 8);
    }
    if (!(std::fabs(height) > At<float>(pitch + 0x0C) + kNumbers.over_bar_m) &&
        !(std::fabs(across) > At<float>(pitch + 0x08) + kNumbers.beside_post_m))
      return true;
    if (rank_ > 0) return false;
    float spare = Rate() * 4.0f;
    if (At<float>(pitch + pes::shape::kPitchGoalAreaAcross) > std::fabs(across)) spare *= 0.5f;
    spare += mine_;
    if (spare > his_) return false;
    return !(spare > At<float>(table_ + kTableSide * side_ + 0xC));
  }

  // Where the ball is when he gets there, and what his own numbers say.
  void Arrive() {
    const uint64_t pitch = Pitch();
    arrival_ = Whole(mine_);
    const uint64_t at = Flight(arrival_);
    const float area = At<float>(pitch + pes::shape::kPitchGoalArea) - 1.0f;
    at_z_ = At<float>(at + 8);
    at_x_ = std::fabs(At<float>(at));
    if (at_x_ > area && At<float>(pitch + pes::shape::kPitchGoalAreaAcross) > std::fabs(at_z_)) in_goal_area_ = true;
    body_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), At<uint32_t>(query_ + kQueryPlayer));
    think_ = Think(At<uint32_t>(query_ + kQueryPlayer));
    const uint32_t bits = At<uint32_t>(Ask<uint64_t>(pes_fn_14124DAD0, think_) + 0x48);
    if ((bits >> 19) & 1) bit19_ = true;
    else if ((bits >> 20) & 1) bit20_ = true;
    allowed_ = At<uint8_t>(analysis_ + kAnalysisFlags251FA + side_) != 0;
  }

  bool Goes() {
    At<uint8_t>(order_ + kOrderGoes) = 1;
    return true;
  }
  void KeeperWord(float rates) {
    if (At<uint32_t>(body_ + kBodyUnknown5D4) != 62 && !(mine_ <= Rate() * rates)) At<uint32_t>(keeper_ + kKeeperWord8D4) = 25;
  }

  // Path of 0x1405083A0: by the ticks 0x140507770 gives for state 67.
  bool AtASetPiece() {
    const uint32_t ready = Ask<uint32_t>(pes_fn_140507770, context_, At<uint32_t>(query_ + kQueryPlayer), kNumbers.state_asked_ahead);
    if (!allowed_) return false;
    if (!(Asked() != 0 && !(Rate() * 3.0f <= mine_) && !changed_)) {
      if (!(mine_ * 1.3f - quick_ <= float(ready))) {
        if (!ours_touched_) return false;
        if (!(std::fabs(At<float>(Flight(249))) > Line(pes::shape::kPitchGoalLine))) return false;
      }
    }
    const uint8_t asked = Asked();
    const uint64_t pitch = Pitch();
    const float spot_x = At<float>(think_ + kThinkSpotX);
    if (asked == 0) {
      if (At<float>(pitch + pes::shape::kPitchBox) + 1.0f >= std::fabs(spot_x)) return false;
      if (std::fabs(At<float>(think_ + kThinkSpotZ)) > At<float>(pitch + pes::shape::kPitchBoxAcross) - 1.0f) return false;
    }
    const float slack = bit19_ ? 1.0f : bit20_ ? -1.0f : 0.0f;
    bool by_goal = false;
    if (std::fabs(At<float>(think_ + kThinkSpotX)) > At<float>(pitch + pes::shape::kPitchGoalArea) - slack)
      by_goal = At<float>(pitch + pes::shape::kPitchGoalAreaAcross) > std::fabs(At<float>(think_ + kThinkSpotZ));
    if (rank_ > 0 && asked == 0) {
      float first = At<float>(table_ + kTableSide * side_ + 4);
      if (by_goal) first *= 1.3f;
      if (mine_ > first && !by_goal) {
        float margin = Rate() * 0.5f;
        const uint64_t event = Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(context_ + kContextEvents), 0);
        if (At<uint32_t>(event + kEventWho) == 4) margin = Rate() * 0.6f;
        if (margin + mine_ > float(ready)) return false;
      }
    }
    if (!(his_ + quick_ > mine_) && float(ready) <= mine_) return false;
    At<uint8_t>(order_ + kOrderGoes) = 1;
    if (At<uint32_t>(body_ + kBodyUnknown5D4) != 62 && !(mine_ <= Rate() * 1.5f)) {
      if (Line(pes::shape::kPitchGoalLine) > std::fabs(At<float>(Flight(arrival_)))) At<uint32_t>(keeper_ + kKeeperWord8D4) = 25;
    }
    return true;
  }

  // Their first man's ticks, as the order or 0x140A4D340 has them.
  void HisTicks() {
    if (opponent_ > 21) return;
    if (At<uint8_t>(order_ + kOrderSet1329) != 0) {
      if (Ask<bool>(pes_fn_1405082D0, query_)) his_ = float(At<uint32_t>(order_ + kOrderTicks));
    } else {
      const uint64_t think = Think(opponent_);
      his_ = float(Ask<int32_t>(pes_fn_140A4D340, ball_, think + kThinkSpot));
    }
  }
  float Units(float share) {
    const float rate = Rate();
    return rate * float(Asked()) * share + his_;
  }
  // Is he so late against their man that only the team's flag can still send him?
  bool Contest(float pace) {
    const float rate = Rate();
    if (pace * mine_ < rate * float(Asked()) * kNumbers.unit_asked + his_) return true;
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side_);
    if (in_goal_area_) {
      const float soon = Units(kNumbers.unit_near);
      if (soon > Rate() * kNumbers.unit_soon_s) return true;
    }
    if (At<uint8_t>(team + kTeamFlagB6DE) != 0 && Line(pes::shape::kPitchGoalAreaAcross) + 1.0f > std::fabs(at_z_)) {
      const float soon = Units(kNumbers.unit_near);
      if (!(soon <= Rate() * kNumbers.unit_early_s)) {
        const uint64_t at = Flight(Whole(his_));
        if (std::fabs(At<float>(at)) > Line(pes::shape::kPitchGoalLine) + 0.5f) return true;
      }
    }
    if (At<uint8_t>(team + kTeamFlagB6DE) != 0 && Units(kNumbers.unit_asked) > mine_ * 1.1f) return true;
    if (!named_) return false;
    if (At<uint8_t>(team + kTeamFlagB6DE) == 0) return false;
    return !(Units(kNumbers.unit_near) <= mine_);
  }

  bool InPlay() {
    const float pace = bit20_ ? kNumbers.pace_bit20 : bit19_ ? kNumbers.pace_bit19 : kNumbers.pace_plain;
    HisTicks();
    if (!Contest(pace)) return false;

    const uint64_t pitch = Pitch();
    float end = At<float>(pitch + pes::shape::kPitchGoalLine);
    end += ours_touched_ ? 2.0f : 0.0f;
    if (at_x_ > float(Asked()) * 3.0f + end) return false;
    float wide = At<float>(pitch + pes::shape::kPitchGoalAreaAcross);
    if (!bit20_) {
      wide = At<float>(pitch + pes::shape::kPitchBoxAcross);
      if (!bit19_) wide = (wide + At<float>(pitch + pes::shape::kPitchGoalAreaAcross)) * 0.5f;
    }
    const float across = std::fabs(at_z_);
    if (across > wide) {
      if (rank_ > 0) return false;
      const float until = quick_ * 1.6f + his_;
      if (!(Rate() * 1.5f + mine_ <= until)) return false;
    }
    if (Asked() == 0 && !Unhindered(pitch)) return false;
    return AgainstHisOwn(pitch, across);
  }

  bool Unhindered(uint64_t pitch) {
    const uint64_t state = Ask<uint64_t>(pes_fn_140A48910, Main(), opponent_);
    if (At<uint8_t>(state + kStateKind) == 10 && At<uint16_t>(state + kStateAll) > At<uint16_t>(state + kStateDone)) return false;
    const float dx = At<float>(think_ + kThinkAim) - At<float>(analysis_ + pes::shape::kSeenBall);
    const float dz = At<float>(think_ + kThinkAim + 8) - At<float>(analysis_ + pes::shape::kSeenBall + 8);
    if (!(0.01f > dz * dz + dx * dx)) return true;
    const uint32_t man = At<uint32_t>(analysis_ + kAnalysisBallMan);
    if (man > 21 || man == At<uint32_t>(query_ + kQueryPlayer)) return true;
    const float ticks = Ask<float>(pes_fn_14044E020, table_, man);
    if (!(ticks >= kNumbers.too_late) && !(At<float>(pitch + pes::shape::kPitchGoalLine) > std::fabs(At<float>(Flight(Whole(ticks))))))
      return true;
    // The ball goes his way: he and his aim must both lie within 10 degrees of it.
    Vec3 room{}, angle_room{};
    const uint64_t moves = Ask<uint64_t>(pes_fn_140A57450, ball_, AddressOf(room), 0);
    const uint64_t way = Ask<uint64_t>(pes_fn_14046F230, moves, AddressOf(angle_room));
    const int32_t player = At<int32_t>(query_ + kQueryPlayer);
    const float heading = At<float>(way);
    if (std::fabs(Ask<float>(pes_fn_14043A0A0, heading, At<float>(analysis_ + kAnalysisFacings + 4 * int64_t(player)))) > 10.0f) return false;
    const uint64_t body = Ask<uint64_t>(pes_fn_140A48A10, Main(), player);
    const float to_him = Ask<float>(pes_fn_140439EF0, think_ + kThinkAim, body + kBodyPosition);
    return !(std::fabs(Ask<float>(pes_fn_14043A0A0, heading, to_him)) > 10.0f);
  }

  // The nearest of his own side who could have it instead.
  bool AgainstHisOwn(uint64_t pitch, float across) {
    uint64_t entry = table_ + kTableSide * side_;
    const uint64_t side_entries = entry;
    if (rank_ > 0) {
      if (ours_touched_) {
        const uint32_t kind = At<uint32_t>(event_);
        if ((kind - 1 <= 2 || kind == 16) &&
            Ask<uint32_t>(pes_fn_140A62EA0, context_, At<uint64_t>(event_ + kEventMan)) != At<uint32_t>(query_ + kQueryPlayer))
          return false;
      }
      if (Rate() + quick_ <= mine_) return false;
    } else {
      entry += 8;
    }
    const uint32_t man = At<uint32_t>(entry);
    if (man > 21) return true;
    if (!(10000.0f > At<float>(side_entries + 0xC))) return true;
    const uint64_t think = Think(man);
    Vec3 spot = At<Vec3>(think + kThinkSpot);
    const float ticks = Ask<float>(pes_fn_14044E020, table_, man);
    float x = spot.x, z = spot.z;
    if (kNumbers.too_late > ticks) {
      const uint64_t at = Flight(Whole(ticks));
      x = At<float>(at), z = At<float>(at + 8);
    }
    if (ours_touched_ && kNumbers.too_late > ticks) {
      if (std::fabs(x) > At<float>(pitch + pes::shape::kPitchGoalLine)) return true;
      if (std::fabs(z) > At<float>(pitch + pes::shape::kPitchTouchLine)) return true;
    }

    float margin = Rate() * 0.5f;
    float slower = Rate() * 1.2f;
    const float box = At<float>(pitch + pes::shape::kPitchBox);
    if (bit19_) {
      slower = Rate() * 0.8f;
      if (allowed_ && at_x_ > box + 2.0f) margin += margin;
    } else {
      if (bit20_) slower = Rate() * 1.5f;
      if (box + 2.0f > at_x_) slower += slower;
      else if (allowed_) margin *= 1.5f;
    }
    margin += ticks;
    margin += quick_;
    return Last(pitch, across, ticks, margin, slower);
  }

  // From here on "yes" leaves the order's byte alone, as PES does: only the last way out sets it.
  bool Last(uint64_t pitch, float across, float ticks, float margin, float slower) {
    if (his_ >= margin) {  // `ticks` may not be a number, and then every one of these lets him on
      const float until = slower + mine_;
      if (Asked() == 0) {
        if (until >= ticks) return false;
      } else if (until >= ticks + quick_) {
        return false;
      }
    }
    if (slower + mine_ >= float(Asked()) * slower + ticks) {
      float least = At<float>(pitch + pes::shape::kPitchBox);
      if (bit20_) least += 3.0f;
      else if (bit19_) least -= 5.0f;
      if (least > at_x_) return false;
      if (across > At<float>(pitch + pes::shape::kPitchGoalAreaAcross)) return false;
    }
    if (!(his_ > Rate() * 0.5f + mine_)) {
      if (his_ <= mine_) return true;
      if (!(mine_ > ticks)) return true;
    }
    const uint64_t state = Ask<uint64_t>(pes_fn_140A48910, Main(), At<uint32_t>(query_ + kQueryPlayer));
    if (Ask<bool>(pes_fn_140A6E450, int32_t(At<int8_t>(state + kStateKind)))) {
      const uint16_t all = At<uint16_t>(state + kStateAll);
      if (all == 0) return true;
      const uint16_t done = At<uint16_t>(state + kStateDone);
      if (done != 0 && all < done) return true;
    }
    KeeperWord(2.0f);
    return Goes();
  }

  PesState& s_;
  const uint64_t out_, query_, keeper_, order_, asked_;
  uint64_t context_ = 0, analysis_ = 0, table_ = 0, ball_ = 0, event_ = 0, body_ = 0, think_ = 0;
  uint8_t rank_ = 0;
  int32_t side_ = 0;
  uint32_t opponent_ = 0, arrival_ = 0;
  float mine_ = 0.0f, his_ = 0.0f, quick_ = 0.0f, at_x_ = 0.0f, at_z_ = 0.0f;
  bool changed_ = false, named_ = false, ours_touched_ = false, in_goal_area_ = false, bit19_ = false, bit20_ = false, allowed_ = false;
};

// (out, query, keeper's words, the order, flag byte)
void MayClaim(PesState& s) {
  const uint64_t rsp = s.gpr[RSP], out = s.gpr[RCX], query = s.gpr[RDX], keeper = s.gpr[R8], order = s.gpr[R9];
  const uint64_t asked = At<uint64_t>(rsp + 0x28);
  s.gpr[RSP] = rsp - kFrame;
  const bool may = Claim(s, out, query, keeper, order, asked).May();
  s.gpr[RSP] = rsp;
  s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(1421162C0, MayClaim, 1, {s.gpr[RCX] + kOutMan, 4}, {s.gpr[R8] + kKeeperWord8D4, 4}, {s.gpr[R9] + kOrderGoes, 1})
