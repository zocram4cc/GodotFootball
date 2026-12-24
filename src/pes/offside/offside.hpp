// Offside, as PES 2021's referee calls it: men who stood beyond the line when the ball was played are remembered; one of them is punished once he
// takes part. These are the measures of "takes part". Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once

namespace pes::offside {

struct Point {
  float x = 0, z = 0;  // metres: along the pitch, across it
};
float SquaredDistance(Point a, Point b);

// Degrees. PES's bearings run from 0 to 360, but some of its sums end at 360 itself or below 0.
float Wrapped(float bearing);
float AngleBetween(float a, float b);

// --- He takes the goalkeeper's sight during a save.

// A save asks for nobody's judgement any more once the ball flies away from the keeper and is out of his reach.
bool SaveIsOver(Point ball, Point keeper, float ball_heading, float ball_to_keeper);
bool StandsInHisSight(Point man, Point keeper, float keeper_to_man, float keeper_to_ball);
inline constexpr float kKeepersReach_m = 2.0f;

// --- He goes for the ball.

// Whether a man his side did not send for the ball is out of the play, by his distance from it.
bool FarFromTheBall(float distance_m, float ball_height_m);
// Whether the first of his mates who is not offside himself can play the ball instead.
bool LeavesItToAMate(float mate_distance_m, float his_distance_m);
bool RunsWhereHeIsSent(float heading, float bearing_of_his_target);
// A ball in the air is his side's man's alone: nobody else is taken to be playing it.
bool IsInTheAir(float ball_height_m);

// Who gets there first, he or the other side's first man?
bool IsHighBall(float crest_m);  // the highest point of its flight
bool WinsHighBall(float his_frames, float rival_frames, bool his_side_sent_him);
bool WinsLowBall(float his_distance_m, float rival_distance_m);

}  // namespace pes::offside
