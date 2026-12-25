// Where PES spoils a first touch: reads what error.hpp asks for out of PES's match.
#include "../angles.hpp"
#include "../pes_replace.hpp"
#include "../trap_memory.hpp"
#include "error.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                               \
  X(140A489D0) /* (match, side) -> its team */ X(140A3AF90) /* (team, player) -> his data */ X(14085F4E0) /* (body) -> with the weak foot */ \
  X(140A3E190) /* (events, how far back) -> the event */ X(1406B0ED0) /* -> the motions */                                              \
  X(1406B1C70) /* (motions, number, mirrored, which) -> how far he turns in it */
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::trap;
using namespace pes::trap_error;
using pes::At;
using pes::Call;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFifthArgument = 0x28;

constexpr uint64_t kDataAbilities = 0x30, kDataBallControl = 0x20;  // of a man's data
constexpr uint64_t kTeamsEvents = 0xE0, kEventTick = 0x10;

float ControlOfHim(PesState& s, const Body& body) {
  constexpr int kTeamSize = 11, kPlayers = 22;
  const int side = body.number >= kTeamSize && body.number < kPlayers;
  const uint64_t data = Call<uint64_t>(s, pes_fn_140A3AF90, Call<uint64_t>(s, pes_fn_140A489D0, Main(), side), int(body.number));
  const Constants& constants = ConstantsOf(s);
  const Skill skill{
      .ball_control_now = AbilityOf(s, body, kBallControl),
      .ball_control_by_data = At<uint8_t>(data + kDataAbilities + kDataBallControl),
      .with_weak_foot = Call<bool>(s, pes_fn_14085F4E0, AddressOf(body)),
      .weak_foot_accuracy = AbilityOf(s, body, kWeakFootAccuracy),
  };
  return ControlOf(skill, {.weak_foot_costs = constants.weak_foot_costs, .rate = constants.control_rate});
}

Moment MomentOf(PesState& s, const Body& body, const pes::trap::Ball& ball, const Plan& plan) {
  constexpr int kMotion3438 = 3438;
  const uint64_t last_event = Call<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(body.teams + kTeamsEvents), 0);
  const float ticks = TicksPerSecond(s);
  const Vec3 &at = body.position, &before = body.position_before;
  return {
      .control = ControlOfHim(s, body),
      .ticks_per_second = ticks,
      .ball = {.comes = ball.MovementAtTheTouch(),
               .height = ball.HeightAtTheTouch(),
               .from_where_he_looks = pes::AngleBetween(body.facing, ball.heading)},
      .seconds_since_last_touch = float(Now() - At<uint32_t>(last_event + kEventTick)) / ticks,
      .his_movement = {at.x - before.x, at.y - before.y, at.z - before.z},
      .his_steady_movement = body.steady_movement,
      .facing_at_start = body.facing_at_start,
      .plays_it_to = body.plays_it_to,
      .has_sombrero = HasSkill(s, body, kSombrero),
      .motion = {.lifts_the_ball = plan.LiftsTheBall(),
                 .errs_evenly = plan.unknown_0C || plan.sends_the_ball_up,
                 .is_3438 = MotionOf(s, plan) == kMotion3438,
                 .turns = Call<float>(s, pes_fn_1406B1C70, Call<uint64_t>(s, pes_fn_1406B0ED0), uint32_t(body.motion), body.motion_is_mirrored, 0)},
  };
}

// (action, ball, plan, how it leaves him, its spin)
void SpoilHisTouch(PesState& s) {
  Body& body = *At<Action>(s.gpr[RCX]).body;
  Vec3 &way = At<Vec3>(s.gpr[R9]), &spin = At<Vec3>(At<uint64_t>(s.gpr[RSP] + kFifthArgument));
  const Moment moment = MomentOf(s, body, At<pes::trap::Ball>(s.gpr[RDX]), At<Plan>(s.gpr[R8]));
  Leaves ball{way, spin};
  Spoil(ball, moment, body.dice);
  way = ball.way, spin = ball.spin;
}

}  // namespace

PES_REPLACE(1408614C0, SpoilHisTouch, {s.gpr[R9], sizeof(Vec3)}, {At<uint64_t>(s.gpr[RSP] + kFifthArgument), sizeof(Vec3)},
            {AddressOf(At<Action>(s.gpr[RCX]).body->dice), sizeof(pes::Dice)})
