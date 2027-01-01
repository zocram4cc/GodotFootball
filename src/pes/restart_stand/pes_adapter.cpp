// 0x1409F5840 (rcx -> the man, rdx passed on, r8 x, r9 z, fifth a signed size, sixth a place): where a man is to stand at a restart, written into x
// and z, which hold a value already. Answers no always. UNPROVEN: not built, not compared.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                        \
  X(140A48A30) X(140A3BF10) X(140A489F0) X(14124DAD0) X(140A63090) X(140A8F7C0) X(140A61E50) X(140A3C9B0) X(140A3C1C0) X(140A92C80)              \
  X(1415A1780) X(140A92D40) X(141E5CA20) X(140A62690) X(140A57800)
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
using namespace pes::restart_stand;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
// The match.
constexpr uint64_t kMainMatch = 0x270, kMainBall = 0x40, kMainPitch = 0x2AA8, kFrame = 0x1198, kSecondStop = 0x11D4, kBallSideA = 0x14C8,
                   kBallSideB = 0x14CC, kSpotBase = 0x14A4, kSpotBaseZ = 0x14AC, kOddFlag = 0x14B1, kWallDirection = 0x14B4, kWallCount = 0x1486,
                   kWallMen = 0x1488, kKind = 0x1554, kKindSide = 0x1558, kSpot = 0x155C, kSpotZ = 0x1564, kTaker = 0x173C, kSecond = 0x1740,
                   kPhase = 0x1775;
// The team.
constexpr uint64_t kTeamForward = 0x254, kTeamHasBall = 0x255, kTeamPositions = 0x4C00, kTeamStates = 0xA2A0, kTeamNamed = 0x88D8;
constexpr uint64_t kPitchLength = 0x00, kPitchWidth = 0x04, kPitchArea = 0x10, kPitchBoxLine = 0x18, kPitchBoxWidth = 0x1C;
constexpr uint64_t kKickHeading = 0x7C, kKickSide = 0x85, kKickStep = 0x30, kFootOther = 0x34;
constexpr uint64_t kTableOf = 0x1437F4808, kLastEntry = 0x1436F3A0C;  // PES's globals
constexpr float kTurn_rad = 6.2831855f, kDegreesPerRadian = 57.295776f;
constexpr uint64_t kStack = 0x118;

float Sign(float v) { return 0.0f > v ? -1.0f : 1.0f; }
float WrappedOnce(float degrees) {
  if (0.0f > degrees) return degrees + 360.0f;
  if (!(degrees < 360.0f)) return degrees + -360.0f;
  return degrees;
}
uint64_t Match() { return At<uint64_t>(Main() + kMainMatch); }
uint64_t Pitch() { return At<uint64_t>(Main() + kMainPitch); }

class Stand {
 public:
  Stand(PesState& s, uint64_t man, uint64_t other, uint64_t x, uint64_t z, int8_t size, uint64_t place)
      : s_(s), man_(man), other_(other), x_(At<float>(x)), z_(At<float>(z)), size_(float(size)), place_(place), match_(Match()) {}

  void Find() {
    const uint32_t first = At<uint32_t>(man_);
    const uint64_t team = Run(pes_fn_140A48A30, Main(), int(int32_t(first) >= kTeamSize && int32_t(first) < int32_t(kPlayers)));
    const uint8_t phase = At<uint8_t>(match_ + kPhase);
    if (phase == 0x17) {
      x_ = kNumbers.bench_x;
      const uint8_t number = Run<uint8_t>(pes_fn_140A3BF10, match_, At<uint32_t>(man_));
      z_ = float(number) * kNumbers.bench_step_m - kNumbers.bench_start_m;
      return;
    }
    const uint32_t player = At<uint32_t>(man_);
    if (At<uint32_t>(match_ + kTaker) == player) Taker(player, phase);
    else if (At<uint32_t>(match_ + kSecond) == player) Second(player, phase);
    else if (At<int32_t>(match_ + kKind) == 5 && At<int32_t>(match_ + kSecondStop) == 0) AtTheShot(player, team);
    else if (At<int32_t>(match_ + kKind) == 4) Named(player, team);
    ByPhase();
  }

 private:
  void ToThePlace() {
    x_ = At<float>(place_);
    z_ = At<float>(place_ + 8);
  }
  bool OfTheOtherSide(uint32_t player) {
    const bool b = int32_t(player) >= kTeamSize && int32_t(player) < int32_t(kPlayers);
    return At<int32_t>(match_ + (b ? kBallSideB : kBallSideA)) == 1;
  }

  void Taker(uint32_t player, uint8_t phase) {
    if (At<int32_t>(match_ + kKind) != 1) return ToThePlace();
    if (phase == 0 || phase == 7) {
      if (OfTheOtherSide(player)) {
        x_ = size_ * kNumbers.kick_side_x;
        z_ = size_ * kNumbers.kick_side_z;
        return;
      }
      const uint64_t data = Run(pes_fn_14124DAD0, Run(pes_fn_140A489F0, Main(), player));
      const bool other = At<uint8_t>(data + kFootOther) != 0;
      x_ = size_ * kNumbers.foot_x;
      z_ = size_ * (other ? -kNumbers.foot_z : kNumbers.foot_z);
      return;
    }
    if (phase == 8) return;
    if (phase == 0xB || phase == 0xC || phase == 0xE) z_ = z_ - kNumbers.step_back_m;
    else if (phase == 0x18) {
      const uint64_t info = Run(pes_fn_140A489F0, Main(), player);
      const Vec3 way = WayOfTheKick(info, Run(pes_fn_140A63090));
      x_ = way.x + x_;
      z_ = way.z + z_;
    } else {
      x_ = x_ - kNumbers.step_back_m;
    }
  }

  // Two short steps from nothing, turned from the kick's heading.
  Vec3 WayOfTheKick(uint64_t info, uint64_t kick) {
    Vec3 way[2] = {};
    float turned = WrappedOnce(At<float>(kick + kKickHeading) + kNumbers.turned_deg);
    float angle = 0.0f;
    float length = kNumbers.first_way_m;
    if (At<uint8_t>(kick + kKickSide)) {
      turned = WrappedOnce(turned);
      angle = turned;
    } else {
      angle = WrappedOnce(turned);
      Run<void>(pes_fn_140A8F7C0, AddressOf(way), AddressOf(angle), kNumbers.short_way_m);
      const bool right = Run<bool>(pes_fn_140A61E50, info, 0x34);
      turned += right ? kNumbers.sideways_deg : -kNumbers.sideways_deg;
      angle = WrappedOnce(WrappedOnce(turned));
      length = kNumbers.short_way_m;
    }
    Run<void>(pes_fn_140A8F7C0, AddressOf(way), AddressOf(angle), length);
    return way[0];
  }

  void Second(uint32_t player, uint8_t phase) {
    const int32_t kind = At<int32_t>(match_ + kKind);
    if (kind == 5) return ToThePlace();
    if (kind != 1) return;
    if ((phase == 0 || phase == 7) && OfTheOtherSide(player)) {
      x_ = size_ * kNumbers.second_x;
      z_ = size_ * kNumbers.second_z;
      return;
    }
    if (phase != 8) x_ = size_ * kNumbers.second_other_x;
  }

  void Named(uint32_t player, uint64_t team) {
    const int man = player < kPlayers ? int(player % kTeamSize) : 0;
    if (At<int32_t>(team + kTeamStates + 4 * man) == 0x6D && At<uint32_t>(team + kTeamNamed) != player) ToThePlace();
  }

  // A kind 5 restart: the wall, the keeper, and the man on the line.
  void AtTheShot(uint32_t player, uint64_t team) {
    if (Run<bool>(pes_fn_140A3C9B0, match_, player)) {
      int8_t place = Run<int8_t>(pes_fn_140A3C1C0, match_, At<uint32_t>(man_));
      const uint8_t odd = At<uint8_t>(match_ + kOddFlag);
      const float direction = At<float>(match_ + kWallDirection);
      if (odd) --place;
      At<uint32_t>(AddressOf(x_)) = At<uint32_t>(match_ + kSpotBase);
      At<uint32_t>(AddressOf(z_)) = At<uint32_t>(match_ + kSpotBaseZ);
      const float along = float(place) * kNumbers.pair_step_m;
      x_ = Run<float>(pes_fn_140A92C80, direction, 1.0f) * along + x_;
      z_ = z_ - along * Run<float>(pes_fn_140A92C80, direction + 90.0f, 1.0f);
      return;
    }
    if (At<uint8_t>(team + kTeamHasBall)) return;
    const uint32_t v = At<uint32_t>(man_);
    const int man = v < kPlayers ? int(v % kTeamSize) : 0;
    if (At<uint8_t>(team + kTeamPositions + (man < kTeamSize ? 4 * man : 0)) != 0) return;
    Keeper(team);
  }

  void Keeper(uint64_t team) {
    const uint8_t inWall = At<uint8_t>(match_ + kWallCount);
    const uint32_t last = At<uint32_t>(match_ + kWallMen + 4 * int64_t(int32_t(inWall) - 1));
    uint64_t pitch = Pitch();
    float goal = -(float(At<int8_t>(team + kTeamForward)) * At<float>(pitch + kPitchLength));
    const uint32_t kicking = At<uint32_t>(match_ + kKindSide);
    const uint64_t theirs = Run(pes_fn_140A48A30, Main(), int(kicking == 0));
    const float spotX = At<float>(match_ + kSpot);
    const float theirForward = float(At<int8_t>(theirs + kTeamForward));
    const float wide = std::fabs(spotX);
    if (wide > At<float>(pitch + kPitchArea) + kNumbers.goal_near_m) return OnTheLine(theirForward);

    if (inWall && last < kPlayers && !(kNumbers.far_spot_m > wide) && !(std::fabs(At<float>(match_ + kSpotZ)) > At<float>(pitch + kPitchBoxWidth)))
      return BehindTheWall(goal, theirForward, inWall);

    x_ = theirForward * kNumbers.off_line_m + goal;
    z_ = 0.0f;
    const float x = At<float>(match_ + kSpot) - goal, z = At<float>(match_ + kSpotZ);
    const float fromGoal = Run<float>(pes_fn_1415A1780, (z - 0.0f) * (z - 0.0f) + x * x);
    if (kNumbers.close_goal_m > fromGoal && std::fabs(z) > At<float>(pitch + kPitchBoxWidth)) z_ = Sign(z);
  }

  // The restart lies near a goal line: he stands off the goal line, shaded toward the near post when the taker's foot asks for it.
  void OnTheLine(float theirForward) {
    const uint64_t pitch = Pitch(), match = Match();
    const float length = At<float>(pitch + kPitchLength);
    const uint32_t taker = At<uint32_t>(match + kTaker);
    float x = -((length - kNumbers.line_keeper_m) * theirForward);
    if (taker < kPlayers) {
      const Vec3 spot = At<Vec3>(match + kSpot);
      const bool positive = Sign(spot.z * spot.x) > 0.0f;
      const uint64_t data = Run(pes_fn_14124DAD0, Run(pes_fn_140A489F0, Main(), taker));
      const uint8_t foot = At<uint8_t>(data + kFootOther);
      if ((foot == 0 && positive) || (foot == 1 && !positive)) {
        const float line = At<float>(pitch + kPitchBoxLine);
        x += (std::fabs(spot.x) - line) / (length - line) * kNumbers.line_keeper_m * theirForward;
      }
    }
    x_ = x;
    At<uint32_t>(AddressOf(z_)) = 0;
  }

  // A direct shot with a wall: on the line from the ball to just outside the wall's end.
  void BehindTheWall(float goal, float theirForward, uint8_t inWall) {
    const float sx = At<float>(match_ + kSpot) - goal, sz = At<float>(match_ + kSpotZ) - 0.0f;
    const bool near = kNumbers.near_goal_m > Run<float>(pes_fn_1415A1780, sz * sz + sx * sx);
    const float direction = At<float>(match_ + kWallDirection);
    const float along = float(inWall) * kNumbers.pair_step_m;
    const Vec3 base = At<Vec3>(match_ + kSpotBase);
    float endX = base.x + Run<float>(pes_fn_140A92C80, direction, 1.0f) * along;
    const float square = direction + 90.0f;
    float endZ = base.z - Run<float>(pes_fn_140A92C80, square, 1.0f) * along;
    if (near) {
      endX += Run<float>(pes_fn_140A92C80, direction, 1.0f) * kNumbers.wall_in_m;
      endZ -= Run<float>(pes_fn_140A92C80, square, 1.0f) * kNumbers.wall_in_m;
    }
    const float ballZ = At<float>(match_ + kSpotZ), ballX = At<float>(match_ + kSpot);
    const float way = endZ == ballZ && endX == ballX ? 0.0f : Degrees(endX - ballX, endZ - ballZ);
    const float gx = At<float>(match_ + kSpot) - goal, gz = At<float>(match_ + kSpotZ) - 0.0f;
    const float reach = Run<float>(pes_fn_1415A1780, gz * gz + gx * gx) - kNumbers.short_of_ball_m;
    x_ = Run<float>(pes_fn_140A92C80, way, reach) + At<float>(match_ + kSpot);
    z_ = Run<float>(pes_fn_140A92C80, way + 90.0f, reach) + At<float>(match_ + kSpotZ);

    const float most = near ? kNumbers.reach_near_m : kNumbers.reach_m;
    const float x = x_, z = z_;
    const float dz = 0.0f - z, dx = goal - x;
    if (dz * dz + dx * dx > most * most) {
      const float angle = z == 0.0f && x == goal ? 0.0f : Degrees(x - goal, z - 0.0f);
      x_ = Run<float>(pes_fn_140A92C80, angle, most) + goal;
      z_ = Run<float>(pes_fn_140A92C80, angle + 90.0f, most) + 0.0f;
    }
    if (Sign(z_) * Sign(At<float>(match_ + kSpotZ)) > 0.0f) {
      x_ = theirForward * kNumbers.off_line_m + goal;
      At<uint32_t>(AddressOf(z_)) = 0;
    }
  }

  void ByPhase() {
    const uint8_t phase = At<uint8_t>(match_ + kPhase);
    if (phase == 3) {
      if (At<uint32_t>(man_) == At<uint32_t>(match_ + kTaker)) {
        x_ = kNumbers.third_x;
        z_ = 0.0f;
      }
    } else if (phase == 8) {
      FromTheTable();
    } else if (phase == 9) {
      if (At<uint32_t>(match_ + kTaker) == At<uint32_t>(man_)) {
        x_ = kNumbers.third_x;
        z_ = 0.0f;
      } else {
        x_ = kNumbers.fourth_x;
        z_ = kNumbers.fourth_z;
      }
    } else if (phase == 0xC) {
      x_ = 0.0f;
      z_ = 0.0f;
    } else if (phase == 0x18) {
      const uint64_t info = Run(pes_fn_140A489F0, Main(), At<uint32_t>(man_));
      const uint64_t kick = Run(pes_fn_140A63090);
      if (uint32_t(At<int32_t>(kick + kKickStep) - 2) > 3 || At<uint32_t>(man_) != 10) return;
      const Vec3 way = WayOfTheKick(info, kick);
      x_ = way.x + At<float>(match_ + kSpot);
      z_ = way.z + At<float>(match_ + kSpotZ);
    }
  }

  // Phase 8: a place round the ball from a table of nine (a direction and a distance), kept within 5 m of the pitch.
  void FromTheTable() {
    const uint64_t pitch = Pitch();
    const uint64_t table = Run(pes_fn_141E5CA20, At<uint64_t>(kTableOf), 0xE);
    const int32_t player = At<int32_t>(man_);
    const int side = player >= kTeamSize && player < int32_t(kPlayers);
    if (player != Run<int32_t>(pes_fn_140A62690, other_, side)) {
      const uint64_t ball = At<uint64_t>(Main() + kMainBall);
      const bool taker = player == At<int32_t>(match_ + kTaker);
      Vec3 at[2] = {};
      int32_t entry;
      uint64_t now;
      if (taker) {
        now = Run(pes_fn_140A57800, ball);
        entry = At<int32_t>(table + 0xC);
        At<int32_t>(kLastEntry) = entry;
      } else {
        now = Run(pes_fn_140A57800, ball);
        entry = At<int32_t>(kLastEntry);
      }
      at[0] = At<Vec3>(now);
      if (entry < 0 || uint64_t(int64_t(entry)) >= 9) {
        entry = int32_t(uint64_t(At<uint32_t>(match_ + kFrame)) % 9);
        At<int32_t>(kLastEntry) = entry;
      }
      const uint64_t row = table + 16 * int64_t(entry) + (taker ? 0x18 : 0x10);
      float angle = WrappedOnce(At<float>(row));
      Run<void>(pes_fn_140A8F7C0, AddressOf(at), AddressOf(angle), At<float>(row + 4));
      x_ = at[0].x;
      z_ = at[0].z;
    }
    const auto clamp = [](float value, float half) {
      if (value > half + kNumbers.clamp_m) return half + kNumbers.clamp_m;
      const float least = -half - kNumbers.clamp_m;
      return least > value ? least : value;
    };
    x_ = clamp(x_, At<float>(pitch + kPitchLength));
    z_ = clamp(z_, At<float>(pitch + kPitchWidth));
  }

  float Degrees(float x, float z) {
    float angle = Run<float>(pes_fn_140A92D40, x, z);
    if (0.0f > angle) angle += kTurn_rad;
    return angle * kDegreesPerRadian;
  }
  template <typename Result = uint64_t, typename... Arguments>
  Result Run(void (*function)(PesState&), Arguments... arguments) {
    return pes::CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t man_, other_;
  float &x_, &z_;
  const float size_;
  const uint64_t place_, match_;
};

void RestartStand(PesState& s) {
  const uint64_t man = s.gpr[RCX], other = s.gpr[RDX], x = s.gpr[R8], z = s.gpr[R9], entry = s.gpr[RSP];
  const int8_t size = At<int8_t>(entry + 0x28);
  const uint64_t place = At<uint64_t>(entry + 0x30);
  s.gpr[RSP] = entry - kStack;
  Stand(s, man, other, x, z, size, place).Find();
  s.gpr[RSP] = entry;
  s.gpr[RAX] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS(1409F5840, RestartStand, 1, {s.gpr[R8], 4}, {s.gpr[R9], 4}, {0x1436F3A0C, 4})
