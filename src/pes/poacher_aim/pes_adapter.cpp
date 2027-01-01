// 0x140591D70 (edx the man, r8 where he is, r9 where to, fifth the direction): a Fox in the Box in the box, whose way does not point into the goal
// mouth, is turned toward a post. rcx is not read. UNPROVEN: not built, not compared.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A489D0) X(140A64030) X(140A48A10) X(140A92D40) X(140439EF0) X(14043A0A0) X(140439E50) X(14043A020)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kMainPitch = 0x2AA8, kPitchGoalLine = 0x00, kPitchPost = 0x08, kPitchBox = 0x14,
                   kBodyPlace = 0x55C;
constexpr int kFoxInTheBox = 2;  // playing style
constexpr float kBoxSlack_m = 3.0f, kTurn_rad = 6.2831855f, kDegreesPerRadian = 57.295776f;
constexpr uint64_t kStack = 0xC8;

class Aim {
 public:
  explicit Aim(PesState& s) : s_(s) {}

  void Turn(uint32_t player, uint64_t from, uint64_t to, uint64_t direction) {
    const int side = player >= uint32_t(kTeamSize) && player < kPlayers;
    const uint64_t first = Run(pes_fn_140A48A30, Main(), side);
    const uint64_t sideObject = Run(pes_fn_140A489D0, Main(), side);
    if (!Run<bool>(pes_fn_140A64030, player, kFoxInTheBox, sideObject, first)) return;
    const uint64_t body = Run(pes_fn_140A48A10, Main(), player);
    const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
    const float box = At<float>(pitch + kPitchBox);
    if (std::fabs(At<float>(body + kBodyPlace + 8)) > box) return;
    const Vec3& target = At<Vec3>(to);
    if (std::fabs(target.z) > box + kBoxSlack_m) return;

    const uint64_t team = Run(pes_fn_140A48A30, Main(), side);
    const Vec3& start = At<Vec3>(from);
    const uint64_t field = At<uint64_t>(Main() + kMainPitch);
    const float post = At<float>(field + kPitchPost);
    const float goalLine = float(At<int8_t>(team + kTeamForward)) * At<float>(field + kPitchGoalLine);
    Vec3 near{goalLine, 0.0f, post}, far{goalLine, 0.0f, -post};
    const float one = Bearing(start, near), two = Bearing(start, far);
    const float way = Run<float>(pes_fn_140439EF0, from, to);
    const bool inTheMouth = one > two ? way >= two && one >= way : way >= one && two >= way;
    if (inTheMouth) return;

    const float offOne = std::fabs(Run<float>(pes_fn_14043A0A0, way, one));
    const float offTwo = std::fabs(Run<float>(pes_fn_14043A0A0, way, two));
    float out[4] = {};
    const uint64_t written = Run(pes_fn_140439E50, AddressOf(out), to, offTwo > offOne ? AddressOf(near) : AddressOf(far));
    const float angle = At<float>(written);

    const float heading = At<float>(Run(pes_fn_140A48A30, Main(), side) + kTeamHeading);
    // Going toward the middle, the new direction is taken only if it does not turn him farther off the heading than he is.
    if (std::fabs(start.z) > std::fabs(target.z)) {
      const float wrapped = 0.0f > heading ? heading + 360.0f : !(heading < 360.0f) ? heading - 360.0f : heading;
      float turn = angle - wrapped;
      if (std::fabs(turn) > 180.0f) turn -= (0.0f > turn ? -1.0f : 1.0f) * 360.0f;
      if (std::fabs(turn) > Run<float>(pes_fn_14043A020, heading, direction)) return;
    }
    At<float>(direction) = angle;
  }

 private:
  float Bearing(const Vec3& from, const Vec3& to) {
    if (to.z == from.z && to.x == from.x) return 0.0f;
    float angle = Run<float>(pes_fn_140A92D40, to.x - from.x, to.z - from.z);
    if (0.0f > angle) angle += kTurn_rad;
    return angle * kDegreesPerRadian;
  }
  template <typename Result = uint64_t, typename... Arguments>
  Result Run(void (*function)(PesState&), Arguments... arguments) {
    return pes::CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
};

void PoacherAim(PesState& s) {
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const uint64_t from = s.gpr[R8], to = s.gpr[R9], entry = s.gpr[RSP], direction = At<uint64_t>(entry + 0x28);
  s.gpr[RSP] = entry - kStack;
  Aim(s).Turn(player, from, to, direction);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(140591D70, PoacherAim, {pes::At<uint64_t>(s.gpr[RSP] + 0x28), 4})
