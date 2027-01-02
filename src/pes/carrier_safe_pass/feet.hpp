// Whom a safe pass goes to at his feet (0x142126B70): the questions asked of each mate. No address of PES's here.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::carrier_safe_pass {

bool IsHemmedIn(int room, uint32_t in_the_second_ring, const FeetNumbers& n = kFeet);

bool IsAskedHowFarHeMayTurn(uint32_t in_the_first_ring, int openness, float distance, const FeetNumbers& n = kFeet);

struct Turning {
  float speed_kmh, distance;
  int openness;
  bool in_danger, to_the_keeper;
};
float HowFarHeMayTurn(const Turning& t, const FeetNumbers& n = kFeet);

bool TurnsAgainstHisBody(float body_off_attack, float body_off_facing, const FeetNumbers& n = kFeet);

float HowNearTheMateMayBe(bool keeper, const FeetNumbers& n = kFeet);

struct Backwards {
  float from_his_facing;
  int openness;
  float ball_up_the_pitch;  // positive: in their half
  bool keeper;
};
float HowFarTheMateMayBe(bool backwards, const Backwards& b, int team_mode, const FeetNumbers& n = kFeet);

// How near where the mate will be the nearest opponent must not come.
float OpponentsReach(float distance, bool near_own_goal_or_keeper, const FeetNumbers& n = kFeet);

float RoomAskedBesideHisOwn(float mate_up_the_pitch, bool backwards, bool keeper, const FeetNumbers& n = kFeet);

// Of a pass that turns `turning` or more: is the mate freer than the man, and free enough to take it?
bool IsFreerThanHim(int mates_room, int his_room, float distance, bool hemmed_in, bool backwards, const FeetNumbers& n = kFeet);

int OpennessNeededAtFeet(bool hemmed_in, bool turning_little, bool keeper, const FeetNumbers& n = kFeet);

float WidthOfTheWay(float distance, const FeetNumbers& n = kFeet);

// Near his own goal: of two mates, is this one to be preferred to the best so far?
struct Candidate {
  int openness;
  float nearest_of_own_side;  // metres: PES measures to the man's own side here, not to the opponents
  float up_the_pitch;
};
bool IsPreferredByOwnGoal(const Candidate& best, const Candidate& mate, const FeetNumbers& n = kFeet);

}  // namespace pes::carrier_safe_pass
