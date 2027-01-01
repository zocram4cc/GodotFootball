// The numbers of the overlap, to read and to tune, by rule. PES's own values. Lengths are metres on the pitch, angles degrees, times seconds.
#pragma once

namespace pes::overlap_run {

struct Numbers {
  // Who goes.
  float facing_back = 30;            // the man on the ball of a certain marking kind facing within this of straight back: nobody goes
  float behind_the_ball = 120;       // a wider man must be within this of the way from the man on the ball
  float behind_at_a_throw = 130;     // the same at a throw-in
  float behind_offensive = 180;      // and for an Offensive Full-back
  float turned_back_close = 130;     // turned further than this from our attack, within `close`, he does not go
  float close = 10;
  float by_the_touchline = 6;        // the man on the ball so near it may be passed on the inside
  float in_the_way = 20;             // degrees: an opponent within this of straight back from the man on the ball ...
  float in_the_way_within = 4;       // ... and this near keeps that way out shut
  float turned_to_the_line = 135;    // the wider man on the ball turned further than this from the middle cannot use him

  // Fit to set off: how far up the man on the ball must be.
  float short_of_the_box = 10;       // level 1
  float short_of_their_line = 15;    // levels 2 and 3
  int urged_grade = 2;               // a grade of the man on the ball (OPEN which) from which level 3 asks less

  // Fit to set off: where the two are.
  float apart_slack = 5;             // taken off the distance across before it is measured against the widest
  float widest = 23;
  float widest_freed = 28;
  float widest_false_full_back = 15;
  float alongside = 4;               // wider than him, the man on the ball must be at least this far along
  float behind_counts = -4;          // mates and opponents further back than this are not in his way
  float mate_across = 8;             // a mate within this of the touchline side of the box line ...
  float carrier_across = 5;          // ... the man on the ball nearer
  float false_full_back_beside = 10;
  int opponents_goal_side = 2;

  // Must he stop.
  float slowed = 32.7f;              // km/h
  int slowed_marking_kind = 2;       // 0x140A58320 up to this
  float past_their_line = 2;
  float ahead_of_the_ball = 20;
  int long_in = 2;                   // seconds into the run
  float far_side = 1.0f / 3;         // of the half width: the man on the ball so far out on the other side
  float looks_elsewhere = 100;       // degrees from the man on the ball's facing to him
  float drives_on = 22.5f;           // degrees off our attack
  float drives_at = 17.7f;           // km/h
  float stop_slack_carrier = 3;
  float stop_slack_offensive = 1;
  float stop_slack = 5;
  float stop_slack_false_full_back = 8;

  // Out of the choice's searches.
  float before_the_box = 4;          // by the corner of the box
  float wide_of_goal_area = 2;
  float ball_short_of_goal_area = 5;
  float past_the_ball = 2;

  // When it stops.
  float shadow = -4;                 // 0x140A4C9A0's margin
  float jog = 22.5f;                 // km/h, and the share of it below which he has given up
  float jog_share = 0.8f;
};

}  // namespace pes::overlap_run
