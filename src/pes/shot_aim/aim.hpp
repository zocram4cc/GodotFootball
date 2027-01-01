// Where a shot is aimed: of two points inside the posts, the one with the better way to it. No address of PES's here: the match is asked through
// Match (pes_adapter.cpp).
#pragma once
#include <cstdint>

#include "../vectors.hpp"
#include "numbers.hpp"

namespace pes::shot_aim {

inline constexpr uint32_t kPlayers = 22, kTeamSize = 11;

// One of the two points, as PES sorts them.
struct Point {
  Vec3 at;
  float score;
};
static_assert(sizeof(Point) == 16);

class Match {
 public:
  virtual float GoalLine() = 0;                     // the pitch's +0x0: metres from halfway
  virtual float GoalHalfWidth() = 0;                // +0x8
  virtual float GoalHeight() = 0;                   // +0xC
  virtual float AttackDirection() = 0;              // 1 or -1, as the shooter's record says
  virtual bool AttacksUpward() = 0;                 // the same truncated to a whole number is 1
  virtual void LookAtShooter() = 0;                 // PES fetches his body here and does not use it
  virtual int Level() = 0;                          // 0x140A60340 (OPEN)
  virtual float Distance(const Vec3& a, const Vec3& b) = 0;      // 0x140A8F860
  virtual float DistanceToo(const Vec3& a, const Vec3& b) = 0;   // 0x140A8F890
  virtual float ArcTangent(float x, float z) = 0;   // radians
  virtual float FpsAsFloat() = 0;
  virtual bool LaneIsBlocked(const Vec3& from, float& bearing, float distance, float angle, float width, bool flag, int ticks, int a, uint32_t b) = 0;
  virtual bool PlaceSoon(uint32_t player, float ticks, Vec3& at) = 0;  // false: PES has no body for him
  virtual void NearestOnWay(Vec3& on_way, const Vec3& from, const Vec3& to, const Vec3& point) = 0;  // 0x140A90FD0
  virtual int RoleOf(int side, int number) = 0;
  virtual Vec3 Part(const Vec3& from, const Vec3& to, float length) = 0;  // 0x140474C40 then 0x140A8F7C0: `length` towards `to`
  virtual void LookAtTeam(int side) = 0;            // PES fetches the team's block and does not use it
  virtual float BearingTo(const Vec3& from, const Vec3& to) = 0;  // 0x140439E50
  virtual float WayTo(const Vec3& from, const Vec3& to) = 0;      // 0x140474C40's first number: its bearing
  virtual float ShooterFaces() = 0;                 // degrees
  virtual void Sort(Point (&points)[2]) = 0;        // PES's sort with its comparison at 0x1421224A0
};

// The aim point of `shooter` shooting from `from`.
Vec3 AimPoint(Match& m, uint32_t shooter, const Vec3& from, const Numbers& n);

}  // namespace pes::shot_aim
