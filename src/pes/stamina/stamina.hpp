// A player's strength in a match, as PES 2021 has it. Two stores: `energy`, a tank that lasts the match, and `breath`, which a sprint empties in
// about twelve seconds and a rest fills in seven. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once

namespace pes::stamina {

// PES's speed classes, up to 0.05, 8, 13.5 and 22 km/h.
enum class Pace { kStanding, kWalking, kJogging, kRunning, kSprinting };

// How a player's form is today, from the arrow PES shows beside his name.
enum class Form { kTop, kGood, kNormal, kPoor, kTerrible };

constexpr int kFullBreath = 1920;
constexpr int kGoalkeeper = 0;  // of the numbers PES keeps for each place of a team (+0x4C00); INF: the position, from him to the forwards

// What a match starts with. match_length: PES's scale for the chosen length of a match (10 for ten minutes).
int TankSize(int stamina_ability, Form form, int place_kind, float match_length);
int EnergyAtStart(int tank, int freshness_percent);

struct Breathing {
  float speed_kmh = 0;
  bool has_ball = false;
};
// What one tick adds to a player's breath.
int BreathChange(const Breathing& now, float ticks_per_second);

// What a player does in one tick, as far as it costs him. Where only the number is known, the name says so.
struct Load {
  Pace pace = Pace::kStanding;
  int breath_percent = 0;
  bool side_has_ball = false;
  bool action_3_on_the_ball = false;  // his action is PES's 3, and his side has the ball
  bool action_52 = false;
  bool action_37_just_begun = false;
  bool team_presses = false;          // INF: the instruction to win the ball back at once is on, and he is neither a forward nor spared
  bool ai_state_costs = false;        // his AI state is one of those in PES's table 0x1426484F0
  bool ai_state_16_unset = false, ai_state_17_unset = false;  // that AI state, with nothing in its word +0x1A
  bool out_of_the_match = false;      // INF: sent off or taken off
};
// What one tick with the ball in play adds to his energy.
int EnergyChange(const Load& load, float ticks_per_second, int whole_ticks_per_second);
// The tank after it: what is nearly nothing is nothing.
int EnergyLeft(int energy, int change);

enum class Break { kHalfTime, kExtraTime };
// What a break gives back.
int EnergyFromBreak(Break which, int place_kind, float match_length);

}  // namespace pes::stamina
