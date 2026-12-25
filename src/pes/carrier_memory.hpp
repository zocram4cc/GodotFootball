// The man on the ball as PES's memory has him while he thinks: what the adapters of carrier_plan, carrier_choice and carrier_shot share.
#pragma once
#include <cstddef>
#include <cstdint>

#include "pes_call.hpp"

namespace pes::carrier {

struct Vec3 {
  float x = 0, y = 0, z = 0;
};

inline constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainBall = 0x40, kMainMatch = 0x270, kMainField = 0x2AA8;
inline constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsBallEvents = 0xE0;
inline constexpr uint64_t kMotionPosition = 0x55C;
inline constexpr int kTeamSize = 11, kPlayers = 2 * kTeamSize;

struct Himself {
  int32_t player, unknown_04, side, number, unknown_10;
  float forward;
  Vec3 position;
  float up_the_pitch;
  uint8_t unknown_28[0x10];
  int32_t attacking_style, build_up, attacking_area;  // the team's settings, 0 or 1 (docs/re/pes-re-tactics.md, 2); Build Up: 0 long passes, 1 short
  int32_t level, foot;
  int32_t dribbling_grade, short_pass_grade, long_pass_grade;  // 0 to 2, made by 0x141513A50 when the match is loaded; written here by 0x14063C9F0
};
static_assert(offsetof(Himself, up_the_pitch) == 0x24 && offsetof(Himself, build_up) == 0x3C && offsetof(Himself, long_pass_grade) == 0x54);

struct Senses {
  uint8_t unknown_00[0x18];
  float moment;
  uint8_t unknown_1C[0x1C];
  float facing, unknown_3C;
  Vec3 ball;
  uint8_t unknown_4C[4], keeps_to_his_dribble, unknown_51[0x1B], has_the_ball, unknown_6D, meets_the_ball, shot_is_blocked, unknown_70, may_cross_early;  // INF, but for has_the_ball
};
static_assert(offsetof(Senses, facing) == 0x38 && offsetof(Senses, ball) == 0x40 && offsetof(Senses, has_the_ball) == 0x6C && offsetof(Senses, may_cross_early) == 0x71);

// How he sees the goal, in his view of the match.
inline constexpr uint64_t kViewGoal = 0x9CC;
struct Goal {
  uint32_t flags;
  float distance, angle;
  int32_t sector, depth;
  float at_the_goal, for_a_header;  // so near, metres
  float front_near, front_far, side_near, side_far, front_angle, side_angle;
  // PES's own questions of it.
  bool IsAtTheGoal() const { return distance >= 0 && (flags & 1); }
  bool IsClose() const { return distance >= 0 && depth <= 0 && ((flags & 1) || sector < 3); }
  bool IsInRange() const { return distance >= 0 && depth <= 1 && ((flags & 1) || sector < 3); }
  bool IsInSight() const { return distance >= 0 && ((flags & 1) || (depth < 3 && sector < 3)); }
  bool IsInFront() const { return distance >= 0 && sector == 0 && ((flags & 1) || depth < 3); }
};
static_assert(sizeof(Goal) == 0x34);
inline const Goal& GoalOf(uint64_t view) { return At<Goal>(view + kViewGoal + 0x16C); }

// How the opponents stand to him.
struct Pressed {
  uint8_t unknown_00[0x10];
  int32_t room;     // 0 an opponent is on him, 3 he is free
  float rings[3];
  uint8_t unknown_20[0x10];
  uint32_t within[3];  // opponents, of the rings
  uint8_t unknown_3C[0x10];
  struct {
    float distance, direction;
    uint8_t unknown_08[0x14];
  } opponent[kTeamSize];
  uint8_t unknown_180[4];
};
static_assert(offsetof(Pressed, within) == 0x30 && offsetof(Pressed, opponent) == 0x4C);
inline constexpr uint64_t kViewPressure = 0x2124;
inline const Pressed& PressureOnTheCarrier(uint64_t view) {
  constexpr uint64_t kEntries = 0xCC, kEntryBytes = 0x170;
  const uint64_t table = view + kViewPressure;
  const int carrier = At<int32_t>(table);
  return At<Pressed>(table + kEntries + (carrier < kTeamSize ? carrier * int64_t(kEntryBytes) : 0));
}

inline uint64_t AddressOf(const auto& v) { return reinterpret_cast<uint64_t>(&v); }
inline uint64_t Main() { return At<uint64_t>(kMatchMain); }
inline float FieldAt(uint64_t what) { return At<float>(At<uint64_t>(Main() + kMainField) + what); }
inline int SideOf(uint32_t player) { return player >= kTeamSize && player < kPlayers; }
inline bool IsPlayer(uint32_t number) { return number < kPlayers; }

}  // namespace pes::carrier
