// Between PES's match and turn.hpp: 0x1405ABCC0.
#include <cmath>
#include <cstring>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"
#include "turn.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A63020) X(1404AB8E0) X(140A92D40) X(14043A0A0) X(14043A020) X(140A6E150) X(140A6E5E0) X(140A4C9A0) X(140A4C720) X(140A401C0) \
  X(140A580A0) X(1405A7FE0) X(14044E020) X(140A4E720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::mate_runs;
using pes::At;
using pes::CallFromPesFrame;

constexpr uint64_t kFrame = 0x148;  // PES's own stack below the return address: five pushes and 0x120
constexpr uint64_t kPlace = 0x55C, kTurn = 0x554, kTeamWay = 0x254, kTeamHeadingNow = 0x250, kTeamActions = 0xA2A0, kTeamRuns = 0xA2CC, kRunBytes = 52;
constexpr uint64_t kTeamMeasures = 0xC060, kMatchPlays = 0x1748, kThinkSince = 0x14A8, kClipKind = 1, kClipFlags = 8, kClipDirection = 0x124;

class MatesRun {
 public:
  MatesRun(PesState& s, uint64_t teams, uint32_t me, float mine, const Vec3& place, uint32_t& marked)
      : s_(s), teams_(teams), me_(me), mine_(mine), place_(place), marked_(marked), side_(me >= 11 && me < 22) {}

  bool IsOneOnHisWay() {
    if (kPes.asks_anyway_from > mine_ && !HasMyAction()) return false;
    const uint32_t carrier = Ask<uint32_t>(pes_fn_140A63020, teams_, side_);
    if (carrier >= kPlayers) return false;
    if (!CanCarrierPlayThere(carrier)) return false;

    const uint64_t team_now = Team();
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    const uint64_t analysis = At<uint64_t>(teams_ + kTeamsAnalysis);
    team_ = team_now;
    way_ = At<int8_t>(team_ + kTeamWay);
    ball_ = analysis + kAnalysisBall;
    my_place_ = Motion(me_) + kPlace;
    behind_counts_not_ = false;
    if (!Ask<bool>(pes_fn_140A4C9A0, teams_, me_, kPes.ball_before))
      behind_counts_not_ = !Ask<bool>(pes_fn_140A4C720, At<float>(ball_), At<float>(my_place_), uint8_t(way_), kPes.my_before);

    const uint32_t now = At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchFrame);
    for (int nth = 0; nth < 11; ++nth) {
      const uint32_t him = uint32_t(side_ * 11 + nth);
      if (him >= kPlayers || At<uint8_t>(match + side_ * 11 + nth + kMatchPlays) == 0 || him == me_) continue;
      if (At<int32_t>(team_ + kTeamActions + nth * 4) != kPes.run_action) continue;
      const uint64_t run = Ask<uint64_t>(pes_fn_140A401C0, team_ + kTeamRuns + nth * kRunBytes, 0);
      const uint32_t lasts = At<uint32_t>(run + 8) - At<uint32_t>(run + 4);
      if (lasts < uint32_t(Frames(kPes.run_seconds))) continue;
      if (Ask<uint8_t>(pes_fn_140A580A0, Think(him)) == kPes.kind_that_ends_it) return false;
      if ((At<uint8_t>(Clip(him) + kClipFlags) >> 3) & 1) continue;
      if (Ask<bool>(pes_fn_1405A7FE0, teams_, him, uint8_t(1))) continue;
      const int32_t since = int32_t(now - At<uint32_t>(Think(him) + kThinkSince));
      const int32_t ago = int32_t(std::abs(float(since)));
      if (ago < int32_t(Frames(kPes.since_seconds))) continue;
      if (Counts(him, lasts)) {
        marked_ |= 1u << (nth & 31);
        return true;
      }
    }
    return false;
  }

 private:
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Team() { return Ask<uint64_t>(pes_fn_140A48A30, Main(), side_); }
  uint64_t Motion(uint32_t player) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), player); }
  uint64_t Think(uint32_t player) { return Ask<uint64_t>(pes_fn_140A489F0, Main(), player); }
  uint64_t Clip(uint32_t player) { return Ask<uint64_t>(pes_fn_140A48910, Main(), player); }
  uint64_t Frames(float seconds) { return uint64_t(Ask<float>(pes_fn_141E532D0) * seconds + 0.5f); }

  bool HasMyAction() {
    const uint32_t nth = me_ < kPlayers ? me_ % 11 : 0;
    const uint64_t team = Team();
    return At<int32_t>(team + kTeamActions + nth * 4) == kPes.my_action;
  }

  // He faces the place, or the motion he is in can still send the ball there.
  bool CanCarrierPlayThere(uint32_t carrier) {
    const uint64_t his = Motion(carrier);
    const float facing = At<float>(his + kTurn);
    float motion = 0;
    Ask(pes_fn_1404AB8E0, his, AddressOf(motion));
    const Vec3& from = At<Vec3>(his + kPlace);
    float bearing = 0;
    if (place_.z != from.z || place_.x != from.x) {
      bearing = Ask<float>(pes_fn_140A92D40, place_.x - from.x, place_.z - from.z);
      if (0 > bearing) bearing += 6.2831855f;
      bearing *= 57.295776f;
    }
    if (!(std::abs(Ask<float>(pes_fn_14043A0A0, facing, bearing)) > kPes.carrier_faces)) return true;
    if (!(OffTheMotion(bearing, motion) > kPes.carrier_faces)) return true;
    const uint64_t clip = Clip(carrier);
    if (!Ask<bool>(pes_fn_140A6E150, int64_t(At<int8_t>(clip + kClipKind))) && !Ask<bool>(pes_fn_140A6E5E0, int64_t(At<int8_t>(clip + kClipKind)))) return false;
    return !(Ask<float>(pes_fn_14043A020, bearing, clip + kClipDirection) > kPes.carrier_motion_turn);
  }

  bool Counts(uint32_t him, uint32_t lasts) {
    const uint64_t his = Motion(him);
    if (behind_counts_not_) {
      const float way = float(way_);
      if (way * At<float>(his + kPlace) > way * At<float>(my_place_)) return false;
    }
    const float measure = Ask<float>(pes_fn_14044E020, team_ + kTeamMeasures, him);
    if (measure > kPes.far) return false;
    if (!(kPes.near > measure) && IsDeepAndBlocked(him, his, lasts)) return false;
    return !(measure > mine_);
  }

  // A middling man near the ball, central and starting a short run, with no room ahead of him, does not count.
  bool IsDeepAndBlocked(uint32_t him, uint64_t his, uint32_t lasts) {
    if (Ask<bool>(pes_fn_140A4C9A0, teams_, him, kPes.his_before)) return false;
    const Vec3& at = At<Vec3>(his + kPlace);
    if (std::abs(At<float>(his + kPlace + 8)) > kPes.wide) return false;
    const Vec3& ball = At<Vec3>(ball_);
    const float z = at.z - ball.z, x = at.x - ball.x;
    if (z * z + x * x > kPes.ball_near_squared) return false;
    if (!Ask<bool>(pes_fn_140A4C720, ball.x, at.x, uint8_t(way_), kPes.ahead_of_ball)) return false;
    if (lasts > uint32_t(Frames(kPes.long_run_seconds))) return false;
    const float heading = At<float>(Team() + kTeamHeadingNow);
    return !Ask<bool>(pes_fn_140A4E720, teams_, him, heading, kPes.lane_angle, kPes.lane_length, uint8_t(0), uint8_t(0), 0.0f);
  }

  PesState& s_;
  const uint64_t teams_;
  const uint32_t me_;
  const float mine_;
  const Vec3& place_;
  uint32_t& marked_;
  const int side_;
  uint64_t team_ = 0, ball_ = 0, my_place_ = 0;
  int8_t way_ = 0;  // along x, our attack
  bool behind_counts_not_ = false;
};

// (the teams, me, my measure, the place of the run, the mates found: a bit set)
void IsAMateOnHisWay(PesState& s) {
  const uint64_t teams = s.gpr[1], stack = s.gpr[4];
  const uint32_t me = uint32_t(s.gpr[2]);
  float mine;
  std::memcpy(&mine, &s.xmm[2][0], sizeof(mine));
  const Vec3& place = At<Vec3>(s.gpr[9]);
  uint32_t& marked = At<uint32_t>(At<uint64_t>(stack + 0x28));
  s.gpr[4] = stack - kFrame;
  const bool is = MatesRun(s, teams, me, mine, place, marked).IsOneOnHisWay();
  s.gpr[4] = stack;
  s.gpr[0] = is;
}

}  // namespace

PES_REPLACE_ANSWERS(1405ABCC0, IsAMateOnHisWay, 1, {At<uint64_t>(s.gpr[4] + 0x28), 4}, {s.gpr[4] + 8, 0x18, true})
