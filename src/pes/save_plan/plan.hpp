// What the goalkeeper checks before he goes for a ball: PES's rules. No luck in them. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::save_plan {

// An opponent's man is only looked for when he can be at the ball before the keeper's frame.
bool CanBeThereFirst(float their_frames, int my_frames);
// An atan2 answer as 0 to 360 degrees.
float Degrees(float radians);

// A ball he is asked about is between these speeds.
bool IsOfMiddlingSpeed(float kmh, const Numbers& numbers = kPes);
// Close to him, low, and before him.
bool IsWithinReach(float metres, float height, float his_height, const Numbers& numbers = kPes);
// The match clock decides, by his ability to catch (40 to 99).
bool ClockSaysYes(unsigned frame, int catching, const Numbers& numbers = kPes);

// The speed of a thing that moves so far in a frame, km/h.
float KmPerHour(float fps, float per_frame);
// He looks for the quick ways too when the ball hardly moves or he faces away from it.
bool ConsidersTheQuickWays(float ball_kmh, float faces_off, const Numbers& numbers = kPes);
// Facing it squarely, or side on to it.
bool FacingCallsForThem(float faces_off, const Numbers& numbers = kPes);
// Which way the ball lies from his front: 1 ahead, 2 beside, 3 behind, 4 straight behind.
int SideOfHim(float degrees_off, const Numbers& numbers = kPes);

// Where the ball is when he comes out, seen from our goal.
enum class Where { kDeepInTheBox, kAtTheEdge, kOutsideTheBox };
struct Box {
  float line = 0, half_width = 0;  // metres from the middle of the pitch
};
bool IsOutsideTheBox(float ball_x, float ball_z, const Box& box);
Where InTheBox(float ball_x, float ball_z, const Box& box, const Numbers& numbers = kPes);

// Outside the box their man must not be far off.
bool OutTimeFits(float their_frames, float fps, const Numbers& numbers = kPes);
// The frame by which the ball must pass him when he comes out of the box.
unsigned LatestPass(int fps, const Numbers& numbers = kPes);

}  // namespace pes::save_plan
