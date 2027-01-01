// The shot's aim point where PES asks it: what aim.hpp's Match asks, read out of PES's memory, and PES's functions.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../team_shape.hpp"
#include "aim.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A10) X(140A48A30) X(140A60340) X(140A8F860) X(140A8F890) X(140A92D40) X(141E532D0) X(14063DE20) X(140A90FD0) X(140474C40)       \
  X(140A8F7C0) X(140439E50) X(141E53540)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
using pes::Vec3;
using pes::shape::AddressOf;
using pes::shape::Main;
using namespace pes::shot_aim;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr uint64_t kMainPitch = 0x2AA8;
constexpr uint64_t kShooterRecord = 0x00, kShooterTeams = 0x08, kShooterFacing = 0x20;  // of what the caller hands over
constexpr uint64_t kRecordPlayer = 0x00, kRecordDirection = 0x14, kRecordLevel = 0x44, kFacingAngle = 0x38;
constexpr uint64_t kTeamRoles = 0x4C00, kBodyVelocity = 0x574, kPlace = 0x55C;
constexpr uint64_t kOrderOfPoints = 0x1421224A0;

class PesMatch : public Match {
 public:
  PesMatch(PesState& s, uint64_t shooter, uint32_t player)
      : s_(s), shooter_(shooter), record_(At<uint64_t>(shooter + kShooterRecord)), player_(player),
        pitch_(At<uint64_t>(Main() + kMainPitch)) {}

  float GoalLine() override { return At<float>(pitch_); }
  float GoalHalfWidth() override { return At<float>(pitch_ + 0x8); }
  float GoalHeight() override { return At<float>(pitch_ + 0xC); }
  float AttackDirection() override { return At<float>(record_ + kRecordDirection); }
  bool AttacksUpward() override { return uint8_t(int32_t(AttackDirection())) == 1; }
  void LookAtShooter() override { Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player_); }
  int Level() override { return Call<int>(s_, pes_fn_140A60340, record_ + kRecordLevel); }
  float Distance(const Vec3& a, const Vec3& b) override { return Call<float>(s_, pes_fn_140A8F860, AddressOf(a), AddressOf(b)); }
  float DistanceToo(const Vec3& a, const Vec3& b) override { return Call<float>(s_, pes_fn_140A8F890, AddressOf(a), AddressOf(b)); }
  float ArcTangent(float x, float z) override { return Call<float>(s_, pes_fn_140A92D40, x, z); }
  float FpsAsFloat() override { return Call<float>(s_, pes_fn_141E532D0); }
  bool LaneIsBlocked(const Vec3& from, float& bearing, float distance, float angle, float width, bool flag, int ticks, int a, uint32_t b) override {
    const Vec3 start = from;
    return Call<bool>(s_, pes_fn_14063DE20, At<uint64_t>(shooter_ + kShooterTeams), At<uint32_t>(record_ + kRecordPlayer), AddressOf(start),
                      AddressOf(bearing), distance, angle, width, uint8_t(flag), ticks, a, b);
  }
  bool PlaceSoon(uint32_t player, float ticks, Vec3& at) override {
    const uint64_t body = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player);
    if (!body) return false;
    const Vec3 v = At<Vec3>(body + kBodyVelocity), p = At<Vec3>(body + kPlace);
    at = {ticks * v.x + p.x, ticks * v.y + p.y, ticks * v.z + p.z};
    return true;
  }
  void NearestOnWay(Vec3& on_way, const Vec3& from, const Vec3& to, const Vec3& point) override {
    float out[4] = {};
    Call(s_, pes_fn_140A90FD0, AddressOf(out), AddressOf(from), AddressOf(to), AddressOf(point));
    on_way = {out[0], out[1], out[2]};
  }
  int RoleOf(int side, int number) override {
    return At<int32_t>(Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side) + kTeamRoles + 4 * uint64_t(number));
  }
  Vec3 Part(const Vec3& from, const Vec3& to, float length) override {
    float way[4] = {}, out[4] = {from.x, from.y, from.z};
    const uint64_t going = Call<uint64_t>(s_, pes_fn_140474C40, AddressOf(from), AddressOf(way), AddressOf(to));
    Call(s_, pes_fn_140A8F7C0, AddressOf(out), going, length);
    return {out[0], out[1], out[2]};
  }
  void LookAtTeam(int side) override { Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side); }
  float BearingTo(const Vec3& from, const Vec3& to) override {
    float out[4] = {};
    Call(s_, pes_fn_140439E50, AddressOf(out), AddressOf(from), AddressOf(to));
    return out[0];
  }
  float WayTo(const Vec3& from, const Vec3& to) override {
    float out[4] = {};
    return At<float>(Call<uint64_t>(s_, pes_fn_140474C40, AddressOf(from), AddressOf(out), AddressOf(to)));
  }
  float ShooterFaces() override { return At<float>(At<uint64_t>(shooter_ + kShooterFacing) + kFacingAngle); }
  void Sort(Point (&points)[2]) override {
    Call(s_, pes_fn_141E53540, AddressOf(points[0]), uint64_t{2}, uint64_t{sizeof(Point)}, kOrderOfPoints);
  }

 private:
  PesState& s_;
  const uint64_t shooter_, record_;
  const uint32_t player_;
  const uint64_t pitch_;
};

// (out, what the caller hands over, the shooter, from where) -> out
void ShotAimPoint(PesState& s) {
  const pes::StackRoom room(s, 0x1f8);
  const uint64_t out = s.gpr[RCX], shooter = s.gpr[RDX];
  const uint32_t player = uint32_t(s.gpr[R8]);
  const Vec3 from = At<Vec3>(s.gpr[R9]);
  Vec3 aim{};
  if (player < kPlayers) {
    PesMatch m(s, shooter, player);
    aim = AimPoint(m, player, from, Numbers{});
  }
  At<Vec3>(out) = aim;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(14211F090, ShotAimPoint, 8, {s.gpr[RCX], 12})
