// Where a man's action is aimed (0x1409F2990): the point at +0x14 of the order being built, by what the action is, what the match waits for, and what
// the man is doing.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::aim_point {

struct Point {
  float x, y, z;
};

// The order being built. Only the fields 0x1409F2990 reads or writes.
struct Order {
  int32_t kind;        // +0x00
  int32_t action;      // +0x04
  uint8_t pad08[0xC];
  Point aim;           // +0x14
  Point mark;          // +0x20
  Point aim_too;       // +0x2C
  uint8_t pad38[0x18];
  int32_t way;         // +0x50
  int32_t way_set;     // +0x54
  int32_t situation;   // +0x58
};

// The match, by its fields.
enum class Match : uint32_t { kPlay = 0x116C, kWaits = 0x1554, kClock = 0x11D4, kTaker = 0x173C };

class Asks {
 public:
  virtual int Man() = 0;
  virtual int MatchWord(Match field) = 0;
  virtual int MatchByte11B0() = 0;
  virtual int Mode() = 0;                  // the match's byte +0x1775
  virtual Point Spot() = 0;                // the match's +0x155C
  virtual float Forward() = 0;
  virtual float PitchX0() = 0;             // the pitch's first float
  virtual Point Mine() = 0;
  virtual Point SecondPlace() = 0;         // body +0x5EC
  virtual float Facing() = 0;
  virtual int BodyAction() = 0;
  virtual bool ByteAnswers3F0() = 0;       // 0x140A6E3F0 of the record's byte
  virtual int RecordByte() = 0;
  virtual bool RecordBit0() = 0;
  virtual int KeepersNumber() = 0;         // the number in the team whose role now is 0, else 255
  virtual bool TeamByte255() = 0;
  virtual Point BallAhead(int frames) = 0;  // 0x140A6CF70
  virtual Point Ball() = 0;                 // 0x140A57800
  virtual bool AnswersF4B30() = 0;
  virtual int PartnersMan(int number) = 0;  // team +0x558
  virtual Point PlaceOf(int man) = 0;
  virtual float Bearing(const Point& from, const Point& to) = 0;        // 0x140439EF0
  virtual float BearingOf(const Point& from, const Point& to) = 0;      // 0x140439E50
  virtual float Difference(float one, float other) = 0;                 // 0x14043A0A0
  virtual float Toward(float from, float to, float by) = 0;             // 0x140A92950
  virtual void Along(Point& point, float angle, float metres) = 0;      // 0x140A8F7C0
  virtual void Along2(Point& point, float angle, float metres) = 0;     // 0x140470EB0
  virtual float Direction() = 0;                                        // 0x1404AB8E0 of the body
  virtual bool InputNamesADirection(float& angle) = 0;                  // the second argument's +0x10EC, +0x878, +0x874
  virtual int Awaited() = 0;                                            // 0x1408BBF20
  virtual Point Predicted(int man, float pace) = 0;                     // 0x140A75740
  virtual float OffsetBytes5E4() = 0;                                   // the order's +0x5E4
  virtual int ManOnTheBall() = 0;
  virtual int NamedManOfTheOtherSide() = 0;
  virtual Point OwnTarget() = 0;                                        // 0x140A76240 of the body
  virtual Point Step(float piece) = 0;                                  // 0x140A6C6D0
  virtual float FramesASecond() = 0;
  virtual float Atan(float x, float z) = 0;                             // 0x140A92D40
  virtual float TurnOf2820() = 0;                                       // 0x1409F2820
  virtual bool ActionAnswers1E0(int action) = 0;                        // 0x140A6E1E0
};

void Aim(Asks& ask, Order& order, const Numbers& numbers);

}  // namespace pes::aim_point
