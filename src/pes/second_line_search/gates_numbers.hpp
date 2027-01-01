// The numbers of the two questions the second-line run's mask asks about the moment (0x140611CE0, 0x14060C720).
#pragma once

namespace pes::second_line_search {

struct GateNumbers {
  // Is the run set up? (0x140611CE0)
  int set_up_frames = 5;               // at least this many frames after the event
  int set_up_action = 5;               // the man team +0x78 names: his body's action
  float set_up_aim_m2 = 400.0f;        // the event's spot at least this far (squared) from where the pad object puts him
  float set_up_angle_deg = 55.0f;      // from the spot back to him, off the side's heading at most
  float set_up_line_slack_m = -12.0f;  // of the test against their line
  // Does their side hold no man back near the line? (0x14060C720)
  float team_line_slack_m = 10.0f;     // of their team's +0x875C against their line
  float line_slack_m = 7.0f;
  float held_slack_m = 12.0f;          // for a man whose +0x87D0 word is 0
  int orders_that_do_not_count[2] = {54, 58};
};

}  // namespace pes::second_line_search
