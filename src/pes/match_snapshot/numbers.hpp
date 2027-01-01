// The numbers of 0x140A7BEE0.
#pragma once

namespace pes::match_snapshot {

struct Numbers {
  int players = 22, per_team = 11;
  int no_value = 255;        // for a man who is not there
  int flagging_action = 59;  // a man doing this sets his team's byte
};

}  // namespace pes::match_snapshot
