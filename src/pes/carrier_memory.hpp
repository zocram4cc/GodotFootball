// The man on the ball as PES's memory has him while he thinks: what the adapters of carrier_plan, carrier_choice and carrier_shot share.
#pragma once
#include <cstddef>
#include <cstdint>
#include <type_traits>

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
  int32_t player, unknown_04, side, number;
  float heading;  // of his team's attack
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
  struct {
    uint8_t counts, unknown_01[3];  // 0: not on the pitch, lying or injured
    Vec3 at;
    float distance, direction;      // metres, not squared
    uint32_t frames_ahead;
  } opponent[kTeamSize];            // by their number in the team, 0 is the goalkeeper at the kick-off
};
static_assert(sizeof(Pressed) == 0x170 && offsetof(Pressed, within) == 0x30 && offsetof(Pressed, opponent) == 0x3C);
inline constexpr uint64_t kViewPressure = 0x2124;
inline const Pressed& PressureOn(uint64_t view, int number) {
  constexpr uint64_t kEntries = 0xCC;
  return At<Pressed>(view + kViewPressure + kEntries + (number < kTeamSize ? number * int64_t(sizeof(Pressed)) : 0));
}
inline const Pressed& PressureOnTheCarrier(uint64_t view) { return PressureOn(view, At<int32_t>(view + kViewPressure)); }

// Who steers a player: 24 entries at +0x180 of PES's match.
struct Controller {
  uint8_t unknown_00[0x0D];
  bool is_computer;
  uint8_t unknown_0E[0x20 - 0x0E];
  uint32_t player;
  uint8_t unknown_24[0x68 - 0x24];
  uint8_t unknown_68[3];
  int8_t pass_help;   // 0: none
  uint8_t unknown_6C;
  uint8_t shooting;   // kManualShooting
  uint8_t unknown_6E[0x74 - 0x6E];
};
static_assert(sizeof(Controller) == 0x74 && offsetof(Controller, player) == 0x20 && offsetof(Controller, pass_help) == 0x6B && offsetof(Controller, shooting) == 0x6D);
inline constexpr int kControllers = 24;

// His plans, and what the chosen one says of the next step.
struct Plans {
  struct Each {
    uint64_t table, memory;
  } each[10];
  int32_t chosen;
  uint8_t unknown_A4[0x1C];
  float course;  // where he is going
  int32_t unknown_C4, unknown_C8, aims_at;
  float to_target;
  uint8_t unknown_D4[4], may_cross_or_play_safe, holds_target, unknown_DA[2];
  uint32_t unknown_DC;  // INF, all but the chosen one and his course
};
static_assert(offsetof(Plans, chosen) == 0xA0 && offsetof(Plans, course) == 0xC0 && offsetof(Plans, aims_at) == 0xCC && offsetof(Plans, holds_target) == 0xD9 && offsetof(Plans, unknown_DC) == 0xDC);

// What every one of his thoughts is given.
struct Thought {
  const Himself* he;
  uint64_t teams, unknown_10, team_plan;
  const Senses* senses;
  uint64_t view, attack;
  const Plans* plans;
};
static_assert(sizeof(Thought) == 0x40);

struct TeamPlan {  // INF
  int32_t unknown_00, mode, unknown_08[2], crosser, unknown_14, long_passer, unknown_1C[4];
  uint32_t clock_a, clock_b;
};
static_assert(offsetof(TeamPlan, clock_a) == 0x2C);

// What his plans are given (made by 0x14211D710).
struct PlanThought {
  uint64_t teams;
  const Himself* he;
  const Senses* senses;
  uint64_t view, attack;
  const TeamPlan* team;
};

// The opponents in some part of the pitch.
struct Found {
  uint32_t looked_at = 255, count = 0;  // 255: nobody
  struct {
    uint32_t player = 255;
    float squared_distance = 0;  // INF
  } man[kTeamSize];
};
static_assert(sizeof(Found) == 0x60);

// What he makes of a pass to one mate at one place (carrier_passes).
struct PassTo {
  int32_t openness;  // 0 an opponent is in the way, 5 wide open
  int32_t way;       // seen from the attack: 0 forward, 1 back, 2 across
  int32_t side;      // seen from where he looks: 3 ahead, 4 to the side, 5 behind him
  Vec3 to;
  struct Man {
    int32_t player;
    float distance;
  } men[2][kTeamSize];  // both teams by their distance to the place when the ball leaves him
  uint8_t men_count[2], place[kPlayers];
  float direction, from_attack, from_his_facing, distance;
  float difficulty;  // how badly he is placed for a pass at all; lets opponents reach farther
  float room;        // of the opponent nearest to it, in percent of what he reaches
};
static_assert(sizeof(PassTo) == 0xF8 && offsetof(PassTo, men_count) == 0xC8 && offsetof(PassTo, direction) == 0xE0);

enum Mate : int32_t { kNotLookedAt = 0, kNotPlaying = 1, kHimself = 2, kOffThePitch = 4, kTakesTheKick = 5, kOffside = 6, kHandlesTheBall = 7, kDown = 8, kInjured = 9, kInAScene = 10, kCanGetIt = 11 };

struct Passes {
  int32_t with_openness[6];  // how many mates of each openness, by the pass to the feet
  int32_t with_way[6];       // and of each way and side
  uint32_t offside_frames;   // the offside line is where it will be so many frames from now
  float offside_line;
  uint32_t kick_frames;      // until the ball can leave him
  Mate mate[kTeamSize];
  PassTo to_feet[kTeamSize], into_space[kTeamSize];
};
static_assert(sizeof(Passes) == 0x15B8 && offsetof(Passes, to_feet) == 0x68 && offsetof(Passes, into_space) == 0xB10);
inline constexpr uint64_t kViewPasses = 0xB6C;

// Of the thing itself: a pointer's own address is never meant.
inline uint64_t AddressOf(const auto& v) {
  static_assert(!std::is_pointer_v<std::remove_cvref_t<decltype(v)>>);
  return reinterpret_cast<uint64_t>(&v);
}
inline uint64_t Main() { return At<uint64_t>(kMatchMain); }
inline float FieldAt(uint64_t what) { return At<float>(At<uint64_t>(Main() + kMainField) + what); }
inline int SideOf(uint32_t player) { return player >= kTeamSize && player < kPlayers; }
inline bool IsPlayer(uint32_t number) { return number < kPlayers; }

}  // namespace pes::carrier
