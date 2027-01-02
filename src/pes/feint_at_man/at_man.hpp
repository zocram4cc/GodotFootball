// Does the man on the ball try a move against the opponent next to him (0x14212C670)? Asked in the corner past their goal line, inside pitch +0x1C.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::feint_at_man {

class Asks {
 public:
  virtual bool IsAllowed() = 0;             // the context's +0x20 +0x6C
  virtual bool AnswersKind21() = 0;         // 0x14063E960
  virtual bool IsInTheZone() = 0;           // forward * x past pitch +0x18, |z| inside +0x1C
  virtual void OutOfTheZone() = 0;          // 0x140699710, then 0x1406997A0
  virtual bool MyByteAnswers() = 0;         // 0x140A6E150
  virtual float OfMyBody() = 0;             // 0x140477130
  virtual bool PadWord14IsZero() = 0;
  virtual bool TeamByteIsClear(int i) = 0;
  virtual uint8_t OfTheMatch() = 0;         // 0x140A3BFC0
  virtual bool RatingsAllow() = 0;          // 0x1408C7290 and the two 0x1408C8F50
  virtual bool NothingAgainst() = 0;        // 0x1408C9CF0, 0x1408CA920
  virtual bool NearestOpponent(int& man, float& distance) = 0;
  virtual bool OpponentStandsToBeBeaten() = 0;  // 0x140A6E580 or 0x140A6E4B0 of his record
  virtual float FromHisMove() = 0;          // 0x140A8F860
  virtual uint16_t HisRecordFrames() = 0;
  virtual float FramesASecond() = 0;
  virtual bool HisRecordBit15() = 0;
  virtual int Mode() = 0;                   // the match's +0x1168
  virtual int Time() = 0;                   // 0x140A3C050, 0x140A6BD60
  virtual bool MySideIsNotAhead() = 0;      // 0x1408C9DF0 of the two sides' blocks, kind 5
  virtual float Draw() = 0;                 // the byte at [main +0x360] +4
};

bool TriesTheMove(Asks& ask, int& opponent, const Numbers& numbers);

}  // namespace pes::feint_at_man
