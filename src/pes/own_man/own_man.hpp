// The rules, free of PES's memory.
#pragma once
#include <cstdint>

namespace pes::own_man {

class Bench {
 public:
  virtual bool ThereIsAnOwnMan() = 0;
  virtual int HisNumber() = 0;             // on the team sheet; -1 when he cannot come on
  virtual int HisRole() = 0;               // his position, 0 goalkeeper
  virtual int Period() = 0;
  virtual int Minute() = 0;
  virtual int Goals() = 0;                 // his side's
  virtual int OtherGoals() = 0;
  virtual bool NothingHappenedAtHalfTime() = 0;  // OPEN: 0x1408C8F50(0x1408C7290(statistics), 0, 5) is 0
  virtual int Worth(int place) = 0;        // of the man at this place, lower goes first; -1: he may not go
  virtual void Change(int number, int place) = 0;

 protected:
  ~Bench() = default;
};

// 0x140523390
void BringOnTheOwnMan(Bench& bench);

}  // namespace pes::own_man
