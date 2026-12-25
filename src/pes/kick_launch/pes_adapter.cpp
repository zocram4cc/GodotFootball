// Where PES lets the ball go: reads what launch.hpp asks for out of PES's match and writes the ball it leaves. Everything here knows PES's calling
// convention and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-kick-launch.md, pes-re-kick-kinds.md.
#include "../angles.hpp"
#include "../kick_error/pes_errors.hpp"
#include "../kick_memory.hpp"
#include "../pes_replace.hpp"
#include "launch.hpp"

void pes_fn_14071D770(PesState& s);  // (kicker, whether the time he took counts) -> his skill at this kick
void pes_fn_14071ECF0(PesState& s);  // (kicker, least, most): the speeds he can hit it with, km/h
void pes_fn_1406EA110(PesState& s);  // (kicker's running, 1) -> km/h
void pes_fn_1406EA340(PesState& s);  // (kicker, the fallen too, from metres, from degrees, to degrees) -> his nearest opponent
void pes_fn_1406B0ED0(PesState& s);  // () -> PES's table of clips
void pes_fn_1406B0250(PesState& s);  // (table, clip, mirrored) -> how often the foot touches the ball in it
void pes_fn_1406B00D0(PesState& s);  // (table, clip, mirrored, nth touch, by its bone) -> how far the clip has turned him then
void pes_fn_1406E8CC0(PesState& s);  // (kicker, place, clip, mirrored, nth touch, by its bone): where the ball lies then, from his feet
void pes_fn_1406E72A0(PesState& s);  // (kicker's motion, place, clip, mirrored): where the clip takes him
void pes_fn_1406DE990(PesState& s);  // (row of the table of motions, degrees) -> the column with the nearest direction
void pes_fn_14071E570(PesState& s);  // (kicker, row, column, mirrored) -> clip
void pes_fn_1406F0F70(PesState& s);  // (kicker, clip, from, mirrored, rate, blended over, 0): he plays another clip
void pes_fn_1406EF320(PesState& s);  // (kicker's motion, clip)
void pes_fn_1406D9010(PesState& s);  // (kicker's actions, action) -> its object
void pes_fn_140874860(PesState& s);  // (ball state, 0, ball, position, velocity, spin, 1): a ball just struck
void pes_fn_140874820(PesState& s);  // () -> constant::Ball
void pes_fn_140876360(PesState& s);  // ball_flight's step
void pes_fn_140A4C350(PesState& s);  // (controllers, player, message, to his whole side)

namespace pes::kick_launch {
namespace {

using namespace kick;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kKickerMotion = 0xAB8, kKickerRunning = 0xAC0, kKickerActions = 0xC40;
constexpr uint64_t kSpinUnit = 0x14349F780;       // float: ball_flight::kSpinUnit_radPerS
constexpr uint64_t kMainMatch = 0x270, kMatchMode = 0x116C, kMainControllers = 0x180;
constexpr int kModeToldOfErrors = 1;              // INF
constexpr int kStrayedMessage = 25;               // INF
constexpr int8_t kJostle = 72;

// What PES notes of a kick.
struct KickRecord {
  uint8_t unknown_00[0x39];
  uint8_t contact;            // kOffCentre: the ball is struck by the rules of kick_contact
  uint8_t unknown_3A[0x110 - 0x3A];
  float bearing_error, elevation_error;  // degrees,
  float speed_error;          //   metres a step: struck, against meant
  float off_centre;           // how far from its middle the ball was hit, in radii
};
static_assert(offsetof(KickRecord, contact) == 0x39 && offsetof(KickRecord, bearing_error) == 0x110 && offsetof(KickRecord, off_centre) == 0x11C);
constexpr uint8_t kOffCentre = 3;

// Where the ball would have gone without any error, step by step.
constexpr uint64_t kWayMeant = 0x1436F2720;
using WayMeant = Vec3[ball_flight::kTrackSteps];

class Launch {
 public:
  Launch(PesState& s, uint64_t kicker, KickRecord& record, const Vec3& velocity, const Vec3& spin, const Vec3& target)
      : s_(s), view_(s, kicker), he_(At<Kicker>(kicker)), record_(record), ball_(TheBall()), kick_(Read(velocity, spin, target)) {}

  Movement Go() {
    const Drawn drawn = DrawCourse(kick_, he_.dice);
    if (LosesBalance(ReadFooting(drawn.miskick))) Stagger();

    const Course& course = drawn.course;
    Movement struck = {WayOf(course.bearing, course.elevation, course.speed), kick_.spin};
    if (drawn.miskick != Miskick::kBallTooFast && StaysLow()) struck.velocity.y = std::min(struck.velocity.y, StepOf(kPes.passes_rise_most));
    if (drawn.miskick != Miskick::kNone) record_.contact = kOffCentre;
    float off_centre = 0;
    if (Touches() <= 1 && record_.contact == kOffCentre) {
      const Struck hit = HitOffCentre(drawn);
      struck = hit.ball, off_centre = hit.off_centre;
    }
    Note(struck.velocity, off_centre);
    RememberWayMeant();
    return struck;
  }

 private:
  // --- Before the kick

  Kick Read(const Vec3& velocity, const Vec3& spin, const Vec3& target) const {
    const kick_error::Drawn error = kick_error::DrawErrors(s_, view_.Address(), velocity);
    const Vec3 movement = MovementOf(ball_, 1);
    const Technique& technique = TechniqueOf(view_.Chosen().kind);
    return {.chosen = view_.Chosen(),
            .part = technique.part,
            .swing = technique.swing,
            .style = he_.style,
            .is_shot = he_.action == Action::kShot,
            .is_manual = bool(he_.orders & kManual),
            .is_aimed_by_user = bool(he_.orders & kAimed),
            .chips_well = view_.Has(Skill::kChipShotControl),
            .gauge = he_.gauge,
            .running_at_clip = KmhOf(FlatLength(he_.velocity_at_clip)),
            .velocity = velocity,
            .spin = spin,
            .meant = CourseOf(velocity),
            .target = target,
            .half_goal = FieldAt(kFieldHalfGoal),
            .ball = ball_.track.sample[0].position,
            .ball_speed = FlatLength(MovementOf(ball_, 2)),
            .ball_hop = kick_contact::HopOf(StepsPerSecond() * movement.y, ball_.track.sample[1].position.y),
            .corner_ball_slow = StepOf(kPes.corner.ball_fast.from),
            .corner_ball_fast = StepOf(kPes.corner.ball_fast.to),
            .errors = error.errors,
            .failure = error.failure};
  }

  uint64_t Motion() const { return view_.Address() + kKickerMotion; }
  uint64_t Clips() const { return Call<uint64_t>(s_, pes_fn_1406B0ED0); }
  int Touches() const { return Call<int32_t>(s_, pes_fn_1406B0250, Clips(), int(he_.clip), 0); }
  float ClipTurns() const { return Call<float>(s_, pes_fn_1406B00D0, Clips(), int(he_.clip), 0, 0, 0); }

  // --- His balance

  bool IsJostledBy(uint32_t opponent) const {
    return IsPlayer(opponent) && InfoOf(s_, opponent).action == kJostle &&
           view_.Near().others[SideOf(int(opponent))][view_.Near().place[opponent]].squared_distance < kPes.stagger.pushed_within;
  }
  uint32_t NearestOpponent() const { return Call<uint32_t>(s_, pes_fn_1406EA340, view_.Address(), 1, 0.0f, 0.0f, kFullTurn); }

  bool IsPushed() const {
    if (!IsJostledKick(kick_.chosen.kind)) return false;
    const uint32_t nearest = NearestOpponent();
    return IsJostledBy(nearest) && PointsOf(s_, nearest, Ability::kPhysicalContact) > view_.Points(Ability::kPhysicalContact);
  }

  bool ActionMayStagger() const {
    constexpr uint64_t kMayTurnInto = 0x70;  // of the action's virtual functions: (action, kicker, what)
    constexpr int kStagger = 16;             // INF
    const uint64_t action = Call<uint64_t>(s_, pes_fn_1406D9010, view_.Address() + kKickerActions, int(he_.action));
    return Call<bool>(s_, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(action) + kMayTurnInto)).fn, action, view_.Address(), kStagger);
  }

  Footing ReadFooting(Miskick miskick) const {
    return {.chosen = kick_.chosen,
            .swing = kick_.swing,
            .miskick = miskick,
            .is_pushed = IsPushed(),
            .may_stagger = ActionMayStagger() && !(he_.flags & kLate),
            .clip_turns = Signed(Wrapped(0) - Wrapped(ClipTurns()))};
  }

  // Where he would have gone from the place of the ball, seen from how the clip has turned him.
  float FallsTowards() const {
    Vec3 ball, he;
    Call(s_, pes_fn_1406E8CC0, view_.Address(), AddressOf(ball), int(he_.clip), 0, 0, 0);
    Call(s_, pes_fn_1406E72A0, Motion(), AddressOf(he), int(he_.clip), 0);
    return Signed(BearingOf(TurnedAboutUpright(he - ball, Wrapped(ClipTurns() * -1))));
  }
  float RunsForward() const {
    const Vec3 next = he_.position + (he_.position - he_.position_before);
    return KmhOf(TurnedAboutUpright(next - he_.position, Wrapped(Wrapped(he_.facing) * -1)).z);
  }

  int StaggerRow() const {
    constexpr int kStagger = 0x8CE, kStaggerDown = 0x8D0;  // of PES's table of motions; the row after each is for a man on the run
    const auto& by = kPes.stagger;
    const float runs = RunsForward();
    const int on_the_run = by.on_the_run_from <= runs;
    if (runs > by.fast_from && IsStretchedKind(kick_.chosen.kind)) return kStaggerDown + on_the_run;
    constexpr int kMiddleInsideJostled = 55;
    if (kick_.chosen.kind == kMiddleInsideJostled && IsJostledBy(NearestOpponent())) return kStaggerDown + on_the_run;
    return kStagger + on_the_run;
  }

  // He plays a clip of losing his balance from here on.
  void Stagger() {
    constexpr uint16_t kLateBackwards = 0x936, kNoStaggerAfter = 0x9E9;  // clips kick_long_3_0_infront_y0_135_late, kick_mid_3_0_instep_y0_090_far
    constexpr int kColumnAfterLateBackwards = 4, kPlainStagger = 0x70F;   // the second: clip kick_long_0_0_y0_stagger_l_000
    const float towards = FallsTowards();
    const int row = StaggerRow();
    const int column = he_.clip == kLateBackwards ? kColumnAfterLateBackwards : Call<int32_t>(s_, pes_fn_1406DE990, row, towards);
    const int clip = Call<int32_t>(s_, pes_fn_14071E570, view_.Address(), row, column, int(he_.with_left));
    if (clip == 0 || clip == kPlainStagger || he_.clip == kNoStaggerAfter) return;
    Call(s_, pes_fn_1406F0F70, view_.Address(), clip, 0.0f, int(he_.with_left), 1.0f, 0.4f, 0);
    Call(s_, pes_fn_1406EF320, Motion(), clip & 0xFFFF);
    he_.style_before = he_.style, he_.style = Style::kStaggers;
  }

  // --- The kick

  bool StaysLow() const {
    if (!IsOpenPlayKick(he_.action)) return false;
    const Style style = he_.style;
    return style == Style::kGroundPass || style == Style::kGroundPass2 || style == Style::kThroughPass || style == Style::kLowPass || style == Style::kShot14;
  }

  Struck HitOffCentre(const Drawn& drawn) {
    const Vec3 movement = MovementOf(ball_, 1);
    const kick_contact::Miss most = kick_contact::MostOffCentre({.on_the_run = kick_.chosen.on_the_run != 0,
                                                   .running = Call<float>(s_, pes_fn_1406EA110, view_.Address() + kKickerRunning, 1),
                                                   .swing = kick_.swing,
                                                   .part = kick_.part,
                                                   .direction = kick_.chosen.direction,
                                                   .height_band = kick_.chosen.height_band,
                                                   .ball_hop = kick_.ball_hop,
                                                   .ball_speed = KmhOf(kick_.ball_speed)});
    const float skill = Call<float>(s_, pes_fn_14071D770, view_.Address(), 1);
    const Stray stray = DrawStray(kick_, drawn, most, skill, he_.dice);
    SpeedRange possible = {0, 150};
    Call(s_, pes_fn_14071ECF0, view_.Address(), AddressOf(possible.least), AddressOf(possible.most));
    const Incoming incoming = {.movement = movement,
                               .velocity = ball_.velocity,
                               .spin = ball_.track.sample[1].spin * At<float>(kSpinUnit),
                               .facing = he_.facing_at_clip,
                               .steps_per_second = StepsPerSecond()};
    return StrikeBall(kick_, stray, incoming, possible);
  }

  // --- After it

  void Note(const Vec3& velocity, float off_centre) {
    const Course struck = CourseOf(velocity);
    record_.speed_error = struck.speed - kick_.meant.speed;
    record_.elevation_error = struck.elevation - kick_.meant.elevation;
    record_.bearing_error = Signed(struck.bearing - kick_.meant.bearing);
    record_.off_centre = off_centre;

    if (At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchMode) != kModeToldOfErrors) return;
    const auto& by = kPes.told;
    const float hard = Rise(KmhOf(struck.speed), by.hard);
    if (std::abs(record_.elevation_error) > by.elevation || std::abs(record_.bearing_error) > by.bearing - (hard + hard) ||
        std::abs(KmhOf(record_.speed_error)) > by.speed)
      Call(s_, pes_fn_140A4C350, At<uint64_t>(Main() + kMainControllers), int(he_.number), kStrayedMessage, 0);
  }

  void RememberWayMeant() {
    constexpr uint64_t kBallConstantsAt = 8;  // behind its vtable
    const Vec3 velocity = kick_.velocity * StepsPerSecond();
    ball_flight::BallState ball;
    Call(s_, pes_fn_140874860, AddressOf(ball), 0, AddressOf(ball_), AddressOf(ball_.track.sample[1]), AddressOf(velocity), AddressOf(kick_.spin), 1);
    const uint64_t constants = Call<uint64_t>(s_, pes_fn_140874820);
    const float step_s = 1 / StepsPerSecond();
    bool is_first = true;
    for (Vec3& place : At<WayMeant>(kWayMeant)) {
      Call(s_, pes_fn_140876360, step_s, 0, 0, AddressOf(ball), constants ? constants + kBallConstantsAt : 0, int(is_first));
      place = ball.position, is_first = false;
    }
  }

  PesState& s_;
  KickerView view_;
  Kicker& he_;
  KickRecord& record_;
  const Ball& ball_;
  const Kick kick_;
};

// (kicker, record, velocity, spin, target)
void Answer(PesState& s) {
  constexpr int kTarget = 5;
  Vec3 &velocity = At<Vec3>(s.gpr[R8]), &spin = At<Vec3>(s.gpr[R9]);
  const Vec3& target = At<const Vec3>(At<uint64_t>(s.gpr[RSP] + 8 * kTarget));
  const Movement ball = Launch(s, s.gpr[RCX], At<KickRecord>(s.gpr[RDX]), velocity, spin, target).Go();
  velocity = ball.velocity, spin = ball.spin;
}

}  // namespace
}  // namespace pes::kick_launch

PES_REPLACE(1408397A0, pes::kick_launch::Answer, {s.gpr[8], 12}, {s.gpr[9], 12}, {s.gpr[2] + 0x39, 1}, {s.gpr[2] + 0x110, 16}, {0x1436F2720, 3000},
            {s.gpr[1], 0x3B90})
