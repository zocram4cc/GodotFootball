// Where PES asks how far a first touch goes and how long it binds a man: reads what target.hpp asks for out of PES's match.
#include "../bands.hpp"
#include "../pes_replace.hpp"
#include "../trap_memory.hpp"
#include "target.hpp"

// PES's functions these call. (motions, number, speed...) -> ticks
#define PES_FUNCTIONS(X)                                                                                        \
  X(1406B0ED0) /* -> the motions */ X(1406AF620) /* its length */ X(1406AF8E0) /* from when it may be left */   \
  X(1406B0250) /* how often he touches the ball in it */ X(1406B03D0) /* when he touches it the so many-th time */ \
  X(1406E6960) /* (body) -> how much of its motion is played */
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::trap;
using namespace pes::trap_target;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFifthArgument = 0x28;

Gait GaitBefore(int32_t moves) {  // INF: PES tells two ways of standing and two of running
  constexpr Gait kGaits[] = {Gait::kStands, Gait::kStands, Gait::kRuns, Gait::kRuns, Gait::kDashes};
  return moves >= 0 && moves < int(std::size(kGaits)) ? kGaits[moves] : Gait::kOther;
}
Gait GaitAfter(int32_t moves) { return moves >= 0 && moves <= int(Gait::kDashes) ? Gait(moves) : Gait::kOther; }

Tuning TuningOf(const Constants& c) {
  const auto stretch = [](const Constants::Stretch& s) { return Stretch{s.ratio, s.min, s.max}; };
  return {
      .ahead = {{c.ahead.idle_idle, c.ahead.idle_run, c.ahead.idle_dash},
                {c.ahead.run_idle, c.ahead.run_run, c.ahead.run_dash},
                {c.ahead.dash_idle, c.ahead.dash_run, c.ahead.dash_dash}},
      .ahead_for_a_kick = {c.ahead_for_a_kick.idle, c.ahead_for_a_kick.run, c.ahead_for_a_kick.dash},
      .dash = stretch(c.run_dash),
      .burst = stretch(c.burst),
      .by_speed = c.by_speed.use != 0,
      .by_speed_ahead = c.by_speed.speed_0,  // PES asks for the speed 0, always
      .by_speed_dash = c.by_speed.dash_of_run,
      .by_speed_burst = c.by_speed.burst,
  };
}

// (plan, the man's number, the gait ordered, a burst is ordered, a kick waits) -> metres
void AnswerAhead(PesState& s) {
  constexpr int kDash = 2, kCase14 = 14;
  const Plan& plan = At<Plan>(s.gpr[RCX]);
  Trap trap{
      .before = GaitBefore(plan.moves_before),
      .after = GaitAfter(plan.moves_after),
      .dash_is_ordered = int32_t(s.gpr[R8]) == kDash,
      .burst_is_ordered = uint8_t(s.gpr[R9]) != 0,
      .kick_waits = At<uint8_t>(s.gpr[RSP] + kFifthArgument) != 0,
      .is_case_14 = plan.unknown_6C == kCase14,
      .is_of_band_1 = plan.unknown_70 == 1,
  };
  trap.motion = MotionOf(s, plan);  // after the arguments: the call leaves other things in their registers
  s.set_x_f32(0, Ahead(trap, TuningOf(ConstantsOf(s))));
}

constexpr float kAsRecorded = 1;

int LengthOf(PesState& s, uint16_t motion) { return Call<int32_t>(s, pes_fn_1406AF620, Call<uint64_t>(s, pes_fn_1406B0ED0), uint32_t(motion), kAsRecorded); }

int ReleasedFrom(PesState& s, uint16_t motion) {
  constexpr int kFirstRelease = 0;
  return Call<int32_t>(s, pes_fn_1406AF8E0, Call<uint64_t>(s, pes_fn_1406B0ED0), uint32_t(motion), kAsRecorded, kFirstRelease);
}
std::optional<int> LastTouchIn(PesState& s, uint16_t motion) {
  const uint64_t motions = Call<uint64_t>(s, pes_fn_1406B0ED0);
  const int touches = Call<int32_t>(s, pes_fn_1406B0250, motions, uint32_t(motion), 0);
  if (touches < 1) return std::nullopt;
  return Call<int32_t>(s, pes_fn_1406B03D0, motions, uint32_t(motion), kAsRecorded, touches - 1, 0);
}

// (action) -> ticks
void AnswerTicksToTarget(PesState& s) {
  constexpr uint64_t kInterface = 0xAB8;
  const Body& body = *At<Action>(s.gpr[RCX]).body;
  Playing motion{.speed = body.motion_speed};
  if (motion.speed != 0) motion.length = LengthOf(s, body.motion), motion.played = Call<int32_t>(s, pes_fn_1406E6960, AddressOf(body) + kInterface);
  s.set_x_f32(0, TicksToTarget(motion, ConstantsOf(s).at_target_after, TicksPerSecond(s)));
}

// (action, body) -> the tick of the motion from which he is free
void AnswerFreeFrom(PesState& s) {
  const Body& body = At<Body>(s.gpr[RDX]);
  Release release{.from = ReleasedFrom(s, body.motion)};
  if (BindsHimToItsEnd(body.motion, release.from)) {
    s.gpr[RAX] = uint32_t(LengthOf(s, body.motion));
    return;
  }
  release.last_touch = LastTouchIn(s, body.motion);
  const auto& tied = ConstantsOf(s).tied;
  const Binding binding{
      .at_most_60ths = tied.frame_range,
      .limit_60ths = tied.frame_limit,
      .control = pes::Rise(float(AbilityOf(s, body, kBallControl)), {float(uint8_t(tied.ability_min)), float(uint8_t(tied.ability_max))}),
  };
  s.gpr[RAX] = uint32_t(FreeFrom(release, binding, TicksPerSecond(s)));
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(14084BBD0, AnswerAhead)
PES_REPLACE_ANSWERS_A_FLOAT(140862370, AnswerTicksToTarget)
PES_REPLACE_ANSWERS(140798390, AnswerFreeFrom, 4)
