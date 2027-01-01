// Whether a man by the ball near the far line has a spot to be played to (0x140604A00, asked by the chance run).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::cutback_spot {

struct Point {
  float x, z;
};

struct Questions {
  virtual bool MotionRefuses() = 0;                  // 0x140A6E340 of his motion
  virtual void ReadHim() = 0;
  virtual bool Beyond(float margin) = 0;             // 0x140A4C720 of the ball's x and his
  virtual Point Him() = 0;
  virtual Point Ball() = 0;
  virtual float Turned() = 0;                        // degrees between the team's heading and where he goes
  virtual bool Faster(float than) = 0;               // his speed against 0x14043C430's
  virtual int32_t Kind() = 0;
  virtual float Field(uint64_t at) = 0;
  virtual bool Asks643F50() = 0;
  virtual bool Asks4C9A0(uint32_t man, float margin) = 0;
  virtual uint32_t Man() = 0;
  virtual Point FindSpot(float to_side) = 0;         // 0x14059F9A0
  virtual uint8_t TeamByte87CC() = 0;
  virtual bool Asks6405C0() = 0;
  virtual float Forward() = 0;
  virtual bool Faces(float degrees, float other) = 0;  // 0x140A4E720
  virtual bool Asks5A3080() = 0;
  virtual void Excused() = 0;                        // 0x1405969B0, asks for a man whose nearness does not count
  virtual bool Mate(int i, uint32_t& number, Point& at) = 0;  // of his side, on the pitch, not him and not `Excused`
  virtual int SpotLane() = 0;                        // 0x140A71560
  virtual uint8_t Lane(int lane) = 0;                // 0x140A7B2C0, of the other side
};

bool HasSpot(Questions& q, const Numbers& n);

}  // namespace pes::cutback_spot
