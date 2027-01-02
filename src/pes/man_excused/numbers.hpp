// The numbers of 0x140528070.
#pragma once

namespace pes::man_excused {

struct Numbers {
  int counted_from = 11;     // the caller's word +0x84 for him below this: yes
  int match_value = 1;       // the match's +0x116C: with this nobody is asked who he is
  int actions[4] = {17, 80, 82, 87};
  float action_s = 0.30000001192092896f;  // his record's +0x22 over +0x1A by more than this
  float step = 0.6944444179534912f;       // over the frames of a second, to 0x140A6C6D0
  float ahead_s = 0.41999998688697815f;
  int table = 188;           // read and not used
  int action_out = 65;
  float margin_m = 20.0f;    // past their line or the ball by this
};

}  // namespace pes::man_excused
