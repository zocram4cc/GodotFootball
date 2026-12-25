// May a man take the ball with a first touch now? Lengths in metres on the pitch, movements in metres a tick, angles in degrees, times in ticks.
// Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <array>
#include <cstdint>
#include <optional>

#include "../ball_flight/pes_memory.hpp"
#include "numbers.hpp"

namespace pes::trap_permission {

using ball_flight::Vec3;
inline constexpr int kTeamSize = 11, kPlayers = 2 * kTeamSize;

// The values of trap.o, seconds and metres.
struct Tuning {
  struct {
    float mates, theirs, theirs_at_the_feet, shot, fast_shot;  // the wait after a ball of a mate, of the others, ...
  } wait_s;
  struct {
    bool use;
    float ball_height, reach, ball_rises_kmh;
  } feet;
};

// What a man's body does (PES's numbers) and what he is ordered to do.
enum Action : int8_t { kFirstTouch = 7, kLongPass = 8, kShortPass = 9, kShoots = 10, kTackles = 13, kFeints = 18, kJostles = 0x48 };
inline bool Dribbles(int8_t action) { return action >= 4 && action <= 6; }
inline bool Kicks(int8_t action) { return action == kLongPass || action == kShortPass || action == kShoots; }
inline bool Saves(int8_t action) { return (action >= 0x38 && action <= 0x3D) || action == 0x45; }
enum Order : int32_t {
  kGetsAPass = 0x05, kWaits = 0x11, kPlaysLong = 0x12, kCrosses = 0x13, kCrossesEarly = 0x14, kClears = 0x15, kPlaysShort = 0x16, kPlaysThrough = 0x18,
  kIsToShoot = 0x19, kSwitchesSides = 0x1C, kPresses = 0x34, kSandwiches = 0x35, kKeeperPresses = 0x3E, kUnknown6D = 0x6D
};

struct Man {
  Vec3 at, moves;
  float facing = 0;
  int8_t action = 0;
  bool touch_is_done = false, kick_is_done = false;
  int to_contact = 0;            // ticks until his motion touches the ball; below 0 after it
  int32_t order = 0, wants = 0;  // PES keeps two; INF: what he does, and what he has decided on
  float squared_from_him = 0;    // from the man who asks, as PES's lists have it
};

struct Event {
  bool is_pass = false, is_shot = false, is_pass_3 = false, is_13 = false;  // PES's kinds 3 and 13 of events; INF: the ball hits somebody
  int player = 255;
  int side = 0;  // 0 also for nobody
  int ticks_ago = 0;
};

struct Moment {
  int he = 0;
  std::array<Man, kPlayers> men;
  float ticks_per_second = 0;
  int ticks_to_touch = 0;

  struct {
    Vec3 now, next, soon, at_a_quarter, at_touch;  // on its track: this tick, the next, a tenth of a second on, a quarter of the way to his touch, at it
    Vec3 as_the_teams_see_it;
    float heading = 0, speed = 0, speed_on_the_ground = 0;  // metres a second
    float height_18 = 0;             // INF: the height it was played from
    float rises = 0;                 // metres a tick
  } ball;
  Event last, before_last;
  std::optional<int> man_on_the_ball, man_before;  // now, and by the touch before the last
  int ticks_since_his_touch = 0;     // INF: of the touch before the last

  float his_ticks = 0, his_squared_distance = 0;  // to the ball
  float ball_winning = 0;
  bool is_steered = false;           // somebody at a pad has him
  bool unknown_48 = false;           // of what PES gives him to think with
  std::optional<uint8_t> order_from_outside;
  bool is_in_play = false;
  Vec3 way;                          // his movement, or where he looks when he hardly moves
  std::array<std::optional<int>, 2> sent_for_it;  // each side's man for the ball

  struct {
    float goal_x = 0, half_goal = 0, box_line = 0, box_half_width = 0;  // goal_x: the goal he attacks
  } pitch;
  struct {
    bool ball_is_his_soon = false;   // INF: he comes, and the ball will be in a penalty area a third of a second from now
    bool may_not_be_disturbed = false;  // INF: a mate's save counts
    Vec3 ball_when_he_gets_there;    // he himself, not the goalkeeper
  } keeper;

  // Only for an opponent on the ball.
  struct {
    int opponents_contact = 0, opponents_frame = 0, his_contact = 0;  // of their motions, ticks from the start
    bool opponent_holds_still = false;  // INF
    bool opponent_shoots_in_a_special_way = false, opponent_feints_unstoppably = false;  // INF
    bool opponents_plan_is_5 = false, his_plan_is_1_or_5 = false;     // unknown: +0x40 of their bodies
    Vec3 opponents_way;
    float bearing_to_him = 0;
    bool a_standing_ball_is_free = false;  // tackle.o, freeMoveTackleMode 1
  } duel;
};
// Most are out at once: others of his side are before him, or he is in the middle of a feint.
bool IsOutOfIt(int rank_by_time, int rank_by_distance, int8_t action, const Numbers& n = kPes);
bool MayTakeTheBall(const Moment& moment, const Tuning& tuning, const Numbers& n = kPes);
// Of an opponent on the ball alone: may he simply control it at the opponent's feet?
bool MayTakeItOffHisFeet(const Moment& moment, const Tuning& tuning, const Numbers& n = kPes);

}  // namespace pes::trap_permission
