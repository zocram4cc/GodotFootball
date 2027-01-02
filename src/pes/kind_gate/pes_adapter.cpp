// Between PES's match and rules.hpp: 0x142111610 (the man with the ball, the match, the kind of thought, its unit). It arms or disarms the unit of
// one kind of thought before the list runs it. docs/re/pes-re-carrier-ai.md 3.1.
#include <cmath>
#include <cstdint>

#include "../defence_match.hpp"
#include "../defence_memory.hpp"
#include "../pes_convert.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                              \
  X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(140A40BD0) X(140A604D0) X(140A3E190) X(141E532D0) X(141E532E0) X(140A6CE10)   \
  X(14063C950) X(140A60320) X(14063C9E0) X(14063C9C0) X(14063C990) X(14063C9B0) X(140A8F890) X(140A6E6B0) X(1404583B0) X(140439F50)   \
  X(14043A020) X(140477130) X(140458740) X(14043A0A0) X(140A3E940) X(140A62FE0) X(140A6E3C0) X(1408AEF50) X(14211EFD0) X(14211F010)   \
  X(140A73E90) X(14234E8E0) X(140A71460)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::kind_gate;
using pes::At;
using pes::Call;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMain = 0x1436F3DC8;
constexpr uint64_t kWindow = 0x8C, kSinceTouch = 0xB4, kBallAt = 0xB8, kHeight = 0xBC, kOwns = 0xE4, kOwnsPart = 0xE6, kNoTurnRule = 0x32AD,
                   kNoTurnRule2 = 0x3398;  // of the man with the ball
constexpr uint64_t kBallDistances = 0x2470C, kBearings = 0x23F7C;  // of the analysis

struct Event {
  uint8_t bytes[0x64];
};

class Gate {
 public:
  Gate(PesState& s, uint64_t him, uint64_t match, int kind, uint64_t unit) : s_(s), him_(him), match_(match), kind_(kind), unit_(unit) {}

  void Decide() {
    const int first = At<int32_t>(At<uint64_t>(match_));
    side_ = first >= 11 && first < 22 ? 1 : 0;
    clock_ = At<uint64_t>(Main() + 0x270);
    teams_ = At<uint64_t>(match_ + 8);
    block_ = At<uint64_t>(teams_ + 0x18);
    events_ = At<uint64_t>(teams_ + 0xE0);
    team_ = Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side_);
    motion_ = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), Man());
    info_ = Call<uint64_t>(s_, pes_fn_140A489F0, Main(), Man());
    body_ = Call<uint64_t>(s_, pes_fn_140A48910, Main(), Man());
    if (unit_ == 0) return;  // PES leaves at once
    Rules();
    Arm();
  }

 private:
  uint64_t Main() const { return At<uint64_t>(kMain); }
  int Man() const { return At<int32_t>(At<uint64_t>(match_)); }
  bool Owns() const { return At<uint8_t>(him_ + kOwns) != 0; }
  float Rate() { return Call<float>(s_, pes_fn_141E532D0); }
  bool IsPass() { return Call<bool>(s_, pes_fn_14063C9C0, kind_); }

  void Rules() {
    const Numbers& n = kNumbers;
    TeamAbility();
    const int32_t phase = At<int32_t>(clock_ + 0x116C);
    if (phase == n.open_play) {
      OpenPlay();
    } else if (phase == n.other_phase) {
      if (At<uint8_t>(body_ + 1) == n.other_phase_action && At<uint16_t>(body_ + 0x1C) > At<uint16_t>(body_ + 0x1A)) allowed_ = false;
    }
  }

  void TeamAbility() {
    const Numbers& n = kNumbers;
    alignas(16) uint8_t abilities[16] = {};
    Call(s_, pes_fn_140A40BD0, team_, AddressOf(abilities));
    int ability = 0;
    if (kind_ == n.dribble_team_kind)
      ability = n.dribble_ability;
    else if (kind_ == n.back_pass_team_kind)
      ability = n.back_pass_ability;
    else if (kind_ == n.safety_team_kind)
      ability = n.safety_ability;
    else
      return;
    if (!Call<bool>(s_, pes_fn_140A604D0, AddressOf(abilities), ability)) allowed_ = false;
  }

  void OpenPlay() {
    if (!Owns()) JustAfterABallForHim();
    Window();
    TurningAway();
    TouchingSoon();
    AnotherTakesIt();
    HighBall();
    AfterAWhile();
  }

  // Just after a ball meant for him only some kinds may be thought.
  void JustAfterABallForHim() {
    const Numbers& n = kNumbers;
    alignas(16) Event event = At<Event>(Call<uint64_t>(s_, pes_fn_140A3E190, events_, 0));
    const uint32_t age = At<uint32_t>(clock_ + 0x1198) - At<uint32_t>(AddressOf(event) + 0x10);
    float asked = float(Frames(Rate(), n.asked_s));
    if (Call<bool>(s_, pes_fn_140A6CE10, AddressOf(event), 0, 0)) asked = float(Frames(Rate(), n.asked_kick_s));
    uint64_t he = 0;
    Call(s_, pes_fn_14063C950, At<uint64_t>(match_), AddressOf(he));
    if (!Call<bool>(s_, pes_fn_140A60320, AddressOf(event) + 4, AddressOf(he))) return;
    if (asked <= float(age)) return;
    if (IsFreeOfTheWindow(kind_)) return;
    if (Call<bool>(s_, pes_fn_14063C9E0, kind_) || IsPass() || Call<bool>(s_, pes_fn_14063C990, kind_) || Call<bool>(s_, pes_fn_14063C9B0, kind_))
      allowed_ = false;
  }

  // The kinds that play the ball want a fresh touch and the ball within 5 m.
  void Window() {
    if (IsFreeOfTheWindow(kind_)) return;
    if (uint32_t(kind_) > 1) return FreshAndNear();
    const bool plain = At<uint8_t>(him_ + kOwnsPart) == 0;
    if (Owns()) {
      if (plain) FreshAndNear();
      return;
    }
    const uint64_t event = Call<uint64_t>(s_, pes_fn_140A3E190, events_, 0);
    const int32_t what = At<int32_t>(event);
    const bool read = uint32_t(what - 1) <= 2 || what == 16;
    if (EventLetsShoot(what, read ? At<int32_t>(event + 0x40) : 0, read ? At<uint8_t>(event + 0x45) : 0, plain)) FreshAndNear();
  }

  void FreshAndNear() {
    const Numbers& n = kNumbers;
    const float rate = Rate();
    const bool owns = Owns();
    uint32_t window = Frames(rate, n.window_s);
    if (owns) window = Frames(Rate(), n.window_owned_s);
    const bool fresh = At<uint32_t>(him_ + kSinceTouch) <= window && allowed_;
    const float squared = Call<float>(s_, pes_fn_140A8F890, him_ + kBallAt, motion_ + 0x55C);
    allowed_ = fresh && !(squared > n.ball_squared_m);
  }

  void TurningAway() {
    if (!IsPass() || !Owns() || At<uint8_t>(him_ + kNoTurnRule) != 0 || At<uint8_t>(him_ + kNoTurnRule2) != 0) return;
    if (!Call<bool>(s_, pes_fn_140A6E6B0, motion_)) return;
    if (Call<float>(s_, pes_fn_1404583B0, motion_ + 0x554, body_ + 0x124) > kNumbers.turning_deg) allowed_ = false;
  }

  void TouchingSoon() {
    if (!IsPass() || !Owns()) return;
    const uint16_t touch = At<uint16_t>(body_ + 0x1C), frame = At<uint16_t>(body_ + 0x1A);
    if (touch == 0 || !(touch > frame)) return;
    if (TouchTooSoon(frame, touch, Frames(Rate(), kNumbers.touch_soon_s))) allowed_ = false;
  }

  void AnotherTakesIt() {
    if (At<uint8_t>(team_ + 0x255) != 0 || At<int32_t>(team_ + 0x78) == Man()) return;
    if (IsPass()) allowed_ = false;
  }

  // A pass is not played off a ball above his height, unless an opponent is running at him.
  void HighBall() {
    const Numbers& n = kNumbers;
    if (!IsPass() || !Owns() || kind_ == n.back_pass_team_kind) return;
    if (AnOpponentRunsAtMe()) return;
    if (BallBelowHisHeight(At<uint8_t>(info_ + 0x12A7), At<float>(him_ + kHeight))) return;
    const uint64_t event = Call<uint64_t>(s_, pes_fn_140A3E940, events_, 8);
    if (At<int32_t>(event) == n.no_such_event) return;
    if (HisOwn(event) || HisOwn(event)) return;  // PES asks twice
    if (At<uint32_t>(event + 0x18) == 0) allowed_ = false;
  }

  bool HisOwn(uint64_t event) {
    uint64_t he = Call<uint64_t>(s_, pes_fn_140A62FE0, At<uint64_t>(match_ + 8), Man());
    return Call<bool>(s_, pes_fn_140A60320, event + 0x1C, AddressOf(he));
  }

  bool AnOpponentRunsAtMe() {
    const Numbers& n = kNumbers;
    // The nearest of theirs to the ball.
    const Nearest& their = At<Distances>(block_ + kBallDistances).of[side_ ^ 1][0];
    const int theirs = int32_t(their.player);
    if (uint32_t(theirs) > 21 || !(their.distance_squared > n.near_squared_m)) return false;
    const uint64_t motion = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), theirs);
    const int me = Man();
    const float towards = Call<float>(s_, pes_fn_140439F50, block_, me);
    const float to_me = At<float>(block_ + kBearings + 88 * theirs + int64_t(4) * me);
    const float back = Opposite(to_me);
    if (!(n.behind_deg > Call<float>(s_, pes_fn_14043A020, towards, AddressOf(back)))) return false;
    if (!(Call<float>(s_, pes_fn_140477130, motion) > n.slow_kmh)) return false;
    const float per_frame = n.run_speed_mps / Rate();
    const float heading = Call<float>(s_, pes_fn_140458740, motion, per_frame);
    return n.runs_at_me_deg > std::abs(Call<float>(s_, pes_fn_14043A0A0, to_me, heading));
  }

  // Held long enough, everything may be thought again.
  void AfterAWhile() {
    if (IsPass() && Call<bool>(s_, pes_fn_140A6E3C0, body_)) allowed_ = false;
    if (allowed_) return;
    const uint32_t held = At<uint32_t>(him_ + kWindow);
    if (held > Call<uint32_t>(s_, pes_fn_141E532E0)) allowed_ = true;
  }

  void Arm() {
    const uint64_t mode = At<uint64_t>(Main() + 0x3B0);
    if (mode != 0 && Call<int32_t>(s_, pes_fn_14234E8E0, mode) == kNumbers.match_mode && kind_ == 0) {
      const int height = pes::Cvtt32(At<float>(him_ + 0x30));
      if (Call<float>(s_, pes_fn_140A71460, block_, height) > kNumbers.far_out_squared) return Disarm();
    }
    if (!allowed_) return Disarm();
    if (State() == 0) Call(s_, pes_fn_14211F010, unit_);
    if (State() == 2 && At<int32_t>(Call<uint64_t>(s_, pes_fn_140A73E90, unit_) + 0x1C) == -1) Call(s_, pes_fn_14211F010, unit_);
  }

  int32_t State() { return Call<int32_t>(s_, pes_fn_1408AEF50, unit_); }
  void Disarm() {
    if (State() != 2 && State() != 0) Call(s_, pes_fn_14211EFD0, unit_);
  }

  PesState& s_;
  const uint64_t him_, match_;
  const int kind_;
  const uint64_t unit_;
  uint64_t clock_ = 0, teams_ = 0, block_ = 0, events_ = 0, team_ = 0, motion_ = 0, info_ = 0, body_ = 0;
  int side_ = 0;
  bool allowed_ = true;
};

// (the man with the ball, the match, kind, unit)
void KindGate(PesState& s) {
  constexpr uint64_t kBelow = 0x158;  // eight registers and 0x118 bytes
  const uint64_t him = s.gpr[RCX], match = s.gpr[RDX], unit = s.gpr[R9];
  const int kind = int32_t(s.gpr[R8]);
  s.gpr[RSP] -= kBelow;
  Gate(s, him, match, kind, unit).Decide();
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(142111610, KindGate, {s.gpr[RCX] + kWindow, 4})
