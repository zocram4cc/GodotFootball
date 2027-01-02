#pragma once
#include <cstdint>

namespace pes::marking_needs {

struct Numbers {
  // Squared metres. The others are walked nearest the opponent first; one farther from him than the man himself by more than this, in squared
  // distance, ends the walk (0x1425A2670).
  float farther_squared_m2 = 400.0f;
  // Back men the back line's depth must be taken from before a back man is held to it (0x140527595).
  uint8_t back_line_men = 3;
  // The two things a man does (the team's action of each man) with which he is taken without asking what he is doing; OPEN what they are.
  int32_t free_task_a = 0x36, free_task_b = 0x3A;

  // --- whether a man may leave the opponent he has for another (0x140526890) ---
  // Metres around the opponent he has in which a team mate is looked for to have that one (0x14259BE0C), and the wider radius of a team with its
  // own setting at +0xA53C (0x14259BE1C).
  float cover_radius_m = 15.0f, cover_radius_wide_m = 20.0f;
  // A mate farther up than the opponent by more than this cannot have him (0x14259BDF4).
  float cover_ahead_m = 8.0f;
  // Seconds ahead the opponents' places are looked at (0x142588200).
  float ahead_s = 0.1f;
  // Metres short of the line the field keeps at +0x18 that already count as there (0x14259BDF0).
  float before_box_m = 7.0f;
  // Seconds of the side's ball count under which a man past the field's +0x18 line counts (the 5 in 0x140526E81).
  uint32_t fresh_seconds = 5;
  // How far the new man may be behind the side's line at +0x44 (0x14259BE1C), metres.
  float behind_line_m = 20.0f;
  // The one he has is this much farther up than the new one: leave him (0x1425656C0).
  float farther_up_m = 4.0f;
  // Same side of the pitch, farther up and this much wider than the new one: leave him (0x14259222C).
  float wider_m = 5.0f;

  // --- may he be taken off him at all (0x14052EAB0) ---
  // Degrees or radians as 0x14043A0A0 gives them (OPEN): what the one he has is credited when this man marked the new one before (0x142588210),
  // and what the new one must beat, less for a threat (0x14259BE1C, 0x14259BE0C).
  float marked_him_before_bonus = 10.0f, turn_margin = 20.0f, turn_margin_threat = 15.0f;
  // The line 0x140A4C720 is asked about, metres (0x14259BE1C).
  float line_margin_m = 20.0f;
  // Seconds against the team's count at +0xA544 (0x1425656C0).
  float early_seconds = 4.0f;
  // Metres inside the field's half width at +0x1C that still count as the middle (0x14259222C).
  float touchline_margin_m = 5.0f;
  // Metres past the field's +0x18 line, our side of it, that the new man must be inside (the 20 in 0x14052F0E6).
  float box_margin_m = 20.0f;
  // The held-back man goes for one at most this much farther up; also the new one's extra width from the ball (0x14259222C).
  float nearly_level_m = 5.0f;
  // The one he has is wide and no more than this farther up than the new one (0x142588210).
  float wide_level_m = 10.0f;
  // Metres past the field's +0x14 that still count as the middle (0x14256AE1C).
  float middle_extra_m = 1.0f;

  // --- does an opponent need no marker (0x14052D350) ---
  // With the ball still ours, an opponent farther than this from the analysis' line is left (0x14259222C); also how far the ball must be ahead
  // of the place he is to be met at.
  float off_the_line_m = 5.0f, ball_ahead_m = 5.0f;
  // The back men's closeness to the man who marked him last (0x140A62140, 99 when none): up to 20 the whole allowance, from 99 none, between
  // them in proportion (0x14259BE1C, 0x1425C48CC, 0x1425C660C).
  float closeness_full = 20.0f, closeness_none = 99.0f;
  // A ball that needs longer than this many seconds to get to where it is going counts as slow (0x14259D5D0).
  float slow_ball_s = 0.65f;
  // Metres the opponent is past the analysis' line to have his facing asked, and the angle (0x14256AE1C, 0x142596E6C).
  float past_line_m = 1.0f, facing_angle = 80.0f;
  // 0x14259D654, metres, and the seconds since the events' count the side's own half asks for (the 6 in 0x14052DA36).
  float second_line_margin_m = 3.0f;
  uint32_t settled_seconds = 6;
  // How far short of the team's second depth (+0x875C) a back man's run must reach (0x142565604).
  float run_short_m = 2.0f;

  // --- who needs a marker at a restart (0x14052C8B0) ---
  // Seconds ahead his place is taken at (0x14259D5CC), from the speed 0x140A6C6D0 gives with 0.694444 m/s (0x14259BDD0).
  float restart_ahead_s = 0.42f, pace_m_s = 0.69444442f;
  // Restart kind 3: metres short of the field's +0x18 line that count (0x14259BDF4).
  float short_of_line_m = 8.0f;
  // Restart kinds 4 and 5: metres the area is widened by for a man somebody marked last time (0x14258C264).
  float marked_before_extra_m = 3.0f;
  // Squared metres from the spot within which he needs a man: kind 4 (0x1425C48DC), kind 5 (0x14259BE70).
  float near_spot_4_m2 = 324.0f, near_spot_5_m2 = 225.0f;

  // --- may a man mark that opponent where he is (0x140528380); the reach starts as the zone's first number ---
  // Reach times these: a defender and the like, a forward kept by the side once the team has 3 of 0x140529430, a team at +0xB8A3.
  float reach_wider = 1.5f, reach_widest = 3.0f, reach_cut = 0.5f;
  // Restart kind 2: metres around his place, the extra for the man the team's list names, and the spot's margins (4, 40 %).
  float restart_2_reach_m = 8.0f, restart_2_named_m = 2.0f, restart_2_spot_m = 4.0f, restart_2_share = 40.0f, whole = 100.0f;
  // Metres from a man in a record of data+0x180 within which he may mark (15 across, 225 squared).
  float record_across_m = 15.0f, record_m2 = 225.0f;
  // The share (of 100) the line of the man at +0x4B48 moves to the marking's back line, and the floor of that line, metres from the box line.
  float line_blend = 80.0f, line_floor_m = 8.0f;
  // The ball wide of the box: metres either side of the field's +0x1C over which it grows, and the metres it adds.
  float wide_ramp_m = 2.0f, wide_extra_m = 5.0f;
  // Metres added to the reach.
  float asked_forward_m = 25.0f, asked_other_m = 2.0f, level_m = 5.0f, named_m = 5.0f, threat_line_m = 4.0f, ball_past_box_m = 20.0f,
        fresh_m = 10.0f, held_reach_m = 2.0f, before_m = 2.0f;
  // Seconds.
  float events_s = 3.0f, look_ahead_s = 0.5f;
  // Metres of the ball ahead of the man, of the box seen from our end, and the extra for the named man.
  float ball_margin_m = 3.0f, deep_m = 15.0f, named_extra_m = 3.0f;
  // Across the pitch from his place: metres an opponent may be before he is someone else's (15, 20 asked, 25 named; 1 for who had him).
  float across_m = 15.0f, across_asked_m = 20.0f, across_named_m = 25.0f, across_before_m = 1.0f;
  // The last look: analysis line to ball, metres; the ball's and the man's allowances.
  float ball_near_line_m = 20.0f, short_of_box_m = 5.0f, ramp_divisor = -3.0f, ramp_extra_m = 8.0f, before_across_m = 3.0f,
        across_least_m = 4.0f, kind_2_m = 5.0f, past_place_m = 5.0f;

  // --- is he among the side's set men at a restart of kind 5 (0x14052A350) ---
  // Metres past the team's second depth (+0x875C) he may stand: marked last time, or not.
  float depth_past_marked_m = 5.0f, depth_past_m = 7.0f;
  // Metres beyond the outermost set man across the pitch: marked last time, or not.
  float width_past_marked_m = 3.0f, width_past_m = 5.0f;

  // --- how far a man is from the goal side of an opponent (0x140526430) ---
  // Squared metres of the opponent from our goal's middle: inside the first, and inside the second.
  float at_goal_m2 = 225.0f, near_goal_m2 = 1225.0f;
  // Degrees the man may be off. At goal: this. Elsewhere the base, plus `close_extra` for a man within 1 m of him, falling to nothing at 2 m.
  float off_at_goal = 10.0f, off_near = 30.0f, off_far = 60.0f, off_close_extra = 50.0f;
  float close_from_m = 1.0f, close_to_m = 2.0f;

  // --- is an opponent left out of those who need a marker (0x140528070) ---
  // Seconds a pass or shot motion may still have left (0x14259BDD8 and the like: 0.3).
  float motion_left_s = 0.30000001192092896f;
  // Their keeper is left unless he is this far (metres) past our line or the ball.
  float keeper_past_m = 20.0f;

  // --- the weight of an opponent inside a wide ball (0x140529490) ---
  // Metres across from the ball towards the ball's own touchline: full from -30 to -3, none below -35 or above 3.
  float inside_none_m = -35.0f, inside_full_m = -30.0f, level_full_m = -3.0f, level_none_m = 3.0f;
  // The ball this wide: nothing up to 10 m off the middle, full from 20.
  float ball_wide_from_m = 10.0f, ball_wide_to_m = 20.0f;
  // He counts fully to 30 m from the ball, not at all from 40.
  float ball_close_m = 30.0f, ball_far_m = 40.0f;

  // --- may this man be paired with that opponent (0x140527E10) ---
  // A man of kind 1 whose place is inside the box's width (by 2 m) leaves a wider opponent near the ball alone.
  float place_wide_m = 2.0f, ball_within_m = 20.0f;

  // --- one of theirs alone by the spot at a restart of kind 4 (0x14052C720) ---
  // The nearest is within 15 m, the second beyond 19; both 2 m closer to each other when a man is given.
  float alone_first_m = 15.0f, alone_second_m = 19.0f, alone_given_m = 2.0f;

  // --- the ball is in or going into our area (0x140529F60) ---
  float area_front_m = 4.0f;  // metres past the field's +0x18 line

  // --- the wide man of a restart (0x14062C400) ---
  // The event's taker within this of the ball (400 m2), for so many seconds of the match's count at +0x119C.
  float outlet_taker_m2 = 400.0f, outlet_seconds = 5.0f;
  // He stands inside the box's width less 1 m when nobody is asked of 0x140A62850, and this far short of the +0x18 line at least.
  float outlet_inside_m = 1.0f, outlet_short_m = 4.0f;
};

}  // namespace pes::marking_needs
