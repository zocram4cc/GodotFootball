// The drift of a man's place with the ball out wide (0x14062C5A0), read from and written to PES's memory. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A48A30) X(140A48A10) X(140A489F0) X(140A92D40) X(14043A0A0) X(141E5D4C0) X(140A92950) X(140A8F7C0) X(14062D790)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::wide_drift::kNumbers;
using pes::shape::AddressOf;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kFrameBytes = 0x118, kContextMatchAi = 0x0, kContextRegistry = 0x8, kContextSide = 0x10;
constexpr uint64_t kPlanSlot = 0x0, kPlanAnchor = 0x4, kPlanPlaces = 0x1C, kPlanOn = 0x36;
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C, kBodyPlace = 0x55C, kTeamForward = 0x254;
constexpr uint64_t kTeamManNotes = 0x87D0, kTeamNoteMarks = 0x87D4, kTeamNoted = 0x8768, kNotedBytes = 20;
constexpr uint64_t kHeldPoint = 0x12B0, kPitch = 0x2AA8, kPitchHalfLength = 0x18;
constexpr uint64_t kObjectLength = 0x14, kObjectToward = 0x2C, kObjectTowardOther = 0x30, kObjectLeast = 0x88;

class Drift {
 public:
  Drift(PesState& s, uint64_t context, uint64_t plan, int32_t which) : s_(s), context_(context), plan_(plan), which_(which) {}

  void Move() {
    const uint32_t side = At<uint32_t>(context_ + kContextSide);
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side);
    const int64_t slot = At<int32_t>(plan_ + kPlanSlot);
    const uint32_t player = side * kTeamSize + uint32_t(slot);
    if (At<uint8_t>(plan_ + kPlanOn) == 0) return;
    const uint8_t mark = At<uint8_t>(team + kTeamNoteMarks + 8 * slot);
    if (mark != 0) {
      const int64_t note = At<int32_t>(team + kTeamManNotes + 8 * slot);
      if (int32_t(mark) != int32_t(At<uint8_t>(team + kTeamNoted + kNotedBytes * note)) - 1) return;
    }

    const Vec3 anchor = At<Vec3>(plan_ + kPlanAnchor);
    const float way = float(int8_t(At<uint8_t>(team + kTeamForward)));
    const Vec3 start{anchor.x * way, anchor.y * way, anchor.z * way};
    const float flank = 0.0f > start.z ? -1.0f : 1.0f;
    if (which_ == (0.0f > start.z ? 0 : 1)) return;

    const uint64_t ball = At<uint64_t>(At<uint64_t>(context_ + kContextMatchAi) + kAnalysisOfMatchAi) + kAnalysisBall;
    const float ball_wide = pes::wide_drift::BallWide(std::fabs(At<float>(ball + 8)));
    if (0.0f >= ball_wide) return;
    const uint64_t body = Ask<uint64_t>(pes_fn_140A48A10, Main(), player);
    const uint64_t held = Ask<uint64_t>(pes_fn_140A489F0, Main(), player) + kHeldPoint;
    const float held_x = At<float>(held), held_z = At<float>(held + 8);
    const float dx = At<float>(body + kBodyPlace) - held_x, dz = At<float>(body + kBodyPlace + 8) - held_z;
    const float near_point = pes::wide_drift::NearHeldPoint(std::sqrt(dz * dz + dx * dx));
    if (0.0f >= near_point) return;

    const float ball_z = way * At<float>(ball + 8), ball_x = way * At<float>(ball);
    float point_off = Ask<float>(pes_fn_14043A0A0, kNumbers.across_deg, Bearing(ball_x, ball_z, held_x * way, held_z * way));
    const float man_z = way * At<float>(body + kBodyPlace + 8), again_z = way * At<float>(ball + 8);
    const float man_x = way * At<float>(body + kBodyPlace), again_x = way * At<float>(ball);
    const float man_off = std::fabs(Ask<float>(pes_fn_14043A0A0, kNumbers.across_deg, Bearing(again_x, again_z, man_x, man_z)));
    const float man_weight = pes::wide_drift::ManAngle(man_off);
    if (which_ == 0) {
      if (point_off > 0.0f) point_off = 0.0f;
    } else if (which_ == 1) {
      point_off = 0.0f > point_off ? 0.0f : point_off;
    }

    const uint64_t object = Ask<uint64_t>(pes_fn_141E5D4C0, At<uint64_t>(context_ + kContextRegistry), kNumbers.registry_object);
    const uint64_t place = plan_ + kPlanPlaces + sizeof(Vec3) * which_;
    const float place_x = At<float>(place), place_z = At<float>(place + 8);
    float length = std::sqrt((start.z - place_z) * (start.z - place_z) + (start.x - place_x) * (start.x - place_x));
    const float direction = Bearing(start.x, start.z, place_x, place_z);
    const float weight = pes::wide_drift::PlaceAngle(std::fabs(point_off)) * man_weight;

    float turned;
    if (weight >= 0.5f) {
      float share = 0.0f;
      if (0.5f < weight) share = weight >= 1.0f ? 1.0f : (weight - 0.5f) + (weight - 0.5f);
      const float toward = flank > 0.0f ? kNumbers.toward_deg : kNumbers.toward_other_deg;
      const float step = std::fabs(Ask<float>(pes_fn_14043A0A0, toward, direction)) * near_point * share * ball_wide;
      turned = Ask<float>(pes_fn_140A92950, direction, toward, step);
      length -= share * At<float>(object + kObjectLength);
    } else {
      // A weight that is not a number goes through the sum, as PES's jumps take it.
      float share = 0.0f >= weight ? 1.0f : (weight - 0.5f) * -2.0f;
      const float own_x = way * At<float>(ball);
      const float half_length = At<float>(At<uint64_t>(Main() + kPitch) + kPitchHalfLength);
      const float from = kNumbers.by_goal_line_m - half_length, goal_line = -half_length;
      float fade = 1.0f;
      if (!(goal_line >= own_x)) fade = !(own_x >= from) ? (own_x - from) / (goal_line - from) : 0.0f;
      share -= fade;
      if (0.0f >= share) return;
      const float toward = At<float>(object + (flank > 0.0f ? kObjectToward : kObjectTowardOther));
      const float step = std::fabs(Ask<float>(pes_fn_14043A0A0, toward, direction)) * near_point * share * ball_wide;
      turned = Ask<float>(pes_fn_140A92950, direction, toward, step);
      length -= share * At<float>(object + kObjectLength);
    }

    const float least = At<float>(object + kObjectLeast);
    length = least > length ? least : length;
    Vec3 end = start;
    if (!(0.0f <= turned)) turned += 360.0f;
    else if (turned >= 360.0f) turned -= 360.0f;
    Ask(pes_fn_140A8F7C0, AddressOf(end), AddressOf(turned), length);
    const float limit = Ask<float>(pes_fn_14062D790, context_, plan_);
    if (limit > end.x) end.x = limit;
    At<Vec3>(place) = end;
  }

 private:
  // The direction from (x, z) to (to_x, to_z), 0 to 360.
  float Bearing(float x, float z, float to_x, float to_z) {
    if (to_z == z && to_x == x) return 0.0f;
    float angle = Ask<float>(pes_fn_140A92D40, to_x - x, to_z - z);
    if (0.0f > angle) angle += 6.2831854820251465f;
    return angle * 57.2957763671875f;
  }
  template <typename R = void, typename... A>
  R Ask(void (*f)(PesState&), A... a) {
    return CallFromPesFrame<R>(s_, f, a...);
  }

  PesState& s_;
  const uint64_t context_, plan_;
  const int32_t which_;
};

// (what the manager handed out, the man's plan, which of its three places) -> the place drifted
void DriftWithTheBallWide(PesState& s) {
  const uint64_t context = s.gpr[RCX], plan = s.gpr[RDX];
  const int32_t which = int32_t(s.gpr[R8]);
  s.gpr[RSP] -= kFrameBytes;
  Drift(s, context, plan, which).Move();
  s.gpr[RSP] += kFrameBytes;
}

}  // namespace

PES_REPLACE(14062C5A0, DriftWithTheBallWide, {s.gpr[RDX] + kPlanPlaces, 3 * sizeof(Vec3)})
