// 0x140600A80: may the thing of this kind be done (asked by 0x1406006D0). The rule; what it asks of PES's match is Match (pes_adapter.cpp).
#pragma once

namespace pes::kind_tests {

class Match {
 public:
  virtual bool Test(int kind) = 0;  // PES's own test of kinds 1 to 6
  virtual float Value2F8() = 0;     // of what is asked, OPEN
  virtual float Value2E4() = 0;

 protected:
  ~Match() = default;
};

inline bool KindAllowed(Match& m, int kind) {
  if (kind >= 1 && kind <= 6) return m.Test(kind);
  if (kind != 9) return false;
  if (0.5f > m.Value2F8()) return false;
  return !(m.Value2E4() > 0.20000000298023224f);
}

}  // namespace pes::kind_tests
