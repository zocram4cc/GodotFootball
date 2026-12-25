// Where PES asks how far a kick can stray: reads what error.hpp asks for out of PES's match. Everything here knows PES's calling convention and
// addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-kick-scatter.md, pes-re-kick-kinds.md.
#include <algorithm>
#include <cmath>

#include "../angles.hpp"
#include "../ball_flight/flight.hpp"
#include "../kick_memory.hpp"
#include "../pes_replace.hpp"
#include "pes_errors.hpp"

void pes_fn_14071D770(PesState& s);  // (kicker, whether the time he took counts) -> his skill at this kick
void pes_fn_14071ECF0(PesState& s);  // (kicker, least, most): the speeds he can hit it with, km/h
void pes_fn_140723320(PesState& s);  // (kicker) -> how much the opponents hamper him
void pes_fn_1406EA340(PesState& s);  // (kicker, the fallen too, from metres, from degrees, to degrees) -> his nearest opponent
void pes_fn_1406EA110(PesState& s);  // (kicker's running, 1) -> km/h
void pes_fn_1407246E0(PesState& s);  // (kicker) -> he plays a header
void pes_fn_1406B0ED0(PesState& s);  // () -> PES's table of clips
void pes_fn_1406B0250(PesState& s);  // (table, clip, mirrored) -> how often the foot touches the ball in it
void pes_fn_140A48A10(PesState& s);  // (match, player) -> his running

namespace pes::kick_error {
namespace {

using namespace kick;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kKickerRunning = 0xAC0;
constexpr int8_t kJostle = 72;
constexpr uint64_t kMainMatch = 0x270, kMatchFrame = 0x1198;
constexpr uint64_t kMotionPushedBy = 0x610, kMotionPush = 0x63C, kMotionPushedAt = 0x658;  // INF

// Who steers a player: 24 entries at +0x180 of PES's match.
struct Controller {
  uint8_t unknown_00[0x0D];
  bool is_computer;
  uint8_t unknown_0E[0x20 - 0x0E];
  uint32_t player;
  uint8_t unknown_24[0x68 - 0x24];
  uint8_t unknown_68[3];
  int8_t pass_help;   // 0: none
  uint8_t unknown_6C;
  uint8_t shooting;   // kManualShooting
  uint8_t unknown_6E[0x74 - 0x6E];
};
static_assert(sizeof(Controller) == 0x74 && offsetof(Controller, player) == 0x20 && offsetof(Controller, pass_help) == 0x6B && offsetof(Controller, shooting) == 0x6D);
constexpr uint8_t kManualShooting = 2;

const Controller* UserOf(uint32_t player) {
  constexpr uint64_t kControllers = 0x180;
  constexpr int kCount = 24;
  const auto& controllers = At<const Controller[kCount]>(At<uint64_t>(Main() + kControllers));
  const auto* of = std::find_if(std::begin(controllers), std::end(controllers), [&](const Controller& c) { return c.player == player; });
  return of != std::end(controllers) && !of->is_computer ? of : nullptr;
}

int StepsPerSecondWhole() { return At<int32_t>(0x14351AE50); }

class Reading {
 public:
  Reading(PesState& s, uint64_t at, const Vec3& velocity) : s_(s), view_(s, at), he_(view_.Memory()), velocity_(velocity) {}

  Kick Read() const {
    Kick kick = {};
    ReadChoice(kick);
    ReadBalls(kick);
    ReadHimself(kick);
    ReadOpponents(kick);
    kick.chosen.direction = DirectionOf(kick);
    return kick;
  }

 private:
  void ReadChoice(Kick& kick) const {
    const Technique& technique = TechniqueOf(view_.Chosen().kind);
    kick.chosen = view_.Chosen(), kick.direction_chosen = kick.chosen.direction;
    kick.part = technique.part, kick.swing = technique.swing, kick.style = he_.style, kick.clip = he_.clip;
    kick.with_left = he_.with_left, kick.is_shot = he_.action == Action::kShot, kick.is_open_play = IsOpenPlayKick(he_.action);
    kick.is_cross = he_.order == kOrderedCross, kick.is_late = he_.flags & kLate;
    kick.clip_has_one_contact = Call<int32_t>(s_, pes_fn_1406B0250, Call<uint64_t>(s_, pes_fn_1406B0ED0), int(he_.clip), 0) == 1;
    kick.is_header_in_clip = Call<bool>(s_, pes_fn_1407246E0, view_.Address());
    kick.is_manual = he_.orders & kManual, kick.is_aimed_by_user = he_.orders & kAimed;
    if (const Controller* user = UserOf(uint32_t(int(he_.number)))) {
      kick.is_users = true;
      kick.users_errors_are_off = kick.is_shot ? user->shooting == kManualShooting : user->pass_help == 0;
    }
  }

  void ReadBalls(Kick& kick) const {
    kick.speed = KmhOf(Length(velocity_)), kick.bearing = BearingOf(velocity_);
    const float flat = FlatLength(velocity_);
    kick.elevation = ArcTangent(velocity_.y, flat) * kDegreesPerRadian;
    kick.elevation_exact = std::atan2(velocity_.y, flat) * kDegreesPerRadian;
    kick.target_height = he_.target.y, kick.goal_height = FieldAt(kFieldGoalHeight);

    const Ball& ball = TheBall();
    const Vec3 movement = MovementOf(ball, 1);
    const float rise = StepsPerSecond() * movement.y;
    kick.height = ball.track.sample[0].position.y, kick.height_next = ball.track.sample[1].position.y;
    kick.ball_speed = KmhOf(Length(movement)), kick.ball_speed_flat = KmhOf(FlatLength(movement));
    kick.ball_speed_flat_next = KmhOf(FlatLength(MovementOf(ball, 2)));
    kick.ball_rising = KmhOf(movement.y), kick.ball_bearing = ball.bearing, kick.ball_bearing_next = BearingOf(movement);
    kick.ball_hop = rise * rise * 0.5f / ball_flight::kGravity_mps2 + kick.height_next;
    const Vec3 against_him = {movement.x - he_.velocity_at_clip.x, movement.y - he_.velocity_at_clip.y, movement.z - he_.velocity_at_clip.z};
    kick.meeting = KmhOf(Length(against_him)), kick.meeting_flat = KmhOf(FlatLength(against_him));
  }

  void ReadHimself(Kick& kick) const {
    kick.skill = Call<float>(s_, pes_fn_14071D770, view_.Address(), 1);
    kick.gauge = he_.gauge, kick.sprint = he_.sprint;
    kick.plays_first_time_well = view_.Has(kick.is_shot ? Skill::kFirstTimeShot : Skill::kOneTouchPass);
    kick.clears_acrobatically = kick.style == Style::kClearance && view_.Has(Skill::kAcrobaticClear);
    kick.strikes_acrobatically = kick.is_open_play && view_.Has(Skill::kAcrobaticFinishing);
    kick.facing = he_.facing_at_clip, kick.facing_at_start = he_.facing_at_start, kick.swings = Swings(he_);
    kick.aimed_bearing = he_.aimed_bearing, kick.wanted_bearing = he_.wanted_bearing;
    kick.running = he_.speed, kick.running_forward = Call<float>(s_, pes_fn_1406EA110, view_.Address() + kKickerRunning, 1);
    kick.moving = KmhOf(Length(he_.velocity_at_clip)), kick.moving_flat = KmhOf(FlatLength(he_.velocity_at_clip));
  }

  int StrongerThan(uint32_t opponent) const { return view_.Points(Ability::kPhysicalContact) - PointsOf(s_, opponent, Ability::kPhysicalContact); }

  void ReadOpponents(Kick& kick) const {
    if (!kick.is_open_play) return;
    kick.hampered = Call<float>(s_, pes_fn_140723320, view_.Address());
    if (IsHeader(kick.part)) return ReadPush(kick);
    const uint32_t nearest = Call<uint32_t>(s_, pes_fn_1406EA340, view_.Address(), 0, 0.0f, 0.0f, kFullTurn);
    if (!IsPlayer(nearest)) return;
    const PlayerInfo& he = InfoOf(s_, nearest);
    kick.near = Opponent{.distance = view_.Near().DistanceOf(nearest),
                         .stronger_by = StrongerThan(nearest),
                         .is_in_a_duel = he.action == kJostle,
                         .frames_since_duel = he.unknown_2C,
                         .frames_per_second = StepsPerSecondWhole()};
  }

  void ReadPush(Kick& kick) const {
    const uint64_t motion = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), int(he_.number));
    const uint32_t ago = At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchFrame) - At<uint32_t>(motion + kMotionPushedAt);
    const uint32_t by = At<uint32_t>(motion + kMotionPushedBy);
    if (ago < he_.action_frames && IsPlayer(by) && At<float>(motion + kMotionPush) > kPes.pressure.bump) kick.bumped_stronger_by = StrongerThan(by);
  }

  PesState& s_;
  KickerView view_;
  const Kicker& he_;
  const Vec3 velocity_;
};

// (kicker, bearing, elevation, speed, miskick, velocity, share, control); PES leaves the last three as its caller set them, to Failure's own, where
// nothing happens
void Answer(PesState& s) {
  const auto on_stack = [&](int nth) { return At<uint64_t>(s.gpr[RSP] + 8 * nth); };
  const uint64_t bearing = s.gpr[RDX], elevation = s.gpr[R8], speed = s.gpr[R9];
  const uint64_t miskick = on_stack(5), velocity = on_stack(6), share = on_stack(7), control = on_stack(8);
  const Drawn drawn = DrawErrors(s, s.gpr[RCX], At<const Vec3>(velocity));
  At<Error>(bearing) = drawn.errors.bearing, At<Error>(elevation) = drawn.errors.elevation, At<Error>(speed) = drawn.errors.speed;
  At<Miskick>(miskick) = drawn.failure.miskick, At<float>(share) = drawn.failure.share, At<float>(control) = drawn.failure.control;
}

}  // namespace

Drawn DrawErrors(PesState& s, uint64_t kicker, const Vec3& velocity) {
  Kick kick = Reading(s, kicker, velocity).Read();
  if (AsksForHardest(kick)) {
    float least = 30;
    kick.hardest = 120;
    Call(s, pes_fn_14071ECF0, kicker, AddressOf(least), AddressOf(kick.hardest));
  }
  const Errors errors = ErrorsOf(kick);
  return {errors, FailureOf(kick, At<Kicker>(kicker).dice)};
}

}  // namespace pes::kick_error

#define ON_STACK(nth) pes::At<uint64_t>(s.gpr[4] + 8 * nth)
PES_REPLACE(14083CC30, pes::kick_error::Answer, {s.gpr[2], 12}, {s.gpr[8], 12}, {s.gpr[9], 12}, {ON_STACK(5), 4}, {ON_STACK(7), 4}, {ON_STACK(8), 4},
            {s.gpr[1] + offsetof(pes::kick::Kicker, dice), sizeof(pes::Dice)}, {s.gpr[1] + offsetof(pes::kick::Kicker, flags), 4},
            {s.gpr[4] + 8 * 6, 8, true})
