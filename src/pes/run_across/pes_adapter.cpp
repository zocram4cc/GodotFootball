// Between PES's match and side.hpp: 0x1405955E0.
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"
#include "side.hpp"

#define PES_FUNCTIONS(X) X(140A580A0) X(140A4C9A0) X(140A92D40) X(14043A0A0) X(140A4C720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::run_across;
using pes::At;
using pes::CallFromPesFrame;

constexpr uint64_t kFrame = 0xE8;  // PES's own stack below the return address: five pushes and 0xC0
constexpr uint64_t kPlace = 0x55C, kStep = 0x574, kTeamActions = 0xA2A0, kTeamHeadingNow = 0x250, kTeamWay = 0x254;
constexpr uint64_t kAnalysisBallAcross = 0x24834, kAnalysisNeighbours = 0x22E4C, kRankOfMan = 0xB2;

class WayAcross {
 public:
  WayAcross(PesState& s, uint64_t teams, int32_t me, const Vec3& place, const Vec3& other)
      : s_(s), teams_(teams), me_(me), place_(place), other_(other), side_(me >= 11 && me < 22) {}

  bool IsOpen() {
    if (!IsLookedAt()) return true;
    if (Ask<bool>(pes_fn_140A4C9A0, teams_, me_, kPes.ball_line)) return true;
    const float heading = At<float>(Team() + kTeamHeadingNow);
    const int64_t ahead = int64_t(uint64_t(Ask<float>(pes_fn_141E532D0) * kPes.ahead_seconds + 0.5f));
    const uint64_t my = Motion(me_);
    const float frames = float(ahead);
    const float ahead_z = frames * At<float>(my + kStep + 8) + At<float>(my + kPlace + 8);
    const float ahead_x = frames * At<float>(my + kStep) + At<float>(my + kPlace);
    float bearing = 0;
    if (place_.z != ahead_z || place_.x != ahead_x) {
      bearing = Ask<float>(pes_fn_140A92D40, place_.x - ahead_x, place_.z - ahead_z);
      if (0 > bearing) bearing += 6.2831855f;
      bearing *= 57.295776f;
    }
    if (!(kPes.along_our_way <= Off(heading, bearing))) return true;

    const uint64_t analysis = At<uint64_t>(teams_ + kTeamsAnalysis);
    const float ball_z = At<float>(analysis + kAnalysisBallAcross);
    if (SameSide(ball_z, place_.z, ahead_z)) return true;
    if (!(std::abs(other_.z - ball_z) <= std::abs(place_.z - ball_z))) return true;
    return NobodyIsInTheWay(heading, analysis);
  }

 private:
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Team() { return Ask<uint64_t>(pes_fn_140A48A30, Main(), side_); }
  uint64_t Motion(int32_t player) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), player); }
  float Off(float from, float to) { return std::abs(Ask<float>(pes_fn_14043A0A0, from, to)); }

  bool IsLookedAt() {
    const uint32_t nth = uint32_t(me_) < kPlayers ? uint32_t(me_) % 11 : 0;
    const uint64_t team = Team();
    if (At<uint32_t>(team + kTeamActions + nth * 4) - kPes.first_action >= kPes.actions) return false;
    return Ask<uint8_t>(pes_fn_140A580A0, Ask<uint64_t>(pes_fn_140A489F0, Main(), me_)) == kPes.asks_kind;
  }

  bool NobodyIsInTheWay(float heading, uint64_t first_analysis) {
    const uint64_t my = Motion(me_);
    const float to_place = Ask<float>(pes_fn_140439EF0, my + kPlace, AddressOf(place_));
    const uint64_t team = Team();
    const uint64_t analysis = At<uint64_t>(teams_ + kTeamsAnalysis);
    const int8_t way = At<int8_t>(team + kTeamWay);
    const uint64_t list = analysis + kAnalysisNeighbours + (me_ < 22 ? int64_t(me_) * kNearestBytes : 0);
    for (uint32_t nth = 0; nth < 11; ++nth) {
      const uint64_t entry = list + ((side_ ^ 1) * 11 + nth) * 8;
      const int32_t him = At<int32_t>(entry);
      if (uint32_t(him) >= kPlayers) return true;
      const uint32_t flat = uint32_t(him >= 11) * 11 + At<uint8_t>(list + kRankOfMan + him);
      if (kPes.their_far_squared > At<float>(list + flat * 8 + 4)) return true;
      const uint64_t his = Motion(him);
      const float mine_z = At<float>(my + kPlace + 8);
      if (SameSide(At<float>(his + kPlace + 8), At<float>(first_analysis + kAnalysisBallAcross), mine_z)) continue;
      if (!Ask<bool>(pes_fn_140A4C720, At<float>(my + kPlace), At<float>(his + kPlace), uint8_t(way), kPes.ahead_of_me)) continue;
      const float to_him = Ask<float>(pes_fn_140439EF0, my + kPlace, his + kPlace);
      const float his_off = Off(heading, to_him);
      if (Off(heading, to_place) > his_off) continue;
      if (Off(to_place, to_him) <= kPes.covers) return false;
    }
    return true;
  }

  PesState& s_;
  const uint64_t teams_;
  const int32_t me_;
  const Vec3 &place_, &other_;
  const int side_;
};

// (the teams, the man, the place, another place)
void IsTheWayAcrossOpen(PesState& s) {
  const uint64_t teams = s.gpr[1], stack = s.gpr[4];
  const int32_t me = int32_t(s.gpr[2]);
  const Vec3 &place = At<Vec3>(s.gpr[8]), &other = At<Vec3>(s.gpr[9]);
  s.gpr[4] = stack - kFrame;
  const bool open = WayAcross(s, teams, me, place, other).IsOpen();
  s.gpr[4] = stack;
  s.gpr[0] = open;
}

}  // namespace

PES_REPLACE_ANSWERS(1405955E0, IsTheWayAcrossOpen, 1, {s.gpr[4] + 0x18, 8, true})
