// Whether a man has a set-piece role that counts now (0x14052A190).
#pragma once
#include <cstdint>

namespace pes::marking_needs {

struct RoleQuestions {
  virtual bool InPlay() = 0;
  virtual bool Asks63880() = 0;
  virtual bool Asks533A0() = 0;
  virtual bool Asks510C10() = 0;
  virtual bool ThrowLike() = 0;        // the ball's record (0x140A3E190) has 4 at +0x1C and 3 first
  virtual bool BallInRegion() = 0;     // bit 10 of 0x140A72E70 for the ball's place
  virtual bool IsNamed4B14() = 0;
  virtual bool HasSetPieceState() = 0;  // +0xB8B0 is not 0
  virtual bool IsNamed4B18() = 0;
  virtual bool Asks41CC0() = 0;
  virtual bool InSetMen() = 0;  // the team's bit set +0x890C
};

bool HasSetRole(RoleQuestions& q);

}  // namespace pes::marking_needs
