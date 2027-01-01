// Is the side's man ready (0x140593290)? The man on the ball, or with none the one the analysis or the team names.
#pragma once

#include "ready_numbers.hpp"

namespace pes::second_line_search {

class Ready {
 public:
  virtual int ManOnTheBall() = 0;        // 0x140A627E0
  virtual int AnalysisMan() = 0;         // the analysis +0x2483C
  virtual int TeamNamedMan() = 0;        // team +0x78
  virtual int Passer() = 0;              // 0x1405969B0
  virtual float RankedNumber(int man) = 0;  // the analysis +0x24710 by +0x247BE, OPEN which
  virtual int FramesSinceTheLatestEvent() = 0;
  virtual int RecordByte(int man) = 0;   // 0x140A48910, byte 1
  virtual bool ByteAnswers(int value) = 0;  // 0x140A6E340
  virtual int PadWord14(int man) = 0;    // 0x140A489F0 +0x14
  virtual int Action(int man) = 0;
};

bool IsTheSidesManReady(Ready& ask, int side, const ReadyNumbers& numbers);

}  // namespace pes::second_line_search
