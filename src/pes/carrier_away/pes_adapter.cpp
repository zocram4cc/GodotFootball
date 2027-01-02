// Between PES's match and numbers.hpp: 0x140696E70.
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A6C6D0) X(140A92D40) X(14043A0A0) X(140A58320) X(140A53DA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::carrier_away;
using pes::At;
using pes::CallFromPesFrame;

constexpr uint64_t kFrame = 0x88;  // PES's own stack below the return address: one push and 0x80
constexpr uint64_t kPlace = 0x55C, kTeamHeadingNow = 0x250;

template <typename Result = void, typename... Arguments>
Result Ask(PesState& s, void (*function)(PesState&), Arguments... arguments) {
  return CallFromPesFrame<Result>(s, function, arguments...);
}

const Vec3& Course(PesState& s, uint64_t motion, Vec3& out) {
  const float slowest = kPes.slowest_mps / Ask<float>(s, pes_fn_141E532D0);
  return At<Vec3>(Ask<uint64_t>(s, pes_fn_140A6C6D0, motion, AddressOf(out), slowest));
}

bool IsGettingAway(PesState& s, uint64_t teams, int32_t me) {
  const uint32_t holder = Ask<uint32_t>(s, pes_fn_140A627E0, teams, 0);
  if (holder >= kPlayers) return false;
  const int side = me >= 11 && me < 22;
  const float heading = At<float>(Ask<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamHeadingNow);
  const uint64_t motion = Ask<uint64_t>(s, pes_fn_140A48A10, Main(), holder);
  Vec3 out{};
  const Vec3& course = Course(s, motion, out);
  float bearing = 0;
  if (!(course.z == 0 && course.x == 0)) {
    bearing = Ask<float>(s, pes_fn_140A92D40, course.x, course.z);
    if (0 > bearing) bearing += 6.2831855f;
    bearing *= 57.295776f;
  }
  if (std::abs(Ask<float>(s, pes_fn_14043A0A0, heading, bearing)) > kPes.along_our_way) return false;
  if (Ask<int32_t>(s, pes_fn_140A58320, Ask<uint64_t>(s, pes_fn_140A489F0, Main(), holder)) <= kPes.level_above) return false;
  const Vec3& now = Course(s, motion, out);
  const float speed = std::sqrt(now.z * now.z + now.x * now.x);
  const float least = kPes.run_metres / (Ask<float>(s, pes_fn_141E532D0) * kPes.seconds_per_hour);
  if (least > speed) return false;  // a speed that is not a number goes on, as in PES
  return !Ask<bool>(s, pes_fn_140A53DA0, teams, me, motion + kPlace, heading, kPes.behind_angle, kPes.behind_length, 0.0f);
}

void AskGettingAway(PesState& s) {
  const uint64_t teams = s.gpr[1], stack = s.gpr[4];
  const int32_t me = int32_t(s.gpr[2]);
  s.gpr[4] = stack - kFrame;
  const bool is = IsGettingAway(s, teams, me);
  s.gpr[4] = stack;
  s.gpr[0] = is;
}

}  // namespace

PES_REPLACE_ANSWERS(140696E70, AskGettingAway, 1, {s.gpr[4] + 0x10, 0x10, true})
