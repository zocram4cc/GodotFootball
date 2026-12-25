// Who takes a kick-off, a throw-in, a goal kick, a corner, a free kick or a penalty. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <cstdint>
#include <span>

#include "../restart/restart.hpp"
#include "../role.hpp"

namespace pes::set_pieces {

using restart::Spot;

inline constexpr int kTeamSize = 11, kPlayers = 2 * kTeamSize, kNobody = 255;
inline bool IsPlayer(int player) { return player >= 0 && player < kPlayers; }

// What a team can name a man for in its game plan. INF: which corner is left and which is right.
enum class Task { kLongFreeKick = 0, kShortFreeKick = 1, kSecondAtFreeKick = 2, kLeftCorner = 3, kRightCorner = 4, kPenalty = 5 };
inline constexpr int kTasks = 6;

struct Man {
  int player;         // 0 to 21
  bool takes_part;    // he is on the pitch, or in the training
  bool may_be_chosen;  // for his abilities
  Role role, role_now;  // as the game plan says, and as he plays at the moment
  Spot plan_place;    // his place in the line-up; the other goal is at +x
  Spot team_place;    // where his team wants him now
  Spot stands;
  uint8_t ability[kTasks];
};

struct Side {
  Man man[kTeamSize];
  float attacks;           // -1 or 1: the end of the pitch where the other goal is
  int named[kTasks];       // the game plan's man for each task, kNobody if he does not take part
  int goalkeeper;          // kNobody if there is none
  int stays_up_front;      // INF: waits for a counter-attack

  int FirstPlayer() const { return man[0].player; }
  int NamedFor(Task task) const { return named[int(task)]; }
};

struct Pitch {
  float half_length, goal_half_width, penalty_area_line, penalty_area_half_width;
};

float Distance(const Spot& a, const Spot& b);

struct Takers {
  int first = kNobody, second = kNobody;
};
struct Wanted {  // which of the two is to be chosen; the other one stays
  bool first, second;
};

// The two men whose places in the line-up are nearest to the other goal. The second only where two men stand at the ball.
Takers KickOffTakers(Takers now, Wanted wanted, std::span<const Man> men, float half_length, bool two_at_the_ball, bool is_training);

// The nearest man who may leave his place for it, kNobody if there is none.
int Thrower(const Side& side, const Spot& spot);
int NearestMan(const Side& side, const Spot& spot);

// The place in the line-up, 0 to 10, of the man with the best ability; kNobody if there is none.
int BestFor(Task task, std::span<const Man> men, int not_this_place);
// The man the game plan names, or else the best.
int NamedOrBest(const Side& side, Task task);
Task CornerOf(const Side& side, const Spot& spot);

// `at_the_ball`: who stands there already, kNobody before anybody does. `first`: kNobody, or the taker, when his second man is asked for.
int FreeKickTaker(const Side& side, const Spot& spot, const Pitch& pitch, int at_the_ball, int first);

}  // namespace pes::set_pieces
