// May this man go and contest the ball with that one (0x14096FDA0)? See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_convert.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A48910) X(140A48A10) X(140A489F0) X(140A48A30) X(141E5D4C0) X(14124DAD0) X(140A40BC0) X(140A489D0) X(140A3AF90) X(140A3B520)              \
  X(1414DAB90) X(140A3E190) X(141E532E0) X(140A57720) X(1404A53E0) X(140A57800) X(140A8FF10) X(140A53F90) X(141E532D0) X(140A6C8F0)              \
  X(140439E50) X(140A62EA0) X(1404583B0) X(140A6CF70) X(1404BCAD0) X(140A57710) X(140A57650) X(14042D470) X(140A627E0) X(140581CE0)              \
  X(140591A10) X(140A6E300) X(14096F9A0) X(140A6E3F0) X(140481B00) X(140A4DB20) X(140587E20) X(14043A0A0) X(140A92950) X(140A92C80)              \
  X(140A4FEA0) X(140A4F1E0) X(140A6E340) X(1406B3D60) X(140A6E5E0) X(1406B3C50) X(140581B70) X(140A65DB0) X(140A65B30) X(140479470)              \
  X(1406B4580) X(140A6C6D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::contest_ball::Flat;
using pes::contest_ball::kNumbers;
using pes::contest_ball::OnCircle;
using pes::contest_ball::Short;
using pes::shape::AddressOf;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMainBall = 0x40, kMainUnknown180 = 0x180, kMainTeams = 0x270;
constexpr uint64_t kQueryPlayer = 0x4, kQueryInput = 0x28, kQueryRegistry = 0x30, kQueryContext = 0x38, kQueryActions = 0x40;
constexpr uint64_t kContextMatchAi = 0x18, kContextEvents = 0xE0;
constexpr uint64_t kAnalysisFacings = 0x247D4, kAnalysisLine40 = 0x40, kAnalysisRanked = 0x22E4C, kRankedByMan = 200;
constexpr uint64_t kBodyFacing = 0x554, kBodyPosition = 0x55C, kBodyAction = 0x5D0;
constexpr uint64_t kStateKind = 0x1, kStateDone = 0x1A, kStateAll = 0x1C, kStateUnknown40 = 0x40, kTeamAttacks = 0x254;
constexpr uint64_t kAskTarget = 0x8C, kAskMan = 0x98, kAskKind = 0x9C, kAskSet = 0xA0, kAskUnknownA1 = 0xA1;
constexpr uint64_t kFrame = 0x3C8;

class Contest {
 public:
  Contest(PesState& s, uint64_t query, uint64_t other, uint64_t target, uint64_t out_flag)
      : s_(s), query_(query), other_(other), target_(target), out_flag_(out_flag) {}

  bool May() {
    Read();
    At<uint8_t>(out_flag_) = 0;
    const uint32_t now = At<uint32_t>(match_ + pes::shape::kMatchFrame);
    since_ = int32_t(now - At<uint32_t>(Event() + 0x10));
    if (registry_ == 0 && since_ < int32_t(uint8_t(Ask<uint32_t>(pes_fn_141E532E0) / 12u)) && !InTheBallsWay()) return false;
    uint32_t tmp = 255;
    if (Ask<bool>(pes_fn_140A53F90, Context(), AddressOf(tmp))) return false;
    CarryOn();
    if (At<uint32_t>(Event()) == 8) return false;
    if (OurOwnTouch()) return false;
    if (BackToTheBall()) return false;
    if (!BesideTheMan()) return false;
    if (!ClearWayToHisTarget()) return false;
    if (!FromAGoodSide()) return false;
    if (!NotTooFarBehind()) return false;
    if (!InTime()) return false;
    if (!NoMateIsBetter()) return false;
    return TheActionSaysSo();
  }

 private:
  template <typename R = void, typename... A>
  R Ask(void (*function)(PesState&), A... arguments) {
    return CallFromPesFrame<R>(s_, function, arguments...);
  }
  uint64_t Context() const { return At<uint64_t>(query_ + kQueryContext); }
  uint32_t Player() const { return At<uint32_t>(query_ + kQueryPlayer); }
  uint64_t Event() { return Ask<uint64_t>(pes_fn_140A3E190, events_, 0); }
  uint64_t Flight() { return Ask<uint64_t>(pes_fn_140A6CF70, ball_, 1); }
  float Bearing(uint64_t from, uint64_t to) {
    float angle = 0.0f;
    return At<float>(Ask<uint64_t>(pes_fn_140439E50, AddressOf(angle), from, to));
  }
  int8_t Kind(uint64_t state) const { return At<int8_t>(state + kStateKind); }

  void Read() {
    const int32_t p = At<int32_t>(query_ + kQueryPlayer);
    side_ = p >= 11 && p < 22;
    match_ = At<uint64_t>(Main() + kMainTeams);
    analysis_ = At<uint64_t>(Context() + kContextMatchAi);
    state_ = Ask<uint64_t>(pes_fn_140A48910, Main(), Player());
    body_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), Player());
    const uint64_t think = Ask<uint64_t>(pes_fn_140A489F0, Main(), Player());
    his_body_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), At<uint32_t>(other_));
    his_state_ = Ask<uint64_t>(pes_fn_140A48910, Main(), At<uint32_t>(other_));
    ball_ = At<uint64_t>(Main() + kMainBall);
    events_ = At<uint64_t>(Context() + kContextEvents);
    manager_ = At<uint64_t>(Main() + kMainUnknown180);
    team_ = Ask<uint64_t>(pes_fn_140A48A30, Main(), side_);
    registry_ = Ask<uint64_t>(pes_fn_141E5D4C0, At<uint64_t>(query_ + kQueryRegistry), 60);
    level_ = (At<uint32_t>(Ask<uint64_t>(pes_fn_14124DAD0, think) + 0x48) >> 12) & 1;
    if (Ask<uint32_t>(pes_fn_140A40BC0, team_) == 3) ++level_;
    const uint64_t orders = Ask<uint64_t>(pes_fn_140A489D0, Main(), side_);
    const uint64_t his = Ask<uint64_t>(pes_fn_140A3AF90, orders, Player());
    if (Ask<bool>(pes_fn_140A3B520, his) && At<uint8_t>(Ask<uint64_t>(pes_fn_1414DAB90, his)) >= 1) level_ = 0;
  }

  // Just after a touch: is he in the way the ball is going?
  bool InTheBallsWay() {
    const uint64_t way = Ask<uint64_t>(pes_fn_140A57720, ball_);
    float angle_room = 0.0f;
    const float angle = At<float>(Ask<uint64_t>(pes_fn_1404A53E0, AddressOf(angle_room), way));
    const uint64_t landing = Ask<uint64_t>(pes_fn_140A57800, ball_);
    return Ask<bool>(pes_fn_140A8FF10, body_ + kBodyPosition, landing, angle, 0.5f, 10.0f, 0.0f);
  }

  void CarryOn() {
    mine_ = At<Vec3>(body_ + kBodyPosition);
    theirs_ = At<Vec3>(his_body_ + kBodyPosition);
    Vec3 room{};
    const auto carry = [&](Vec3& at, uint64_t body) {
      const float k = Ask<float>(pes_fn_141E532D0) * kNumbers.carried_on_s;
      const uint64_t v = Ask<uint64_t>(pes_fn_140A6C8F0, body, AddressOf(room));
      at.x += k * At<float>(v);
      at.y += k * At<float>(v + 4);
      at.z += k * At<float>(v + 8);
    };
    carry(mine_, body_);
    carry(theirs_, his_body_);
    facing_ = At<float>(body_ + kBodyFacing);
    Ask(pes_fn_140439E50, AddressOf(to_target_), AddressOf(mine_), target_);
    forward_ = At<uint8_t>(Ask<uint64_t>(pes_fn_140A48A30, Main(), side_) + kTeamAttacks);
    action_ = At<uint32_t>(body_ + kBodyAction);
    const uint16_t all = At<uint16_t>(his_state_ + kStateAll);
    if (all != 0 && At<uint8_t>(his_state_ + kStateUnknown40) != 1 && At<uint16_t>(his_state_ + kStateDone) <= all) {
      const float left = pes::contest_ball::Left(float(At<uint16_t>(his_state_ + kStateDone)), float(all));
      factor_ = Ask<float>(pes_fn_140A92C80, left * 90.0f, 1.0f);
    }
  }

  // A ball in one of the held kinds, last with a man of our own side.
  bool OurOwnTouch() {
    const uint32_t kind = At<uint32_t>(Event());
    if (!(kind - 1 <= 2 || kind == 16)) return false;
    const int32_t man = Ask<int32_t>(pes_fn_140A62EA0, Context(), At<uint64_t>(Event() + 0x4));
    const int his_side = man >= 11 && man < 22;
    const int32_t p = At<int32_t>(query_ + kQueryPlayer);
    return his_side == int(p >= 11 && p < 22);
  }
  bool BackToTheBall() {
    const int64_t p = At<int32_t>(query_ + kQueryPlayer);
    const float way = OnCircle(OnCircle(At<float>(analysis_ + kAnalysisFacings + 4 * p) + 180.0f));
    return std::fabs(Short(At<float>(body_ + kBodyFacing) - way)) > kNumbers.behind_him_deg;
  }

  // He must be at the man's side and the man at the ball; running just ahead of him along his way to it is refused.
  bool BesideTheMan() {
    float angle = 0.0f;
    const uint64_t to_him = Ask<uint64_t>(pes_fn_140439E50, AddressOf(angle), AddressOf(mine_), AddressOf(theirs_));
    const float off = Ask<float>(pes_fn_1404583B0, body_ + kBodyFacing, to_him);
    uint64_t at = Flight();
    const float my_ball = Flat(mine_.x - At<float>(at), mine_.z - At<float>(at + 8));
    at = Flight();
    const float his_ball = Flat(theirs_.x - At<float>(at), theirs_.z - At<float>(at + 8));
    at = Flight();
    float my_way = Bearing(AddressOf(mine_), at);
    at = Flight();
    const float his_way = Bearing(AddressOf(theirs_), at);
    if (off > kNumbers.opp_side_deg) return false;
    if (his_ball > kNumbers.opp_ball_m) return false;
    Vec3 between{mine_.x - theirs_.x, mine_.y - theirs_.y, mine_.z - theirs_.z};
    Ask(pes_fn_1404BCAD0, AddressOf(between), his_way * -1.0f);
    if (!(kNumbers.beside_m > std::fabs(between.x)) || !(his_ball > my_ball)) return true;
    if (!(kNumbers.facing_ball_deg > std::fabs(Short(OnCircle(my_way) - facing_)))) return true;
    const float ball_way = At<float>(Ask<uint64_t>(pes_fn_140A57710, ball_));
    if (kNumbers.facing_ball_deg > std::fabs(Short(ball_way - facing_))) return false;
    const float speed = Ask<float>(pes_fn_14042D470, Ask<float>(pes_fn_140A57650, ball_, 1));
    return !(kNumbers.slow_ball > speed);
  }

  // With nobody on the ball: not between the man and his target with the ball further from it.
  bool ClearWayToHisTarget() {
    if (Ask<uint32_t>(pes_fn_140A627E0, Context(), 0) <= 21) return true;
    uint64_t at = Flight();
    float angle = 0.0f;
    Ask(pes_fn_140439E50, AddressOf(angle), target_, at);
    const float ox = At<float>(target_) - theirs_.x, oz = At<float>(target_ + 8) - theirs_.z;
    at = Flight();
    const float bx = At<float>(target_) - At<float>(at), bz = At<float>(target_ + 8) - At<float>(at + 8);
    Vec3 way{At<float>(target_) - theirs_.x, At<float>(target_ + 4) - theirs_.y, At<float>(target_ + 8) - theirs_.z};
    Vec3 room{};
    const uint64_t turn = Ask<uint64_t>(pes_fn_140581CE0, AddressOf(angle), AddressOf(room), -1.0f);
    Ask(pes_fn_140591A10, AddressOf(way), turn);
    if (!(kNumbers.way_blocked_m > std::fabs(way.x))) return true;
    return !(bz * bz + bx * bx > oz * oz + ox * ox);
  }

  // 0x14096F9A0 may refuse a man of level 0.
  bool FromAGoodSide() {
    good_kind_ = Ask<bool>(pes_fn_140A6E300, int32_t(Kind(state_)));
    if (good_kind_) return true;
    if (level_ == 0 && Ask<bool>(pes_fn_14096F9A0, Context(), Player(), 0, 0)) return false;
    return true;
  }

  // From behind a man in some kinds of state, only nearly along his own way to the target.
  bool NotTooFarBehind() {
    if (good_kind_) return true;
    if (!Ask<bool>(pes_fn_140A6E3F0, int32_t(Kind(his_state_)))) return true;
    const uint64_t my_at = body_ + kBodyPosition, his_at = his_body_ + kBodyPosition;
    const float to_me = Bearing(his_at, my_at);
    if (!(Ask<float>(pes_fn_140481B00, his_body_ + kBodyFacing, to_me) > kNumbers.from_behind_deg)) return true;
    const float allowed = level_ == 1 ? kNumbers.angle_one : level_ == 2 ? kNumbers.angle_two : kNumbers.angle_plain;
    const float from = OnCircle(Bearing(his_at, my_at));
    if (!(allowed > std::fabs(Short(from - to_target_)))) return true;
    return !(kNumbers.turned_deg >= std::fabs(Short(to_target_ - At<float>(body_ + kBodyFacing))));
  }

  // Unless 0x140A4FEA0 finds the way free, some orders hold him back; and a man busy long enough cannot be reached in time.
  bool InTime() {
    if (action_ - 52 > 1 && !HoldsTheLine()) return false;
    if (!Ask<bool>(pes_fn_140A6E340, int32_t(Kind(his_state_))) || At<uint16_t>(his_state_ + kStateAll) == 0) return true;
    const float d = Flat(mine_.x - At<float>(target_), mine_.z - At<float>(target_ + 8));
    const int32_t left = int32_t(At<uint16_t>(his_state_ + kStateAll)) - int32_t(At<uint16_t>(his_state_ + kStateDone));
    const int how = d > kNumbers.far_m ? 2 : d > kNumbers.near_m ? 1 : 0;
    uint16_t needs = Ask<uint16_t>(pes_fn_1406B3D60, At<uint64_t>(query_ + kQueryActions), 13, how);
    if (needs == 0) needs = 17;
    const auto of_second = [&](float share) { return uint32_t(pes::Cvtt32(float(Ask<uint32_t>(pes_fn_141E532E0)) * share)); };
    uint32_t margin = of_second(kNumbers.margin_0);
    if (level_ == 1) margin = of_second(kNumbers.margin_1);
    else if (level_ == 2) margin = of_second(kNumbers.margin_2);
    return !(left > 0 && left < int32_t(uint32_t(needs) - margin));
  }

  bool HoldsTheLine() {
    float angle = 0.0f;
    At<uint32_t>(AddressOf(angle)) = action_;
    Ask(pes_fn_140A4DB20, AddressOf(angle), uint32_t(forward_));
    const float goal = Ask<float>(pes_fn_140587E20, analysis_, uint32_t(At<uint8_t>(team_ + kTeamAttacks)), Player());
    const float turn = std::fabs(Ask<float>(pes_fn_14043A0A0, angle, goal));
    const float aim = Ask<float>(pes_fn_140A92950, angle, goal, turn * kNumbers.turn_share);
    const bool free = Ask<bool>(pes_fn_140A4FEA0, Context(), side_, AddressOf(mine_), aim, kNumbers.reach_deg, kNumbers.reach_m, 1.0f, 0);
    const uint32_t where = Ask<uint32_t>(pes_fn_140A4F1E0, AddressOf(mine_), uint32_t(forward_));
    const auto long_since = [&] { return since_ > int32_t(Ask<uint32_t>(pes_fn_141E532E0) / 9u); };
    if (!free && where == 2 && long_since() && registry_ != 0 && At<float>(registry_ + 0x78) > factor_) return false;
    const float line = At<float>(analysis_ + kAnalysisLine40 + pes::shape::kLinesBytes * uint64_t(side_));
    if (!(kNumbers.line_near_m > std::fabs(line - At<float>(body_ + kBodyPosition))) || free) return true;
    return !(long_since() && registry_ != 0 && At<float>(registry_ + 0x74) > factor_);
  }

  // A team-mate already challenging stands in the way.
  bool NoMateIsBetter() {
    for (uint32_t k = 0; k < 11; ++k) {
      const int32_t p = At<int32_t>(query_ + kQueryPlayer);
      const uint64_t list = analysis_ + kAnalysisRanked + (p < 22 ? int64_t(p) * int64_t(kRankedByMan) : 0);
      const uint64_t entry = list + 8 * (uint64_t(side_) * 11 + k);
      const uint32_t man = At<uint32_t>(entry);
      if (man > 21) continue;
      if (At<float>(entry + 4) > kNumbers.rank_reach) break;
      const uint64_t state = Ask<uint64_t>(pes_fn_140A48910, Main(), man);
      const uint8_t kind = At<uint8_t>(state + kStateKind);
      if (kind == 13) {
        uint16_t all = At<uint16_t>(state + kStateAll);
        const uint16_t done = At<uint16_t>(his_state_ + kStateDone);
        if (all == 0 || all < done) continue;
        if (uint16_t(all >> 1) <= done) return false;
        continue;
      }
      if (!Ask<bool>(pes_fn_140A6E5E0, int32_t(int8_t(kind)))) continue;
      const uint16_t all = At<uint16_t>(state + kStateAll);
      if (all == 0 || all < At<uint16_t>(state + kStateDone)) continue;
      const uint64_t his = Ask<uint64_t>(pes_fn_140A48A10, Main(), At<uint32_t>(entry));
      uint64_t at = Flight();
      const float mx = At<float>(body_ + kBodyPosition) - At<float>(at), mz = At<float>(body_ + kBodyPosition + 8) - At<float>(at + 8);
      at = Flight();
      const float hx = At<float>(his + kBodyPosition) - At<float>(at), hz = At<float>(his + kBodyPosition + 8) - At<float>(at + 8);
      if (Flat(mx, mz) > Flat(hx, hz) * kNumbers.nearer_mate) return false;
    }
    return true;
  }

  // The action itself (0x1406B4580), and for some men the way he faces.
  bool TheActionSaysSo() {
    alignas(16) uint8_t room[0x1D0] = {};
    const uint64_t ask = reinterpret_cast<uint64_t>(room), found = ask + 0x150;
    Vec3 spare{};
    Ask(pes_fn_1406B3C50, found);
    Ask(pes_fn_140581B70, ask);
    At<Vec3>(ask + kAskTarget) = At<Vec3>(target_);
    At<uint8_t>(ask + kAskSet) = 1;
    At<uint32_t>(ask + kAskMan) = At<uint32_t>(other_);
    const uint64_t input = At<uint64_t>(query_ + kQueryInput);
    uint32_t pressed = 0;
    if (input != 0) {
      uint8_t b = At<uint8_t>(input);
      if (b < 248 && uint8_t((b & 127) - 54) <= 3) At<uint8_t>(ask + kAskUnknownA1) = 1;
      b = At<uint8_t>(input);
      if (b < 248) pressed = b & 127;
    }
    if (Ask<uint32_t>(pes_fn_140A65DB0, pressed) == 2) Ask(pes_fn_140A65B30, At<uint64_t>(query_ + kQueryInput), AddressOf(spare));
    uint32_t kind = At<uint32_t>(ask + kAskKind);
    if (At<uint32_t>(body_ + kBodyAction) == 2) kind = 5;
    At<uint32_t>(ask + kAskKind) = kind;
    if (At<uint32_t>(body_ + kBodyAction) == 17) {
      if (Ask<bool>(pes_fn_140479470, manager_, Player())) kind = 5;
      At<uint32_t>(ask + kAskKind) = kind;
    }
    const uint64_t actions = At<uint64_t>(query_ + kQueryActions);
    if (actions != 0 && !Ask<bool>(pes_fn_1406B4580, actions, 13, ball_, ask, found)) return false;
    if (!Ask<bool>(pes_fn_140479470, manager_, Player()) || At<uint32_t>(body_ + kBodyAction) == 52) return true;
    float widest = kNumbers.aim_deg;
    const uint64_t moves = Ask<uint64_t>(pes_fn_140A6C6D0, body_, AddressOf(spare), 0.69444442f / Ask<float>(pes_fn_141E532D0));
    const float pace = Flat(At<float>(moves), At<float>(moves + 8));
    if (!(kNumbers.running_kmh > Ask<float>(pes_fn_14042D470, pace))) widest = kNumbers.aim_running_deg;
    float angle = 0.0f;
    const uint64_t to = Ask<uint64_t>(pes_fn_140439E50, AddressOf(angle), body_ + kBodyPosition, target_);
    return !(Ask<float>(pes_fn_1404583B0, body_ + kBodyFacing, to) > widest);
  }

  PesState& s_;
  const uint64_t query_, other_, target_, out_flag_;
  uint64_t match_ = 0, analysis_ = 0, state_ = 0, body_ = 0, his_body_ = 0, his_state_ = 0, ball_ = 0, events_ = 0, manager_ = 0, team_ = 0,
           registry_ = 0;
  int side_ = 0;
  uint32_t level_ = 0, action_ = 0;
  int32_t since_ = 0;
  uint8_t forward_ = 0;
  bool good_kind_ = false;
  float facing_ = 0.0f, factor_ = 1.0f, to_target_ = 0.0f;
  Vec3 mine_{}, theirs_{};
};

// (query, the other man, the target, flag out)
void MayContest(PesState& s) {
  const uint64_t rsp = s.gpr[RSP], query = s.gpr[RCX], other = s.gpr[RDX], target = s.gpr[R8], flag = s.gpr[R9];
  s.gpr[RSP] = rsp - kFrame;
  const bool may = Contest(s, query, other, target, flag).May();
  s.gpr[RSP] = rsp;
  s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(14096FDA0, MayContest, 1, {s.gpr[R9], 1})
