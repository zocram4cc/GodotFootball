// Every number behind the speed of a run. The values are PES 2021's; this is the one place to change them. Speeds in the unit their name says,
// lengths in metres, angles in degrees, abilities on PES's scale (40 to 99), energy and breath in percent.
//
// "Pace" is PES's own measure of a run: 0 is its slowest walk, 1 the fastest sprint its motions hold. A man's motion is mixed for his pace, and the
// motion carries him; he has no speed apart from it.
#pragma once

namespace pes::running {

struct Range {
  float from, to;
};

struct Numbers {
  // How large he is beside PES's normal body: the smallest and the largest man it knows. Long legs cover more ground at the same pace.
  Range body = {0.9166f, 1.0833f};

  // The highest pace he can reach.
  struct Highest {
    Range by_body = {1, 0.915f};         // the smallest man, the largest: it makes up for the longer step
    Range by_speed = {0.9f, 1};          // of that, by the Speed ability; the difference grows with its square
    Range speed = {20, 99};
    float out_of_breath = 20;            // below this much breath he loses Speed,
    float speed_lost = 20;               // so much with none left
  } highest;
  float officials_speed = 60;            // the referee and his assistants have no abilities

  // How quickly he changes his pace: seconds for a whole unit of it. Acceleration takes something off, by its square.
  struct Change {
    Range acceleration = {40, 99};
    int short_of_breath = 10;            // from here down each percent of breath missing costs a point of Acceleration
    float fast_from = 0.6f;              // from this pace to his highest it takes as long for everybody, however high that is
    float start_s = 1.4f, sprint_s = 1.9f, brake_s = 1.25f;
    float start_less_s = 0.15f, sprint_less_s = 0.15f, brake_less_s = 0.2f;
    float gentle_brake_s = 3;            // a man told to run free slows down gently
    float nothing = 1e-7f;               // a smaller change of pace is none
  } change;

  // Pace and speed of the running motions for a normal body, from the fastest down. m/s
  struct Knot {
    float speed_mPerS, pace;
  };
  Knot pace_of_speed[11] = {{9.16f, 1},       {8.3f, 0.96f},   {7.3f, 0.887f}, {7.1f, 0.871f}, {6.5f, 0.82f},         {5.8f, 0.75f},
                            {5, 0.66f},       {4.3f, 0.555f},  {3.85f, 0.484f}, {3.056f, 0.295f}, {1.153485f, 0.15f}};
  // The other way round PES has a coarser line of its own. It forgets the body for what the last part adds.
  struct Part {
    Range pace;
    float speed_mPerS, more_mPerS;
    bool more_with_the_body;
  };
  Part speed_of_pace[3] = {{{0.15f, 0.3f}, 1.153485f, 1.902515f, true}, {{0.3f, 0.5f}, 3.056f, 0.98472f, true}, {{0.5f, 1}, 4.04072f, 4.2533445f, false}};

  // Walking, jogging, running, sprinting.
  float pace_of_gait[4] = {0.15f, 0.3f, 0.6f, 1};
  float gait_below[3] = {0.29000002f, 0.59000003f, 0.7f};  // a slower pace is still that gait
  float motion_below[3] = {0.22500001f, 0.4f, 0.7f};       // the same for the motion that stands for the mixture

  // The pace he counts as having. While he changes from one gait to the next PES holds on to the one it knows.
  struct Settled {
    Range between = {0.5f, 0.7f};
    float run = 0.6f, jog = 0.3f;
    float still_slow_kmh = 10;           // a man slower than this only jogs, whatever his pace says
    Range runs_kmh = {13.5f, 22};        // in here he runs, unless he is
    float of_highest = 0.95f;            // this near his highest pace
    float frames = 4;                    // his speed is taken over so many, at 60 a second
  } settled;

  // A turn takes away what he runs faster than this pace, all of it at a right angle.
  struct Turning {
    float from_pace = 0.5f;
    float straight = 11.25f;             // a smaller turn is none
    float right_angle = 90;
  } turning;

  // Shoulder to shoulder with a stronger man.
  struct Shoulder {
    float from_pace = 0.6f;
    float frames_ahead = 4;              // where both will be, at 60 frames a second
    Range strength = {50, 99};           // the opponent's Physical Contact
    float reach = 0.7f, more_reach = 0.2f;
    Range angle = {90, 157.5f};          // from ahead and beside him to behind him
    float much_stronger = 40;            // points of Physical Contact
    float slows = 0.2f;
  } shoulder;

  // What share of his highest pace he runs at. Only a man with something to do at the ball gives all.
  struct Effort {
    Range tired = {20, 80};              // energy left: all of the loss below, down to a fresh man who has none
    float busy = 1, busy_tired = 0.96f;
    float others = 0.93f;
    float attacks_tired = 0.9f;
    float defends_badly = 0.88f, defends_tired = 0.88f;
    Range defensive_awareness = {55, 65};  // a bad defender to a good one
  } effort;

  // He runs into the back of a man he touches.
  struct Bump {
    float from_pace = 0.1f, aside = 0.3f, ahead = 0.3f;
    float closing_kmh = 5;
    float keeps = 0.95f;
  } bump;

  // Bending his run, degrees a sixtieth of a second. The faster he is the wider the curve.
  struct Curve {
    float slowest_pace = 0.5f;
    Range step = {0.25f, 3};             // at his highest pace, at a slow one
    Range step_at_ease = {0.05f, 0.55f};
    float straight = 0.3f;               // a smaller turn is none
  } curve;

  // Leaning into the curve. How far, and at what turn all of it, is the owner's to tune: freemove.runLoopBank of constant_player.bin.
  struct Lean {
    float from_pace = 0.3f;
    Range pace = {0.3f, 0.7f};
    float slow_share = 0.8f, more_when_fast = 0.2f;
    float straight = 5.625f;             // a smaller turn is none
    float speeding_up_pace = 0.6f, speeding_up_step = 2;  // the motion that speeds up straight ahead has no curve of its own
    float reached_in_s = 0.5f;
    float straightens_perS = 120;
    float upright = 2.5f;                // less is none
  } lean;

  // How fast the motions between two runs are played. A small and a nimble man is quicker on his feet.
  struct Playing {
    float slowest = 0.95f;
    float step_small_body = 0.15f;
    float turn_small_body = 0.05f, turn_nimble = 0.1f;
  } playing;
};

inline constexpr Numbers kPes;

}  // namespace pes::running
